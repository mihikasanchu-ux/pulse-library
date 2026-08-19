#pragma once

#include <QDate>
#include <QList>
#include <QVariantMap>
#include <QString>

class Database final
{
public:
    static Database& instance();

    bool open();
    QString lastError() const;

    QList<QVariantMap> books(const QString& search = {}) const;
    QList<QVariantMap> members(const QString& search = {}) const;
    QList<QVariantMap> activeLoans(const QString& search = {}) const;
    QList<QVariantMap> recentLoans() const;

    QVariantMap dashboardStats() const;
    bool addBook(const QString& isbn, const QString& title, const QString& author,
                 const QString& category, int year, int copies);
    bool updateBook(int id, const QString& isbn, const QString& title, const QString& author,
                    const QString& category, int year, int copies);
    bool removeBook(int id);

    bool addMember(const QString& name, const QString& email, const QString& phone,
                   const QString& membershipType);
    bool updateMember(int id, const QString& name, const QString& email, const QString& phone,
                      const QString& membershipType);
    bool removeMember(int id);

    bool issueBook(int bookId, int memberId, const QDate& dueDate);
    bool returnBook(int loanId);
    bool seedDemoData();

private:
    Database() = default;
    Database(const Database&) = delete;
    Database& operator=(const Database&) = delete;

    bool executeSchema();
    bool fail(const QString& error);
    QString m_lastError;
};
