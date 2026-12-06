#include "store.h"
#include "crypto.h"

#include <QFileInfo>
#include <QSaveFile>
#include <QtEndian>
#include <sqlite3.h>
#include <cstring>
#include <limits>
#include <stdexcept>
#include <utility>

using namespace std;

namespace {
const QByteArray Magic("HKDB2");
const QByteArray LegacyMagic("HKDB1");
constexpr int32_t SaltBytes = 16;
constexpr int32_t KeyBytes = 32;
constexpr int32_t PacketOverhead = 12 + 16; // nonce and authentication tag
constexpr int32_t KeyPacketBytes = KeyBytes + PacketOverhead;
constexpr int32_t EnvelopeBytes = 1 + KeyPacketBytes;
constexpr char AesEnvelope = 'A';
constexpr char LegacyEnvelope = 'C';
constexpr int32_t CountBytes = sizeof(uint32_t);

[[noreturn]] void fail(const QString &text)
{
    throw runtime_error(text.toStdString());
}

void checkPassword(const QString &password)
{
    if (password.size() < 8)
        fail("Пароль должен содержать хотя бы 8 символов.");
}

Role readRole(const QVariant &value)
{
    if (value == "Админ") return Role::Admin;
    if (value == "Аналитик") return Role::Analyst;
    if (value == "Тренер") return Role::Coach;
    fail("В базе записана неизвестная роль.");
}

QByteArray wrapKey(const QByteArray &loginKey, const QByteArray &salt, const QByteArray &dataKey)
{
    return QByteArray(1, AesEnvelope) + Crypto::seal(dataKey, loginKey, Magic + salt);
}
} // namespace

QString roleName(Role role)
{
    switch (role) {
    case Role::Admin:   return "Админ";
    case Role::Analyst: return "Аналитик";
    case Role::Coach:   return "Тренер";
    }
    fail("Неизвестная роль.");
}

// SQLite operates only in memory. The only on-disk application data is the encrypted file.
class MemoryDb {
public:
    explicit MemoryDb(const QByteArray &image = {})
    {
        sqlite3 *raw = nullptr;
        const auto status = sqlite3_open(":memory:", &raw);
        db_.reset(raw);
        check(status);
        if (!image.isEmpty()) {
            auto *copy = static_cast<uint8_t *>(sqlite3_malloc64(image.size()));
            if (!copy) throw bad_alloc();
            memcpy(copy, image.constData(), image.size());
            // SQLite takes ownership of copy, including on failure.
            check(sqlite3_deserialize(raw, "main", copy, image.size(), image.size(),
                SQLITE_DESERIALIZE_FREEONCLOSE | SQLITE_DESERIALIZE_RESIZEABLE));
        }
        query("PRAGMA temp_store=MEMORY");
    }

    Rows query(const char *sql, const QVariantList &args = {}) const
    {
        sqlite3_stmt *raw = nullptr;
        check(sqlite3_prepare_v2(db_.get(), sql, -1, &raw, nullptr));
        unique_ptr<sqlite3_stmt, decltype(&sqlite3_finalize)> statement(raw, sqlite3_finalize);
        for (int32_t i = 0; i < args.size(); ++i) {
            const auto &arg = args.at(i);
            if (arg.typeId() == QMetaType::QString) {
                const auto text = arg.toString().toUtf8();
                check(sqlite3_bind_text64(raw, i + 1, text.constData(), text.size(), SQLITE_TRANSIENT, SQLITE_UTF8));
            } else {
                check(sqlite3_bind_int64(raw, i + 1, arg.toLongLong()));
            }
        }
        Rows rows;
        int32_t status;
        while ((status = sqlite3_step(raw)) == SQLITE_ROW) {
            QVariantList row;
            for (int32_t col = 0; col < sqlite3_column_count(raw); ++col) {
                if (sqlite3_column_type(raw, col) == SQLITE_INTEGER)
                    row.append(QVariant::fromValue<qlonglong>(sqlite3_column_int64(raw, col)));
                else
                    row.append(QString::fromUtf8(reinterpret_cast<const char *>(sqlite3_column_text(raw, col)),
                                                 sqlite3_column_bytes(raw, col)));
            }
            rows.append(row);
        }
        if (status != SQLITE_DONE) check(status);
        return rows;
    }

    QByteArray image() const
    {
        sqlite3_int64 length = 0;
        unique_ptr<uint8_t, decltype(&sqlite3_free)> data(
            sqlite3_serialize(db_.get(), "main", &length, 0), sqlite3_free);
        if (!data) fail("Не удалось получить образ базы.");
        return QByteArray(reinterpret_cast<const char *>(data.get()), length);
    }

private:
    void check(int32_t status) const
    {
        if (status != SQLITE_OK)
            fail(QString::fromUtf8(db_ ? sqlite3_errmsg(db_.get()) : sqlite3_errstr(status)));
    }
    unique_ptr<sqlite3, decltype(&sqlite3_close)> db_{nullptr, sqlite3_close};
};

