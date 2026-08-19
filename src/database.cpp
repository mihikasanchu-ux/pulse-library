#include "database.h"

#include <QDir>
#include <QSqlDatabase>
#include <QSqlError>
#include <QSqlQuery>
#include <QSqlRecord>
#include <QStandardPaths>

namespace {
QSqlDatabase db()
{
    return QSqlDatabase::database("pulse-main");
}

QList<QVariantMap> rows(QSqlQuery& query)
{
    QList<QVariantMap> result;
    while (query.next()) {
        QVariantMap row;
        for (int i = 0; i < query.record().count(); ++i)
            row.insert(query.record().fieldName(i), query.value(i));
        result.append(row);
    }
    return result;
}

bool run(QSqlQuery& query, const QString& sql, const QVariantList& values = {})
{
    query.prepare(sql);
    for (const auto& value : values)
        query.addBindValue(value);
    return query.exec();
}
}

Database& Database::instance()
{
    static Database database;
    return database;
}

bool Database::fail(const QString& error)
{
    m_lastError = error;
    return false;
}

QString Database::lastError() const
{
    return m_lastError;
}

bool Database::open()
{
    if (QSqlDatabase::contains("pulse-main")) {
        auto connection = db();
        if (connection.isOpen())
            return true;
    }

    const QString appData = QStandardPaths::writableLocation(QStandardPaths::AppDataLocation);
    if (!QDir().mkpath(appData))
        return fail("Could not create the application data directory.");

    auto connection = QSqlDatabase::addDatabase("QSQLITE", "pulse-main");
    connection.setDatabaseName(appData + "/pulse_library.db");
    if (!connection.open())
        return fail(connection.lastError().text());

    if (!executeSchema())
        return false;

    return true;
}

bool Database::executeSchema()
{
    QSqlQuery query(db());
    const QStringList statements = {
        "PRAGMA foreign_keys = ON",
        "CREATE TABLE IF NOT EXISTS books ("
        "id INTEGER PRIMARY KEY AUTOINCREMENT, isbn TEXT NOT NULL UNIQUE, title TEXT NOT NULL, "
        "author TEXT NOT NULL, category TEXT NOT NULL, year INTEGER NOT NULL, "
        "total_copies INTEGER NOT NULL DEFAULT 1, available_copies INTEGER NOT NULL DEFAULT 1, "
        "created_at TEXT NOT NULL DEFAULT CURRENT_TIMESTAMP)",
        "CREATE TABLE IF NOT EXISTS members ("
        "id INTEGER PRIMARY KEY AUTOINCREMENT, name TEXT NOT NULL, email TEXT NOT NULL UNIQUE, "
        "phone TEXT, membership_type TEXT NOT NULL DEFAULT 'Standard', active INTEGER NOT NULL DEFAULT 1, "
        "joined_at TEXT NOT NULL DEFAULT CURRENT_TIMESTAMP)",
        "CREATE TABLE IF NOT EXISTS loans ("
        "id INTEGER PRIMARY KEY AUTOINCREMENT, book_id INTEGER NOT NULL, member_id INTEGER NOT NULL, "
        "issue_date TEXT NOT NULL, due_date TEXT NOT NULL, return_date TEXT, status TEXT NOT NULL DEFAULT 'Active', "
        "FOREIGN KEY(book_id) REFERENCES books(id), FOREIGN KEY(member_id) REFERENCES members(id))",
        "CREATE INDEX IF NOT EXISTS idx_loans_status ON loans(status)",
        "CREATE INDEX IF NOT EXISTS idx_books_title ON books(title)",
        "CREATE INDEX IF NOT EXISTS idx_members_name ON members(name)"
    };

    for (const auto& statement : statements) {
        if (!query.exec(statement))
            return fail(query.lastError().text());
    }
    return true;
}

QList<QVariantMap> Database::books(const QString& search) const
{
    QSqlQuery query(db());
    const QString term = "%" + search.trimmed() + "%";
    const QString sql = "SELECT id, isbn, title, author, category, year, total_copies, available_copies "
                        "FROM books WHERE (? = '' OR title LIKE ? OR author LIKE ? OR isbn LIKE ? OR category LIKE ?) "
                        "ORDER BY title COLLATE NOCASE";
    if (!run(query, sql, {search.trimmed(), term, term, term, term}))
        return {};
    return rows(query);
}

QList<QVariantMap> Database::members(const QString& search) const
{
    QSqlQuery query(db());
    const QString term = "%" + search.trimmed() + "%";
    const QString sql = "SELECT m.id, m.name, m.email, m.phone, m.membership_type, m.joined_at, "
                        "COUNT(CASE WHEN l.status = 'Active' THEN 1 END) AS active_loans "
                        "FROM members m LEFT JOIN loans l ON l.member_id = m.id "
                        "WHERE (? = '' OR m.name LIKE ? OR m.email LIKE ? OR m.phone LIKE ?) "
                        "GROUP BY m.id ORDER BY m.name COLLATE NOCASE";
    if (!run(query, sql, {search.trimmed(), term, term, term}))
        return {};
    return rows(query);
}

