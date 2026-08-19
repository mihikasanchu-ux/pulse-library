#pragma once

#include <QMainWindow>

class QLabel;
class QLineEdit;
class QComboBox;
class QDateEdit;
class QSpinBox;
class QStackedWidget;
class QTableWidget;
class QPushButton;

class MainWindow final : public QMainWindow
{
    Q_OBJECT

public:
    explicit MainWindow(QWidget* parent = nullptr);

private slots:
    void showPage(int index);
    void refreshAll();
    void refreshBooks();
    void refreshMembers();
    void refreshLoans();
    void showBookDialog(int id = -1);
    void showMemberDialog(int id = -1);
    void removeSelectedBook();
    void removeSelectedMember();
    void showIssueDialog();
    void returnSelectedLoan();

private:
    QWidget* makeSidebar();
    QWidget* makeHeader();
    QWidget* makeDashboardPage();
    QWidget* makeBooksPage();
    QWidget* makeMembersPage();
    QWidget* makeCirculationPage();
    QTableWidget* makeTable(const QStringList& headers);
    QWidget* makeMetricCard(const QString& eyebrow, const QString& value, const QString& accent, const QString& icon);
    QPushButton* navButton(const QString& text, const QString& icon, int index);
    void notify(const QString& message, bool error = false);
    int selectedId(QTableWidget* table) const;
    void populateBookSelectors();

    QStackedWidget* m_pages = nullptr;
    QLabel* m_pageTitle = nullptr;
    QLabel* m_pageSubtitle = nullptr;
    QLabel* m_toast = nullptr;
    QLabel* m_bookMetric = nullptr;
    QLabel* m_availableMetric = nullptr;
    QLabel* m_memberMetric = nullptr;
    QLabel* m_loanMetric = nullptr;
    QLabel* m_overdueMetric = nullptr;
    QLineEdit* m_bookSearch = nullptr;
    QLineEdit* m_memberSearch = nullptr;
    QLineEdit* m_loanSearch = nullptr;
    QTableWidget* m_booksTable = nullptr;
    QTableWidget* m_membersTable = nullptr;
    QTableWidget* m_loansTable = nullptr;
    QTableWidget* m_recentTable = nullptr;
    QComboBox* m_issueBookCombo = nullptr;
    QComboBox* m_issueMemberCombo = nullptr;
    QDateEdit* m_dueDateEdit = nullptr;
};