Store::Store(QString path) : path_(std::move(path)), lock_(path_ + ".lock")
{
    lock_.setStaleLockTime(0);
    if (!lock_.tryLock())
        fail("Не удалось открыть базу. Проверьте права на папку и закройте второй экземпляр программы.");
}

Store::~Store() = default;

bool Store::exists() const
{
    return QFileInfo::exists(path_);
}

void Store::create(const QString &password)
{
    if (exists()) fail("База уже существует.");
    checkPassword(password);
    auto next = make_unique<MemoryDb>();
    next->query("CREATE TABLE users(login TEXT PRIMARY KEY, role TEXT NOT NULL)");
    next->query(R"(CREATE TABLE matches(
        id INTEGER PRIMARY KEY, date TEXT NOT NULL, home TEXT NOT NULL, away TEXT NOT NULL,
        hg INTEGER NOT NULL, ag INTEGER NOT NULL, hs INTEGER NOT NULL, away_shots INTEGER NOT NULL,
        home_won INTEGER NOT NULL, note TEXT NOT NULL DEFAULT ''))");
    next->query("INSERT INTO users VALUES(?,?)", {"admin", roleName(Role::Admin)});
    salt_ = Crypto::randomBytes(SaltBytes);
    dataKey_ = Crypto::randomBytes(KeyBytes);
    persist(std::move(next), wrapKey(Crypto::loginKey("admin", password, salt_), salt_, dataKey_));
    role_ = Role::Admin;
}

Role Store::login(const QString &login, const QString &password)
{
    logout();
    QFile file(path_);
    if (!file.open(QIODevice::ReadOnly)) fail(file.errorString());
    const auto bytes = file.readAll();
    if (file.error() != QFileDevice::NoError) fail(file.errorString());
    const auto countOffset = Magic.size() + SaltBytes;
    const auto start = countOffset + CountBytes;
    const bool legacyFile = bytes.startsWith(LegacyMagic);
    const int32_t markerBytes = legacyFile ? 0 : 1;
    const int32_t entrySize = markerBytes + KeyPacketBytes;
    if ((!legacyFile && !bytes.startsWith(Magic)) || bytes.size() < start + entrySize + PacketOverhead)
        fail("Файл базы повреждён или имеет другой формат.");
    const auto count = qFromLittleEndian<uint32_t>(bytes.constData() + countOffset);
    const int64_t headerSize = start + int64_t(count) * entrySize;
    if (!count || headerSize > bytes.size() - PacketOverhead) fail("Повреждён заголовок базы.");

    const auto salt = bytes.mid(Magic.size(), SaltBytes);
    const QString name = login.trimmed().toCaseFolded();
    const auto loginKey = Crypto::loginKey(name, password, salt);
    const QByteArrayView view(bytes);
    for (int64_t offset = start; offset < headerSize; offset += entrySize) {
        const char mode = legacyFile ? LegacyEnvelope : view[offset];
        if (mode != LegacyEnvelope && mode != AesEnvelope) fail("Повреждён заголовок базы.");
        const auto entry = view.sliced(offset + markerBytes, KeyPacketBytes);
        const auto key = mode == LegacyEnvelope
            ? Crypto::openLegacy(entry, loginKey, LegacyMagic + salt)
            : Crypto::open(entry, loginKey, Magic + salt);
        if (!key) continue;
        const auto header = bytes.left(headerSize);
        const auto packet = view.sliced(headerSize);
        const auto plain = legacyFile ? Crypto::openLegacy(packet, *key, header)
                                      : Crypto::open(packet, *key, header);
        if (!plain || plain->isEmpty()) fail("Не удалось проверить целостность базы.");
        auto next = make_unique<MemoryDb>(*plain);
        const auto account = next->query("SELECT role FROM users WHERE login=?", {name});
        if (account.size() != 1) fail("Учётная запись отсутствует в базе.");
        const auto role = readRole(account.first().first());
        salt_ = salt;
        dataKey_ = *key;
        if (mode == LegacyEnvelope) {
            try {
                auto updated = bytes.mid(start, headerSize - start);
                if (legacyFile) {
                    updated.clear();
                    for (int64_t i = start; i < headerSize; i += entrySize) {
                        updated += LegacyEnvelope;
                        updated.append(view.sliced(i, entrySize));
                    }
                }
                const auto entryOffset = (offset - start) / entrySize * EnvelopeBytes;
                updated.replace(entryOffset, EnvelopeBytes, wrapKey(loginKey, salt, *key));
                persist(std::move(next), updated);
            } catch (...) {
                logout();
                throw;
            }
        } else {
            envelopes_ = bytes.mid(start, headerSize - start);
            db_ = std::move(next);
        }
        role_ = role;
        return role;
    }
    fail("Неверный логин или пароль, либо повреждён файл базы.");
}

void Store::logout()
{
    db_.reset();
    role_.reset();
    dataKey_.fill('\0');
    dataKey_.clear();
    envelopes_.clear();
    salt_.clear();
}

