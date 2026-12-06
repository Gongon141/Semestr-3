#include "store.h"

#include <QApplication>
#include <QComboBox>
#include <QCoreApplication>
#include <QDateEdit>
#include <QDialog>
#include <QDialogButtonBox>
#include <QDir>
#include <QFormLayout>
#include <QHeaderView>
#include <QLabel>
#include <QLineEdit>
#include <QMessageBox>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QSpinBox>
#include <QTableWidget>
#include <QTabWidget>
#include <QVBoxLayout>
#include <functional>
#include <stdexcept>

using namespace std;

namespace {
QLineEdit *passwordField()
{
    auto *edit = new QLineEdit;
    edit->setEchoMode(QLineEdit::Password);
    return edit;
}

void submitButton(QDialog &dialog, QFormLayout &form, const QString &label,
                  function<void()> submit)
{
    auto *buttons = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel);
    buttons->button(QDialogButtonBox::Ok)->setText(label);
    buttons->button(QDialogButtonBox::Cancel)->setText("Отмена");
    form.addRow(buttons);
    QObject::connect(buttons, &QDialogButtonBox::rejected, &dialog, &QDialog::reject);
    QObject::connect(buttons, &QDialogButtonBox::accepted, &dialog, [&dialog, submit] {
        try {
            submit();
            dialog.accept();
        } catch (const exception &error) {
            QMessageBox::warning(&dialog, "Хоккейная аналитика", QString::fromUtf8(error.what()));
        }
    });
}

optional<Role> signIn(Store &store)
{
    const bool firstRun = !store.exists();
    QDialog dialog;
    dialog.setWindowTitle(firstRun ? "Создание базы" : "Вход");
    QFormLayout form(&dialog);
    QLineEdit login;
    auto *password = passwordField();
    form.addRow("Логин", &login);
    form.addRow("Пароль", password);
    QLineEdit *repeat = nullptr;
    if (firstRun) {
        login.setText("admin");
        login.setReadOnly(true);
        repeat = passwordField();
        form.addRow("Повторите пароль", repeat);
        password->setFocus();
    }
    optional<Role> result;
    submitButton(dialog, form, firstRun ? "Создать базу" : "Войти", [&] {
        if (firstRun) {
            if (password->text() != repeat->text())
                throw runtime_error("Пароли не совпадают.");
            store.create(password->text());
            result = Role::Admin;
        } else {
            result = store.login(login.text(), password->text());
        }
    });
    dialog.exec();
    return result;
}

QTableWidget *makeTable(const QStringList &headers)
{
    auto *table = new QTableWidget(0, headers.size());
    table->setHorizontalHeaderLabels(headers);
    table->horizontalHeader()->setSectionResizeMode(QHeaderView::Stretch);
    table->verticalHeader()->hide();
    table->setAlternatingRowColors(true);
    table->setSelectionBehavior(QAbstractItemView::SelectRows);
    table->setSelectionMode(QAbstractItemView::SingleSelection);
    table->setEditTriggers(QAbstractItemView::NoEditTriggers);
    return table;
}

void fillTable(QTableWidget *table, const Rows &rows)
{
    table->setRowCount(rows.size());
    for (int32_t i = 0; i < rows.size(); ++i) {
        const auto &row = rows.at(i);
        for (int32_t j = 0; j < row.size(); ++j)
            table->setItem(i, j, new QTableWidgetItem(row.at(j).toString()));
    }
}

void newUser(QWidget *parent, Store &store)
{
    QDialog dialog(parent);
    dialog.setWindowTitle("Новый пользователь");
    QFormLayout form(&dialog);
    QLineEdit login;
    auto *password = passwordField();
    QComboBox role;
    for (const auto value : {Role::Analyst, Role::Coach, Role::Admin})
        role.addItem(roleName(value), QVariant::fromValue(value));
    form.addRow("Логин", &login);
    form.addRow("Пароль", password);
    form.addRow("Роль", &role);
    submitButton(dialog, form, "Создать", [&] {
        store.addUser(login.text(), password->text(), role.currentData().value<Role>());
    });
    dialog.exec();
}