QList<QVariantMap> Database::activeLoans(const QString& search) const
{
    QSqlQuery query(db());
    const QString term = "%" + search.trimmed() + "%";
    const QString sql = "SELECT l.id, l.book_id, l.member_id, b.title, b.author, m.name AS member_name, "
                        "m.email, l.issue_date, l.due_date, "
                        "CASE WHEN date(l.due_date) < date('now') THEN 'Overdue' ELSE l.status END AS display_status "
                        "FROM loans l JOIN books b ON b.id = l.book_id JOIN members m ON m.id = l.member_id "
                        "WHERE l.status = 'Active' AND (? = '' OR b.title LIKE ? OR m.name LIKE ? OR m.email LIKE ?) "
                        "ORDER BY date(l.due_date) ASC";
    if (!run(query, sql, {search.trimmed(), term, term, term}))
        return {};
    return rows(query);
}

QList<QVariantMap> Database::recentLoans() const
{
    QSqlQuery query(db());
    const QString sql = "SELECT l.id, b.title, m.name AS member_name, l.issue_date, l.due_date, "
                        "COALESCE(l.return_date, '') AS return_date, l.status "
                        "FROM loans l JOIN books b ON b.id = l.book_id JOIN members m ON m.id = l.member_id "
                        "ORDER BY l.id DESC LIMIT 7";
    if (!query.exec(sql))
        return {};
    return rows(query);
}

QVariantMap Database::dashboardStats() const
{
    QVariantMap stats;
    QSqlQuery query(db());
    const QStringList keys = {"books", "available", "members", "active_loans", "overdue", "categories"};
    const QStringList sqls = {
        "SELECT COALESCE(SUM(total_copies), 0) FROM books",
        "SELECT COALESCE(SUM(available_copies), 0) FROM books",
        "SELECT COUNT(*) FROM members WHERE active = 1",
        "SELECT COUNT(*) FROM loans WHERE status = 'Active'",
        "SELECT COUNT(*) FROM loans WHERE status = 'Active' AND date(due_date) < date('now')",
        "SELECT COUNT(DISTINCT category) FROM books"
    };
    for (int i = 0; i < keys.size(); ++i) {
        if (query.exec(sqls.at(i)) && query.next())
            stats.insert(keys.at(i), query.value(0));
        else
            stats.insert(keys.at(i), 0);
    }
    return stats;
}

bool Database::addBook(const QString& isbn, const QString& title, const QString& author,
                       const QString& category, int year, int copies)
{
    QSqlQuery query(db());
    if (!run(query, "INSERT INTO books(isbn,title,author,category,year,total_copies,available_copies) VALUES(?,?,?,?,?,?,?)",
             {isbn.trimmed(), title.trimmed(), author.trimmed(), category.trimmed(), year, copies, copies}))
        return fail(query.lastError().text());
    return true;
}

bool Database::updateBook(int id, const QString& isbn, const QString& title, const QString& author,
                          const QString& category, int year, int copies)
{
    QSqlQuery query(db());
    if (!run(query, "SELECT total_copies, available_copies FROM books WHERE id = ?", {id}) || !query.next())
        return fail("The selected book could not be found.");
    const int checkedOut = query.value(0).toInt() - query.value(1).toInt();
    if (copies < checkedOut)
        return fail(QString("Copies cannot be lower than the %1 copy/copies currently checked out.").arg(checkedOut));
    if (!run(query, "UPDATE books SET isbn=?, title=?, author=?, category=?, year=?, total_copies=?, available_copies=? WHERE id=?",
             {isbn.trimmed(), title.trimmed(), author.trimmed(), category.trimmed(), year, copies, copies - checkedOut, id}))
        return fail(query.lastError().text());
    return true;
}

bool Database::removeBook(int id)
{
    QSqlQuery query(db());
    if (!run(query, "SELECT COUNT(*) FROM loans WHERE book_id = ? AND status = 'Active'", {id}) || !query.next())
        return fail("Could not verify active loans for this book.");
    if (query.value(0).toInt() > 0)
        return fail("Return all active copies before deleting this book.");
    if (!run(query, "DELETE FROM books WHERE id = ?", {id}))
        return fail(query.lastError().text());
    return true;
}

bool Database::addMember(const QString& name, const QString& email, const QString& phone,
                         const QString& membershipType)
{
    QSqlQuery query(db());
    if (!run(query, "INSERT INTO members(name,email,phone,membership_type) VALUES(?,?,?,?)",
             {name.trimmed(), email.trimmed(), phone.trimmed(), membershipType}))
        return fail(query.lastError().text());
    return true;
}