void Store::persist(unique_ptr<MemoryDb> next, const QByteArray &envelopes)
{
    const auto count = envelopes.size() / EnvelopeBytes;
    if (count <= 0 || count > numeric_limits<uint32_t>::max())
        fail("Число учётных записей выходит за пределы формата.");
    QByteArray header = Magic + salt_;
    char encodedCount[CountBytes];
    qToLittleEndian<uint32_t>(static_cast<uint32_t>(count), encodedCount);
    header.append(encodedCount, CountBytes);
    header += envelopes;
    const auto encrypted = Crypto::seal(next->image(), dataKey_, header);
    QSaveFile output(path_);
    if (!output.open(QIODevice::WriteOnly)
        || !output.setPermissions(QFileDevice::ReadOwner | QFileDevice::WriteOwner)
        || output.write(header) != header.size() || output.write(encrypted) != encrypted.size()
        || !output.commit())
        fail("Не удалось сохранить базу: " + output.errorString());

    db_ = std::move(next);
    envelopes_ = envelopes;
}

void Store::require(Role role) const
{
    if (role_ != role) fail("Недостаточно прав.");
}

void Store::requireSports() const
{
    if (role_ != Role::Analyst && role_ != Role::Coach) fail("Недостаточно прав.");
}

Rows Store::users() const
{
    require(Role::Admin);
    return db_->query("SELECT login,role FROM users ORDER BY login");
}

void Store::addUser(const QString &login, const QString &password, Role role)
{
    require(Role::Admin);
    const QString name = login.trimmed().toCaseFolded();
    if (name.isEmpty()) fail("Введите логин.");
    checkPassword(password);
    if (!db_->query("SELECT 1 FROM users WHERE login=?", {name}).isEmpty())
        fail("Такой логин уже существует.");
    auto next = make_unique<MemoryDb>(db_->image());
    next->query("INSERT INTO users VALUES(?,?)", {name, roleName(role)});
    persist(std::move(next),
            envelopes_ + wrapKey(Crypto::loginKey(name, password, salt_), salt_, dataKey_));
}

void Store::addMatch(Match match)
{
    require(Role::Analyst);
    match.home = match.home.simplified();
    match.away = match.away.simplified();
    if (!match.date.isValid() || match.home.isEmpty() || match.away.isEmpty()
        || match.home.compare(match.away, Qt::CaseInsensitive) == 0)
        fail("Укажите дату и две разные команды.");
    if (match.homeGoals < 0 || match.awayGoals < 0 || match.homeShots < match.homeGoals
        || match.awayShots < match.awayGoals)
        fail("Проверьте голы и броски в створ.");
    if (match.homeGoals != match.awayGoals)
        match.homeWon = match.homeGoals > match.awayGoals;
    const auto teams = db_->query("SELECT home FROM matches UNION SELECT away FROM matches");
    for (const auto &row : teams) {
        const QString team = row.first().toString();
        if (team.compare(match.home, Qt::CaseInsensitive) == 0) match.home = team;
        if (team.compare(match.away, Qt::CaseInsensitive) == 0) match.away = team;
    }
    auto next = make_unique<MemoryDb>(db_->image());
    next->query(R"(INSERT INTO matches(date,home,away,hg,ag,hs,away_shots,home_won)
                   VALUES(?,?,?,?,?,?,?,?))",
        {match.date.toString(Qt::ISODate), match.home, match.away, match.homeGoals, match.awayGoals,
         match.homeShots, match.awayShots, match.homeWon});
    persist(std::move(next), envelopes_);
}

Rows Store::matches() const
{
    requireSports();
    return db_->query(R"(SELECT id,date,home,away, hg || ':' || ag, hs || ':' || away_shots,
                         CASE WHEN home_won THEN home ELSE away END
                         FROM matches ORDER BY date DESC,id DESC)");
}

Rows Store::stats() const
{
    requireSports();
    return db_->query(R"(WITH games(team, won, shootout, scored, conceded, shots) AS (
            SELECT home, home_won, hg = ag, hg, ag, hs FROM matches
            UNION ALL
            SELECT away, 1 - home_won, hg = ag, ag, hg, away_shots FROM matches
        )
        SELECT team, sum(CASE WHEN won THEN 2 WHEN shootout THEN 1 ELSE 0 END) AS points,
               count(*), sum(won), printf('%.1f', 100.0 * avg(won)), sum(scored), sum(conceded),
               CASE WHEN sum(shots) > 0 THEN printf('%.1f', 100.0 * sum(scored) / sum(shots))
                    ELSE '—' END
        FROM games
        GROUP BY team
        ORDER BY points DESC, avg(won) DESC, team)");
}

QString Store::note(int64_t matchId) const
{
    require(Role::Coach);
    const auto rows = db_->query("SELECT note FROM matches WHERE id=?", {QVariant::fromValue<qlonglong>(matchId)});
    if (rows.isEmpty()) fail("Матч не найден.");
    return rows.first().first().toString();
}

void Store::saveNote(int64_t matchId, const QString &text)
{
    require(Role::Coach);
    note(matchId);
    auto next = make_unique<MemoryDb>(db_->image());
    next->query("UPDATE matches SET note=? WHERE id=?", {text, QVariant::fromValue<qlonglong>(matchId)});
    persist(std::move(next), envelopes_);
}