void newMatch(QWidget *parent, Store &store)
{
    QDialog dialog(parent);
    dialog.setWindowTitle("Новый матч");
    QFormLayout form(&dialog);
    QDateEdit date(QDate::currentDate());
    date.setCalendarPopup(true);
    QLineEdit home, away;
    QSpinBox homeGoals, awayGoals, homeShots, awayShots;
    for (auto *field : {&homeGoals, &awayGoals, &homeShots, &awayShots})
        field->setRange(0, 999);
    QComboBox shootout;
    shootout.addItem("Выберите команду");
    shootout.addItem("Хозяева", true);
    shootout.addItem("Гости", false);

    form.addRow("Дата", &date);
    form.addRow("Хозяева", &home);
    form.addRow("Гости", &away);
    form.addRow("Голы хозяев", &homeGoals);
    form.addRow("Голы гостей", &awayGoals);
    form.addRow("Броски хозяев в створ", &homeShots);
    form.addRow("Броски гостей в створ", &awayShots);
    form.addRow("При равном счёте буллиты выиграли", &shootout);
    form.addRow(new QLabel("Введите голы и броски без серии буллитов."));
    const auto tieChanged = [&] { shootout.setEnabled(homeGoals.value() == awayGoals.value()); };
    QObject::connect(&homeGoals, &QSpinBox::valueChanged, &dialog, tieChanged);
    QObject::connect(&awayGoals, &QSpinBox::valueChanged, &dialog, tieChanged);

    submitButton(dialog, form, "Сохранить", [&] {
        if (shootout.isEnabled() && !shootout.currentData().isValid())
            throw runtime_error("Укажите победителя серии буллитов.");
        store.addMatch({date.date(), home.text(), away.text(), homeGoals.value(), awayGoals.value(),
                        homeShots.value(), awayShots.value(), shootout.currentData().toBool()});
    });
    dialog.exec();
}

void editNote(QWidget *parent, Store &store, QTableWidget *matches)
{
    const auto *item = matches->item(matches->currentRow(), 0);
    if (!item) {
        QMessageBox::information(parent, "Заметка", "Выберите матч из списка.");
        return;
    }
    const int64_t id = item->text().toLongLong();
    QDialog dialog(parent);
    dialog.setWindowTitle("Заметка тренера");
    QFormLayout form(&dialog);
    QPlainTextEdit text(store.note(id));
    form.addRow(&text);
    submitButton(dialog, form, "Сохранить", [&] { store.saveNote(id, text.toPlainText()); });
    dialog.exec();
}

bool openSession(Store &store, Role role)
{
    QDialog window;
    window.setWindowTitle("Хоккейная аналитика");
    window.resize(920, 500);
    QVBoxLayout layout(&window);
    QHBoxLayout header;
    header.addWidget(new QLabel("Роль: " + roleName(role)));
    header.addStretch();
    QPushButton logout("Сменить пользователя");
    header.addWidget(&logout);
    layout.addLayout(&header);
    QObject::connect(&logout, &QPushButton::clicked, &window, &QDialog::accept);

    auto *tabs = new QTabWidget;
    layout.addWidget(tabs);
    if (role == Role::Admin) {
        auto *table = makeTable({"Логин", "Роль"});
        tabs->addTab(table, "Пользователи");
        fillTable(table, store.users());
        auto *add = new QPushButton("Создать пользователя");
        layout.addWidget(add, 0, Qt::AlignLeft);
        QObject::connect(add, &QPushButton::clicked, &window, [&, table] {
            newUser(&window, store);
            fillTable(table, store.users());
        });
    } else {
        auto *matches = makeTable({"№", "Дата", "Хозяева", "Гости", "Счёт", "Броски", "Победитель"});
        matches->setColumnHidden(0, true);
        auto *stats = makeTable({"Команда", "Очки", "Матчи", "Победы", "Победы, %", "Забито",
                                 "Пропущено", "Реализация, %"});
        tabs->addTab(matches, "Матчи");
        tabs->addTab(stats, "Статистика");
        fillTable(matches, store.matches());
        fillTable(stats, store.stats());
        const bool analyst = role == Role::Analyst;
        auto *action = new QPushButton(analyst ? "Добавить матч" : "Заметка к матчу");
        layout.addWidget(action, 0, Qt::AlignLeft);
        QObject::connect(tabs, &QTabWidget::currentChanged, &window, [tabs, matches, action] {
            action->setVisible(tabs->currentWidget() == matches);
        });
        QObject::connect(action, &QPushButton::clicked, &window, [&, matches, stats, analyst] {
            try {
                if (analyst) {
                    newMatch(&window, store);
                    fillTable(matches, store.matches());
                    fillTable(stats, store.stats());
                } else {
                    editNote(&window, store, matches);
                }
            } catch (const exception &error) {
                QMessageBox::warning(&window, "Ошибка", QString::fromUtf8(error.what()));
            }
        });
    }
    return window.exec() == QDialog::Accepted;
}
} // namespace

int32_t main(int32_t argc, char **argv)
{
    QApplication app(argc, argv);
    app.setApplicationName("HockeyAnalytics");
    app.setQuitOnLastWindowClosed(false);
    try {
        const QDir applicationFolder(QCoreApplication::applicationDirPath());
        Store store(applicationFolder.filePath("hockey.sqlite.enc"));
        while (const auto role = signIn(store)) {
            const bool switchUser = openSession(store, *role);
            store.logout();
            if (!switchUser) break;
        }
    } catch (const exception &error) {
        QMessageBox::critical(nullptr, "Хоккейная аналитика", QString::fromUtf8(error.what()));
        return 1;
    }
    return 0;
}