bool Database::updateMember(int id, const QString& name, const QString& email, const QString& phone,
                            const QString& membershipType)
{
    QSqlQuery query(db());
    if (!run(query, "UPDATE members SET name=?, email=?, phone=?, membership_type=? WHERE id=?",
             {name.trimmed(), email.trimmed(), phone.trimmed(), membershipType, id}))
        return fail(query.lastError().text());
    return true;
}

bool Database::removeMember(int id)
{
    QSqlQuery query(db());
    if (!run(query, "SELECT COUNT(*) FROM loans WHERE member_id = ? AND status = 'Active'", {id}) || !query.next())
        return fail("Could not verify active loans for this member.");
    if (query.value(0).toInt() > 0)
        return fail("This member still has an active loan.");
    if (!run(query, "DELETE FROM members WHERE id = ?", {id}))
        return fail(query.lastError().text());
    return true;
}

bool Database::issueBook(int bookId, int memberId, const QDate& dueDate)
{
    QSqlDatabase connection = db();
    if (!connection.transaction())
        return fail(connection.lastError().text());

    QSqlQuery query(connection);
    if (!run(query, "SELECT available_copies FROM books WHERE id=?", {bookId}) || !query.next()) {
        connection.rollback();
        return fail("The selected book could not be found.");
    }
    if (query.value(0).toInt() <= 0) {
        connection.rollback();
        return fail("No available copies remain for this book.");
    }

    if (!run(query, "INSERT INTO loans(book_id,member_id,issue_date,due_date,status) VALUES(?,?,?,?, 'Active')",
             {bookId, memberId, QDate::currentDate().toString(Qt::ISODate), dueDate.toString(Qt::ISODate)})) {
        connection.rollback();
        return fail(query.lastError().text());
    }
    if (!run(query, "UPDATE books SET available_copies = available_copies - 1 WHERE id=?", {bookId})) {
        connection.rollback();
        return fail(query.lastError().text());
    }
    if (!connection.commit())
        return fail(connection.lastError().text());
    return true;
}

bool Database::returnBook(int loanId)
{
    QSqlDatabase connection = db();
    if (!connection.transaction())
        return fail(connection.lastError().text());
    QSqlQuery query(connection);
    if (!run(query, "SELECT book_id FROM loans WHERE id=? AND status='Active'", {loanId}) || !query.next()) {
        connection.rollback();
        return fail("This loan is already returned or no longer exists.");
    }
    const int bookId = query.value(0).toInt();
    if (!run(query, "UPDATE loans SET status='Returned', return_date=? WHERE id=?",
             {QDate::currentDate().toString(Qt::ISODate), loanId}) ||
        !run(query, "UPDATE books SET available_copies = available_copies + 1 WHERE id=?", {bookId})) {
        connection.rollback();
        return fail(query.lastError().text());
    }
    if (!connection.commit())
        return fail(connection.lastError().text());
    return true;
}

bool Database::seedDemoData()
{
    QSqlQuery query(db());
    if (!query.exec("SELECT COUNT(*) FROM books") || !query.next())
        return fail(query.lastError().text());
    if (query.value(0).toInt() > 0)
        return true;

    const QList<QVariantList> demoBooks = {
        {"978-0-06-112008-4", "The Alchemist", "Paulo Coelho", "Fiction", 1988, 4},
        {"978-0-452-28423-4", "1984", "George Orwell", "Dystopian", 1949, 3},
        {"978-0-7432-7356-5", "The Great Gatsby", "F. Scott Fitzgerald", "Classic", 1925, 2},
        {"978-0-14-044913-6", "The Odyssey", "Homer", "Epic", 1996, 2},
        {"978-0-06-231500-7", "Atomic Habits", "James Clear", "Self-growth", 2018, 5},
        {"978-0-7434-2336-3", "The Da Vinci Code", "Dan Brown", "Thriller", 2003, 3}
    };
    for (const auto& book : demoBooks) {
        if (!run(query, "INSERT INTO books(isbn,title,author,category,year,total_copies,available_copies) VALUES(?,?,?,?,?,?,?)",
                 {book.at(0), book.at(1), book.at(2), book.at(3), book.at(4), book.at(5), book.at(5)}))
            return fail(query.lastError().text());
    }

    const QList<QVariantList> demoMembers = {
        {"Maya Chen", "maya.chen@example.com", "+1 555 0101", "Premium"},
        {"Jordan Blake", "jordan.blake@example.com", "+1 555 0102", "Standard"},
        {"Noah Williams", "noah.williams@example.com", "+1 555 0103", "Student"},
        {"Ava Patel", "ava.patel@example.com", "+1 555 0104", "Premium"}
    };
    for (const auto& member : demoMembers) {
        if (!run(query, "INSERT INTO members(name,email,phone,membership_type) VALUES(?,?,?,?)", member))
            return fail(query.lastError().text());
    }

    return true;
}
