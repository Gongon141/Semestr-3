#pragma once

#include <QDate>
#include <QLockFile>
#include <QVariant>
#include <cstdint>
#include <memory>
#include <optional>

enum class Role : std::uint8_t { Admin, Analyst, Coach };

QString roleName(Role role);
using Rows = QList<QVariantList>;

struct Match {
    QDate date;
    QString home;
    QString away;
    std::int32_t homeGoals;
    std::int32_t awayGoals;
    std::int32_t homeShots;
    std::int32_t awayShots;
    bool homeWon;
};

class MemoryDb;

class Store {
public:
    explicit Store(QString path);
    ~Store();
    bool exists() const;
    void create(const QString &adminPassword);
    Role login(const QString &login, const QString &password);
    void logout();
    void addUser(const QString &name, const QString &password, Role role);
    Rows users() const;
    void addMatch(Match match);
    Rows matches() const;
    Rows stats() const;
    QString note(std::int64_t matchId) const;
    void saveNote(std::int64_t matchId, const QString &note);

private:
    void require(Role role) const;
    void requireSports() const;
    void persist(std::unique_ptr<MemoryDb> next, const QByteArray &envelopes);
    QString path_;
    QLockFile lock_;
    std::unique_ptr<MemoryDb> db_;
    std::optional<Role> role_;
    QByteArray salt_;
    QByteArray dataKey_;
    QByteArray envelopes_;
};
