#include "mainwindow.h"
#include "database.h"

#include <QAbstractItemView>
#include <QComboBox>
#include <QDateEdit>
#include <QDialog>
#include <QDialogButtonBox>
#include <QFormLayout>
#include <QFrame>
#include <QGridLayout>
#include <QHeaderView>
#include <QLabel>
#include <QLineEdit>
#include <QMessageBox>
#include <QPushButton>
#include <QSpinBox>
#include <QStackedWidget>
#include <QStatusBar>
#include <QTableWidget>
#include <QTableWidgetItem>
#include <QVBoxLayout>
#include <QHBoxLayout>

namespace {
QLabel* label(const QString& text, const QString& objectName = {})
{
    auto* result = new QLabel(text);
    if (!objectName.isEmpty())
        result->setObjectName(objectName);
    result->setWordWrap(true);
    return result;
}

QTableWidgetItem* cell(const QString& text, const QVariant& id = {})
{
    auto* item = new QTableWidgetItem(text);
    if (id.isValid())
        item->setData(Qt::UserRole, id);
    return item;
}

QPushButton* actionButton(const QString& text, const QString& objectName = "primaryButton")
{
    auto* button = new QPushButton(text);
    button->setObjectName(objectName);
    button->setCursor(Qt::PointingHandCursor);
    button->setMinimumHeight(38);
    return button;
}

void prepareTable(QTableWidget* table)
{
    table->setSelectionBehavior(QAbstractItemView::SelectRows);
    table->setSelectionMode(QAbstractItemView::SingleSelection);
    table->setEditTriggers(QAbstractItemView::NoEditTriggers);
    table->setAlternatingRowColors(false);
    table->setShowGrid(false);
    table->verticalHeader()->setVisible(false);
    table->horizontalHeader()->setStretchLastSection(true);
    table->horizontalHeader()->setSectionResizeMode(QHeaderView::ResizeToContents);
    table->horizontalHeader()->setSectionResizeMode(2, QHeaderView::Stretch);
    table->setMinimumHeight(300);
}

QLabel* badge(const QString& text, const QString& kind)
{
    auto* item = label(text, "badge");
    item->setProperty("kind", kind);
    item->setAlignment(Qt::AlignCenter);
    return item;
}
}

MainWindow::MainWindow(QWidget* parent)
    : QMainWindow(parent)
{
    setWindowTitle("Pulse Library — intelligent collection control");
    setMinimumSize(1180, 760);
    resize(1400, 900);

    auto* central = new QWidget;
    auto* shell = new QHBoxLayout(central);
    shell->setContentsMargins(0, 0, 0, 0);
    shell->setSpacing(0);
    shell->addWidget(makeSidebar());

    auto* content = new QWidget;
    auto* contentLayout = new QVBoxLayout(content);
    contentLayout->setContentsMargins(32, 28, 32, 28);
    contentLayout->setSpacing(18);
    contentLayout->addWidget(makeHeader());

    m_pages = new QStackedWidget;
    m_pages->addWidget(makeDashboardPage());
    m_pages->addWidget(makeBooksPage());
    m_pages->addWidget(makeMembersPage());
    m_pages->addWidget(makeCirculationPage());
    contentLayout->addWidget(m_pages, 1);
    shell->addWidget(content, 1);
    setCentralWidget(central);

    setStyleSheet(R"(
        * { font-family: "Inter", "Segoe UI", sans-serif; }
        QMainWindow, QWidget { background: #0b1020; color: #e8ecf8; }
        #sidebar { background: #11172a; border-right: 1px solid #202a45; }
        #brand { color: #f9fbff; font-size: 24px; font-weight: 800; letter-spacing: 2px; }
        #brandAccent { color: #61e7d7; font-size: 10px; font-weight: 700; letter-spacing: 4px; }
        #menuLabel { color: #6e7895; font-size: 10px; font-weight: 700; letter-spacing: 2px; }
        QPushButton#navButton { text-align: left; border: 0; border-radius: 12px; color: #8d98b7; padding: 13px 16px; font-size: 14px; font-weight: 600; }
        QPushButton#navButton:hover { color: #f5f7ff; background: #1b2440; }
        QPushButton#navButton:checked { color: #ffffff; background: #6047d9; }
        #sideFooter { background: #171e35; border: 1px solid #283454; border-radius: 14px; padding: 14px; }
        #pageTitle { color: #f7f9ff; font-size: 28px; font-weight: 800; }
        #pageSubtitle { color: #7e8aa8; font-size: 13px; }
        #statusChip { color: #69ebca; background: #122d31; border: 1px solid #1d685f; border-radius: 14px; padding: 7px 13px; font-size: 12px; font-weight: 700; }
        #hero { background: #161d35; border: 1px solid #29365a; border-radius: 22px; }
        #heroTitle { color: #fbfcff; font-size: 25px; font-weight: 800; }
        #heroText { color: #91a0c5; font-size: 13px; }
        #heroTag { color: #7ef2dc; font-size: 11px; font-weight: 800; letter-spacing: 2px; }
        #metricCard { background: #131a30; border: 1px solid #273452; border-radius: 17px; }
        #metricEyebrow { color: #7985a5; font-size: 11px; font-weight: 700; letter-spacing: 1px; }
        #metricValue { color: #f8faff; font-size: 30px; font-weight: 800; }
        #metricIcon { color: #6b5ae8; font-size: 22px; font-weight: 800; }
        #sectionTitle { color: #f5f7ff; font-size: 16px; font-weight: 800; }
        #panel { background: #11172a; border: 1px solid #202d4b; border-radius: 18px; }
        QLineEdit, QComboBox, QDateEdit, QSpinBox { color: #eff3ff; background: #151e35; border: 1px solid #2a3a5f; border-radius: 10px; padding: 10px 12px; selection-background-color: #6047d9; }
        QLineEdit:focus, QComboBox:focus, QDateEdit:focus, QSpinBox:focus { border: 1px solid #6b5ae8; }
        QComboBox QAbstractItemView { background: #161e35; color: #eef2ff; selection-background-color: #6047d9; }
        QPushButton#primaryButton { color: #ffffff; background: #6047d9; border: 0; border-radius: 10px; padding: 10px 16px; font-weight: 700; }
        QPushButton#primaryButton:hover { background: #765fe8; }
        QPushButton#secondaryButton { color: #b4c0df; background: #1b2540; border: 1px solid #304269; border-radius: 10px; padding: 10px 16px; font-weight: 700; }
        QPushButton#secondaryButton:hover { color: #ffffff; background: #263557; }
        QPushButton#dangerButton { color: #ffb2c1; background: #3b1d32; border: 1px solid #713047; border-radius: 10px; padding: 10px 16px; font-weight: 700; }
        QPushButton#dangerButton:hover { color: #ffffff; background: #7b304c; }
        QTableWidget { background: transparent; border: 0; color: #dce4fb; font-size: 13px; outline: 0; }
        QTableWidget::item { padding: 12px 8px; border-bottom: 1px solid #202b48; }
        QTableWidget::item:selected { background: #27345a; color: #ffffff; }
        QHeaderView::section { background: #18223b; color: #7f8daf; border: 0; padding: 11px 8px; font-size: 10px; font-weight: 800; letter-spacing: 1px; }
        #badge { border-radius: 9px; padding: 5px 10px; font-size: 11px; font-weight: 800; }
        #toast { background: #18363a; border: 1px solid #2e887a; border-radius: 10px; color: #83f3d7; padding: 9px 14px; font-weight: 700; }
        QDialog { background: #11172a; }
        QDialog QLabel { color: #b5c1df; }
        QScrollBar:vertical { background: #0e1426; width: 10px; margin: 3px; }
        QScrollBar::handle:vertical { background: #2d3b61; border-radius: 5px; min-height: 30px; }
    )");

    m_pages->setCurrentIndex(0);
    refreshAll();
}

QWidget* MainWindow::makeSidebar()
{
    auto* sidebar = new QWidget;
    sidebar->setObjectName("sidebar");
    sidebar->setFixedWidth(228);
    auto* layout = new QVBoxLayout(sidebar);
    layout->setContentsMargins(20, 28, 20, 22);
    layout->setSpacing(9);

    layout->addWidget(label("PULSE", "brand"));
    layout->addWidget(label("LIBRARY OS", "brandAccent"));
    layout->addSpacing(42);
    layout->addWidget(label("WORKSPACE", "menuLabel"));
    layout->addSpacing(6);
    layout->addWidget(navButton("▦   Overview", "", 0));
    layout->addWidget(navButton("▤   Collection", "", 1));
    layout->addWidget(navButton("♙   Members", "", 2));
    layout->addWidget(navButton("↗   Circulation", "", 3));
    layout->addStretch(1);

    auto* footer = new QFrame;
    footer->setObjectName("sideFooter");
    auto* footerLayout = new QVBoxLayout(footer);
    footerLayout->setContentsMargins(12, 10, 12, 10);
    footerLayout->addWidget(label("SYSTEM STATUS", "menuLabel"));
    auto* online = label("●  Database online");
    online->setStyleSheet("color: #68e7c7; font-weight: 700; font-size: 12px;");
    footerLayout->addWidget(online);
    footerLayout->addWidget(label("Local-first • SQLite powered"));
    layout->addWidget(footer);
    return sidebar;
}

QPushButton* MainWindow::navButton(const QString& text, const QString&, int index)
{
    auto* button = new QPushButton(text);
    button->setObjectName("navButton");
    button->setCheckable(true);
    button->setAutoExclusive(true);
    button->setCursor(Qt::PointingHandCursor);
    if (index == 0)
        button->setChecked(true);
    connect(button, &QPushButton::clicked, this, [this, index] { showPage(index); });
    return button;
}

QWidget* MainWindow::makeHeader()
{
    auto* header = new QWidget;
    auto* layout = new QHBoxLayout(header);
    layout->setContentsMargins(0, 0, 0, 0);
    auto* titles = new QVBoxLayout;
    titles->setSpacing(2);
    m_pageTitle = label("Good morning, librarian", "pageTitle");
    m_pageSubtitle = label("Your collection, beautifully under control.", "pageSubtitle");
    titles->addWidget(m_pageTitle);
    titles->addWidget(m_pageSubtitle);
    layout->addLayout(titles);
    layout->addStretch();
    auto* chip = label("●  ALL SYSTEMS NOMINAL", "statusChip");
    chip->setAlignment(Qt::AlignCenter);
    layout->addWidget(chip);
    return header;
}

QWidget* MainWindow::makeDashboardPage()
{
    auto* page = new QWidget;
    auto* layout = new QVBoxLayout(page);
    layout->setContentsMargins(0, 0, 0, 0);
    layout->setSpacing(18);

    auto* hero = new QFrame;
    hero->setObjectName("hero");
    auto* heroLayout = new QHBoxLayout(hero);
    heroLayout->setContentsMargins(28, 23, 28, 23);
    auto* heroCopy = new QVBoxLayout;
    heroCopy->setSpacing(6);
    heroCopy->addWidget(label("COLLECTION INTELLIGENCE", "heroTag"));
    heroCopy->addWidget(label("Make every story count.", "heroTitle"));
    heroCopy->addWidget(label("Track your books, members, and lending rhythm from one calm command center.", "heroText"));
    heroLayout->addLayout(heroCopy);
    heroLayout->addStretch();
    auto* signal = label("✦\n\nLIVE\nSIGNAL");
    signal->setAlignment(Qt::AlignCenter);
    signal->setStyleSheet("color: #61e7d7; font-size: 14px; font-weight: 800; border: 1px solid #2c7c78; border-radius: 18px; padding: 12px 19px;");
    heroLayout->addWidget(signal);
    layout->addWidget(hero);

    auto* metrics = new QGridLayout;
    metrics->setSpacing(14);
    auto* books = makeMetricCard("TOTAL COLLECTION", "0", "#6b5ae8", "BK");
    auto* available = makeMetricCard("READY TO GO", "0", "#1fc8a5", "GO");
    auto* members = makeMetricCard("ACTIVE MEMBERS", "0", "#f09a5b", "ID");
    auto* loans = makeMetricCard("OUT IN THE WILD", "0", "#e95d91", "↗");
    m_bookMetric = books->findChild<QLabel*>("metricValue");
    m_availableMetric = available->findChild<QLabel*>("metricValue");
    m_memberMetric = members->findChild<QLabel*>("metricValue");
    m_loanMetric = loans->findChild<QLabel*>("metricValue");
    metrics->addWidget(books, 0, 0);
    metrics->addWidget(available, 0, 1);
    metrics->addWidget(members, 0, 2);
    metrics->addWidget(loans, 0, 3);
    layout->addLayout(metrics);

    auto* lower = new QHBoxLayout;
    lower->setSpacing(18);
    auto* recentPanel = new QFrame;
    recentPanel->setObjectName("panel");
    auto* recentLayout = new QVBoxLayout(recentPanel);
    recentLayout->setContentsMargins(20, 18, 20, 12);
    auto* recentTitle = new QHBoxLayout;
    recentTitle->addWidget(label("Recent movement", "sectionTitle"));
    recentTitle->addStretch();
    recentTitle->addWidget(label("LAST 7 EVENTS", "menuLabel"));
    recentLayout->addLayout(recentTitle);
    m_recentTable = makeTable({"TITLE", "MEMBER", "ISSUED", "DUE", "STATUS"});
    m_recentTable->setMinimumHeight(260);
    recentLayout->addWidget(m_recentTable);
    lower->addWidget(recentPanel, 1);

    auto* pulse = new QFrame;
    pulse->setObjectName("panel");
    pulse->setMinimumWidth(220);
    auto* pulseLayout = new QVBoxLayout(pulse);
    pulseLayout->setContentsMargins(20, 18, 20, 18);
    pulseLayout->addWidget(label("Library pulse", "sectionTitle"));
    pulseLayout->addSpacing(14);
    m_overdueMetric = label("0", "metricValue");
    pulseLayout->addWidget(m_overdueMetric);
    pulseLayout->addWidget(label("overdue returns", "pageSubtitle"));
    pulseLayout->addSpacing(18);
    auto* line = new QFrame;
    line->setFrameShape(QFrame::HLine);
    line->setStyleSheet("color: #263452;");
    pulseLayout->addWidget(line);
    pulseLayout->addSpacing(10);
    pulseLayout->addWidget(label("Keep your circulation rhythm healthy. A quick return today keeps the whole collection moving.", "heroText"));
    pulseLayout->addStretch();
    auto* browse = actionButton("Open circulation →");
    browse->setObjectName("secondaryButton");
    connect(browse, &QPushButton::clicked, this, [this] { showPage(3); });
    pulseLayout->addWidget(browse);
    lower->addWidget(pulse);
    layout->addLayout(lower, 1);
    return page;
}

QWidget* MainWindow::makeMetricCard(const QString& eyebrow, const QString& value, const QString& accent, const QString& icon)
{
    auto* card = new QFrame;
    card->setObjectName("metricCard");
    card->setStyleSheet(QString("QFrame#metricCard { border-top: 3px solid %1; }").arg(accent));
    auto* layout = new QVBoxLayout(card);
    layout->setContentsMargins(18, 15, 18, 15);
    auto* top = new QHBoxLayout;
    auto* caption = label(eyebrow, "metricEyebrow");
    top->addWidget(caption);
    top->addStretch();
    auto* iconLabel = label(icon, "metricIcon");
    iconLabel->setStyleSheet(QString("color: %1; font-size: 13px; font-weight: 900;").arg(accent));
    top->addWidget(iconLabel);
    layout->addLayout(top);
    auto* number = label(value, "metricValue");
    number->setStyleSheet(QString("color: %1; font-size: 30px; font-weight: 800;").arg(accent));
    layout->addWidget(number);
    return card;
}

QWidget* MainWindow::makeBooksPage()
{
    auto* page = new QWidget;
    auto* layout = new QVBoxLayout(page);
    layout->setContentsMargins(0, 0, 0, 0);
    layout->setSpacing(14);
    auto* top = new QHBoxLayout;
    top->addWidget(label("Your collection", "sectionTitle"));
    top->addStretch();
    m_bookSearch = new QLineEdit;
    m_bookSearch->setPlaceholderText("Search title, author, ISBN, category...");
    m_bookSearch->setMinimumWidth(280);
    top->addWidget(m_bookSearch);
    auto* add = actionButton("+  Add book");
    top->addWidget(add);
    layout->addLayout(top);
    auto* panel = new QFrame;
    panel->setObjectName("panel");
    auto* panelLayout = new QVBoxLayout(panel);
    panelLayout->setContentsMargins(12, 12, 12, 12);
    m_booksTable = makeTable({"ID", "ISBN", "TITLE", "AUTHOR", "CATEGORY", "YEAR", "STOCK"});
    m_booksTable->setColumnHidden(0, true);
    panelLayout->addWidget(m_booksTable);
    auto* actions = new QHBoxLayout;
    actions->addWidget(label("Select a row to edit or remove a title.", "pageSubtitle"));
    actions->addStretch();
    auto* edit = actionButton("Edit selected", "secondaryButton");
    auto* remove = actionButton("Remove", "dangerButton");
    actions->addWidget(edit);
    actions->addWidget(remove);
    panelLayout->addLayout(actions);
    layout->addWidget(panel, 1);
    connect(m_bookSearch, &QLineEdit::textChanged, this, &MainWindow::refreshBooks);
    connect(add, &QPushButton::clicked, this, [this] { showBookDialog(); });
    connect(edit, &QPushButton::clicked, this, [this] { showBookDialog(selectedId(m_booksTable)); });
    connect(remove, &QPushButton::clicked, this, &MainWindow::removeSelectedBook);
    return page;
}

QWidget* MainWindow::makeMembersPage()
{
    auto* page = new QWidget;
    auto* layout = new QVBoxLayout(page);
    layout->setContentsMargins(0, 0, 0, 0);
    layout->setSpacing(14);
    auto* top = new QHBoxLayout;
    top->addWidget(label("Member directory", "sectionTitle"));
    top->addStretch();
    m_memberSearch = new QLineEdit;
    m_memberSearch->setPlaceholderText("Search name, email, phone...");
    m_memberSearch->setMinimumWidth(270);
    top->addWidget(m_memberSearch);
    auto* add = actionButton("+  Add member");
    top->addWidget(add);
    layout->addLayout(top);
    auto* panel = new QFrame;
    panel->setObjectName("panel");
    auto* panelLayout = new QVBoxLayout(panel);
    panelLayout->setContentsMargins(12, 12, 12, 12);
    m_membersTable = makeTable({"ID", "NAME", "EMAIL", "PHONE", "TIER", "ACTIVE LOANS", "JOINED"});
    m_membersTable->setColumnHidden(0, true);
    panelLayout->addWidget(m_membersTable);
    auto* actions = new QHBoxLayout;
    actions->addWidget(label("Member records stay local and searchable.", "pageSubtitle"));
    actions->addStretch();
    auto* edit = actionButton("Edit selected", "secondaryButton");
    auto* remove = actionButton("Remove", "dangerButton");
    actions->addWidget(edit);
    actions->addWidget(remove);
    panelLayout->addLayout(actions);
    layout->addWidget(panel, 1);
    connect(m_memberSearch, &QLineEdit::textChanged, this, &MainWindow::refreshMembers);
    connect(add, &QPushButton::clicked, this, [this] { showMemberDialog(); });
    connect(edit, &QPushButton::clicked, this, [this] { showMemberDialog(selectedId(m_membersTable)); });
    connect(remove, &QPushButton::clicked, this, &MainWindow::removeSelectedMember);
    return page;
}

QWidget* MainWindow::makeCirculationPage()
{
    auto* page = new QWidget;
    auto* layout = new QVBoxLayout(page);
    layout->setContentsMargins(0, 0, 0, 0);
    layout->setSpacing(14);
    auto* top = new QHBoxLayout;
    top->addWidget(label("Circulation desk", "sectionTitle"));
    top->addStretch();
    m_loanSearch = new QLineEdit;
    m_loanSearch->setPlaceholderText("Search active loans...");
    m_loanSearch->setMinimumWidth(255);
    top->addWidget(m_loanSearch);
    auto* issue = actionButton("↗  Issue a book");
    top->addWidget(issue);
    layout->addLayout(top);
    auto* panel = new QFrame;
    panel->setObjectName("panel");
    auto* panelLayout = new QVBoxLayout(panel);
    panelLayout->setContentsMargins(12, 12, 12, 12);
    m_loansTable = makeTable({"ID", "BOOK", "MEMBER", "ISSUED", "DUE", "STATUS"});
    m_loansTable->setColumnHidden(0, true);
    panelLayout->addWidget(m_loansTable);
    auto* actions = new QHBoxLayout;
    actions->addWidget(label("Overdue records are highlighted automatically.", "pageSubtitle"));
    actions->addStretch();
    auto* returnButton = actionButton("Return selected", "secondaryButton");
    actions->addWidget(returnButton);
    panelLayout->addLayout(actions);
    layout->addWidget(panel, 1);
    connect(m_loanSearch, &QLineEdit::textChanged, this, &MainWindow::refreshLoans);
    connect(issue, &QPushButton::clicked, this, &MainWindow::showIssueDialog);
    connect(returnButton, &QPushButton::clicked, this, &MainWindow::returnSelectedLoan);
    return page;
}

QTableWidget* MainWindow::makeTable(const QStringList& headers)
{
    auto* table = new QTableWidget;
    table->setColumnCount(headers.size());
    table->setHorizontalHeaderLabels(headers);
    prepareTable(table);
    return table;
}

void MainWindow::showPage(int index)
{
    m_pages->setCurrentIndex(index);
    const QStringList titles = {"Good morning, librarian", "Collection control", "Member directory", "Circulation desk"};
    const QStringList subtitles = {
        "Your collection, beautifully under control.",
        "Every title, edition, and available copy in one place.",
        "Know your readers. Keep the community connected.",
        "Issue, return, and keep the lending rhythm moving."
    };
    m_pageTitle->setText(titles.value(index));
    m_pageSubtitle->setText(subtitles.value(index));
    if (index == 0) refreshAll();
    if (index == 1) refreshBooks();
    if (index == 2) refreshMembers();
    if (index == 3) refreshLoans();
}

void MainWindow::refreshAll()
{
    const auto stats = Database::instance().dashboardStats();
    if (m_bookMetric) m_bookMetric->setText(QString::number(stats.value("books").toInt()));
    if (m_availableMetric) m_availableMetric->setText(QString::number(stats.value("available").toInt()));
    if (m_memberMetric) m_memberMetric->setText(QString::number(stats.value("members").toInt()));
    if (m_loanMetric) m_loanMetric->setText(QString::number(stats.value("active_loans").toInt()));
    if (m_overdueMetric) m_overdueMetric->setText(QString::number(stats.value("overdue").toInt()));
    if (!m_recentTable) return;
    const auto recent = Database::instance().recentLoans();
    m_recentTable->setRowCount(0);
    for (const auto& row : recent) {
        const int r = m_recentTable->rowCount();
        m_recentTable->insertRow(r);
        m_recentTable->setItem(r, 0, cell(row.value("title").toString()));
        m_recentTable->setItem(r, 1, cell(row.value("member_name").toString()));
        m_recentTable->setItem(r, 2, cell(row.value("issue_date").toString()));
        m_recentTable->setItem(r, 3, cell(row.value("due_date").toString()));
        auto* status = badge(row.value("status").toString(), row.value("status").toString().toLower());
        m_recentTable->setCellWidget(r, 4, status);
    }
}

void MainWindow::refreshBooks()
{
    if (!m_booksTable) return;
    const auto records = Database::instance().books(m_bookSearch ? m_bookSearch->text() : QString{});
    m_booksTable->setRowCount(0);
    for (const auto& row : records) {
        const int r = m_booksTable->rowCount();
        m_booksTable->insertRow(r);
        m_booksTable->setItem(r, 0, cell(row.value("id").toString(), row.value("id")));
        m_booksTable->setItem(r, 1, cell(row.value("isbn").toString()));
        m_booksTable->setItem(r, 2, cell(row.value("title").toString()));
        m_booksTable->setItem(r, 3, cell(row.value("author").toString()));
        m_booksTable->setItem(r, 4, cell(row.value("category").toString()));
        m_booksTable->setItem(r, 5, cell(row.value("year").toString()));
        const int available = row.value("available_copies").toInt();
        const int total = row.value("total_copies").toInt();
        auto* stock = cell(QString("%1 / %2").arg(available).arg(total));
        stock->setForeground(available > 0 ? QColor("#72e8c8") : QColor("#ff8aa8"));
        m_booksTable->setItem(r, 6, stock);
    }
}

void MainWindow::refreshMembers()
{
    if (!m_membersTable) return;
    const auto records = Database::instance().members(m_memberSearch ? m_memberSearch->text() : QString{});
    m_membersTable->setRowCount(0);
    for (const auto& row : records) {
        const int r = m_membersTable->rowCount();
        m_membersTable->insertRow(r);
        m_membersTable->setItem(r, 0, cell(row.value("id").toString(), row.value("id")));
        m_membersTable->setItem(r, 1, cell(row.value("name").toString()));
        m_membersTable->setItem(r, 2, cell(row.value("email").toString()));
        m_membersTable->setItem(r, 3, cell(row.value("phone").toString()));
        m_membersTable->setItem(r, 4, cell(row.value("membership_type").toString()));
        m_membersTable->setItem(r, 5, cell(row.value("active_loans").toString()));
        m_membersTable->setItem(r, 6, cell(row.value("joined_at").toString().left(10)));
    }
}

void MainWindow::refreshLoans()
{
    if (!m_loansTable) return;
    const auto records = Database::instance().activeLoans(m_loanSearch ? m_loanSearch->text() : QString{});
    m_loansTable->setRowCount(0);
    for (const auto& row : records) {
        const int r = m_loansTable->rowCount();
        m_loansTable->insertRow(r);
        m_loansTable->setItem(r, 0, cell(row.value("id").toString(), row.value("id")));
        m_loansTable->setItem(r, 1, cell(row.value("title").toString()));
        m_loansTable->setItem(r, 2, cell(row.value("member_name").toString()));
        m_loansTable->setItem(r, 3, cell(row.value("issue_date").toString()));
        m_loansTable->setItem(r, 4, cell(row.value("due_date").toString()));
        const QString status = row.value("display_status").toString();
        m_loansTable->setCellWidget(r, 5, badge(status, status.toLower()));
        if (status == "Overdue") {
            for (int c = 0; c < 5; ++c)
                m_loansTable->item(r, c)->setForeground(QColor("#ff9bb2"));
        }
    }
}

int MainWindow::selectedId(QTableWidget* table) const
{
    if (!table || !table->currentItem()) return -1;
    const int row = table->currentRow();
    if (row < 0 || !table->item(row, 0)) return -1;
    return table->item(row, 0)->data(Qt::UserRole).toInt();
}

void MainWindow::notify(const QString& message, bool error)
{
    if (!m_toast) {
        m_toast = label(message, "toast");
        statusBar()->addPermanentWidget(m_toast);
    }
    m_toast->setText(message);
    m_toast->setStyleSheet(error
        ? "background: #462333; border: 1px solid #a44965; border-radius: 10px; color: #ffb4c7; padding: 9px 14px; font-weight: 700;"
        : "background: #18363a; border: 1px solid #2e887a; border-radius: 10px; color: #83f3d7; padding: 9px 14px; font-weight: 700;");
    m_toast->show();
}

void MainWindow::showBookDialog(int id)
{
    QDialog dialog(this);
    dialog.setWindowTitle(id < 0 ? "Add a book" : "Edit book");
    dialog.setMinimumWidth(420);
    auto* form = new QFormLayout(&dialog);
    form->setContentsMargins(24, 22, 24, 16);
    auto* isbn = new QLineEdit;
    auto* title = new QLineEdit;
    auto* author = new QLineEdit;
    auto* category = new QLineEdit;
    auto* year = new QSpinBox;
    auto* copies = new QSpinBox;
    year->setRange(1000, 2200);
    year->setValue(2026);
    copies->setRange(1, 999);
    copies->setValue(1);
    if (id >= 0) {
        for (const auto& row : Database::instance().books()) {
            if (row.value("id").toInt() == id) {
                isbn->setText(row.value("isbn").toString());
                title->setText(row.value("title").toString());
                author->setText(row.value("author").toString());
                category->setText(row.value("category").toString());
                year->setValue(row.value("year").toInt());
                copies->setValue(row.value("total_copies").toInt());
                break;
            }
        }
    }
    form->addRow("ISBN", isbn);
    form->addRow("Title", title);
    form->addRow("Author", author);
    form->addRow("Category", category);
    form->addRow("Publication year", year);
    form->addRow("Total copies", copies);
    auto* buttons = new QDialogButtonBox(QDialogButtonBox::Save | QDialogButtonBox::Cancel);
    form->addRow(buttons);
    connect(buttons, &QDialogButtonBox::rejected, &dialog, &QDialog::reject);
    connect(buttons, &QDialogButtonBox::accepted, &dialog, [&] {
        if (isbn->text().trimmed().isEmpty() || title->text().trimmed().isEmpty() || author->text().trimmed().isEmpty()) {
            QMessageBox::warning(&dialog, "Missing details", "ISBN, title, and author are required.");
            return;
        }
        const bool ok = id < 0
            ? Database::instance().addBook(isbn->text(), title->text(), author->text(), category->text(), year->value(), copies->value())
            : Database::instance().updateBook(id, isbn->text(), title->text(), author->text(), category->text(), year->value(), copies->value());
        if (!ok) {
            QMessageBox::warning(&dialog, "Could not save book", Database::instance().lastError());
            return;
        }
        dialog.accept();
    });
    if (dialog.exec() == QDialog::Accepted) {
        refreshAll();
        refreshBooks();
        notify(id < 0 ? "Book added to the collection." : "Book details updated.");
    }
}

void MainWindow::showMemberDialog(int id)
{
    QDialog dialog(this);
    dialog.setWindowTitle(id < 0 ? "Add a member" : "Edit member");
    dialog.setMinimumWidth(420);
    auto* form = new QFormLayout(&dialog);
    form->setContentsMargins(24, 22, 24, 16);
    auto* name = new QLineEdit;
    auto* email = new QLineEdit;
    auto* phone = new QLineEdit;
    auto* tier = new QComboBox;
    tier->addItems({"Standard", "Student", "Premium", "Researcher"});
    if (id >= 0) {
        for (const auto& row : Database::instance().members()) {
            if (row.value("id").toInt() == id) {
                name->setText(row.value("name").toString());
                email->setText(row.value("email").toString());
                phone->setText(row.value("phone").toString());
                tier->setCurrentText(row.value("membership_type").toString());
                break;
            }
        }
    }
    form->addRow("Full name", name);
    form->addRow("Email", email);
    form->addRow("Phone", phone);
    form->addRow("Membership tier", tier);
    auto* buttons = new QDialogButtonBox(QDialogButtonBox::Save | QDialogButtonBox::Cancel);
    form->addRow(buttons);
    connect(buttons, &QDialogButtonBox::rejected, &dialog, &QDialog::reject);
    connect(buttons, &QDialogButtonBox::accepted, &dialog, [&] {
        if (name->text().trimmed().isEmpty() || email->text().trimmed().isEmpty()) {
            QMessageBox::warning(&dialog, "Missing details", "Name and email are required.");
            return;
        }
        const bool ok = id < 0
            ? Database::instance().addMember(name->text(), email->text(), phone->text(), tier->currentText())
            : Database::instance().updateMember(id, name->text(), email->text(), phone->text(), tier->currentText());
        if (!ok) {
            QMessageBox::warning(&dialog, "Could not save member", Database::instance().lastError());
            return;
        }
        dialog.accept();
    });
    if (dialog.exec() == QDialog::Accepted) {
        refreshAll();
        refreshMembers();
        notify(id < 0 ? "Member added to the directory." : "Member details updated.");
    }
}

void MainWindow::removeSelectedBook()
{
    const int id = selectedId(m_booksTable);
    if (id < 0) {
        notify("Select a book first.", true);
        return;
    }
    if (QMessageBox::question(this, "Remove book", "Remove this book from the collection?") != QMessageBox::Yes)
        return;
    if (!Database::instance().removeBook(id)) {
        notify(Database::instance().lastError(), true);
        return;
    }
    refreshAll();
    refreshBooks();
    notify("Book removed from the collection.");
}

void MainWindow::removeSelectedMember()
{
    const int id = selectedId(m_membersTable);
    if (id < 0) {
        notify("Select a member first.", true);
        return;
    }
    if (QMessageBox::question(this, "Remove member", "Remove this member from the directory?") != QMessageBox::Yes)
        return;
    if (!Database::instance().removeMember(id)) {
        notify(Database::instance().lastError(), true);
        return;
    }
    refreshAll();
    refreshMembers();
    notify("Member removed from the directory.");
}

void MainWindow::populateBookSelectors()
{
    if (!m_issueBookCombo || !m_issueMemberCombo) return;
    m_issueBookCombo->clear();
    for (const auto& row : Database::instance().books()) {
        if (row.value("available_copies").toInt() > 0)
            m_issueBookCombo->addItem(QString("%1  ·  %2 available").arg(row.value("title").toString()).arg(row.value("available_copies").toInt()), row.value("id"));
    }
    m_issueMemberCombo->clear();
    for (const auto& row : Database::instance().members())
        m_issueMemberCombo->addItem(QString("%1  ·  %2").arg(row.value("name").toString(), row.value("membership_type").toString()), row.value("id"));
}

void MainWindow::showIssueDialog()
{
    QDialog dialog(this);
    dialog.setWindowTitle("Issue a book");
    dialog.setMinimumWidth(460);
    auto* form = new QFormLayout(&dialog);
    form->setContentsMargins(24, 22, 24, 16);
    m_issueBookCombo = new QComboBox;
    m_issueMemberCombo = new QComboBox;
    m_dueDateEdit = new QDateEdit(QDate::currentDate().addDays(14));
    m_dueDateEdit->setCalendarPopup(true);
    m_dueDateEdit->setDisplayFormat("dd MMM yyyy");
    populateBookSelectors();
    form->addRow("Book", m_issueBookCombo);
    form->addRow("Member", m_issueMemberCombo);
    form->addRow("Due date", m_dueDateEdit);
    auto* buttons = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel);
    form->addRow(buttons);
    connect(buttons, &QDialogButtonBox::rejected, &dialog, &QDialog::reject);
    connect(buttons, &QDialogButtonBox::accepted, &dialog, [&] {
        if (m_issueBookCombo->count() == 0 || m_issueMemberCombo->count() == 0) {
            QMessageBox::warning(&dialog, "Nothing to issue", "You need at least one available book and one member.");
            return;
        }
        if (m_dueDateEdit->date() <= QDate::currentDate()) {
            QMessageBox::warning(&dialog, "Invalid due date", "Choose a due date in the future.");
            return;
        }
        if (!Database::instance().issueBook(m_issueBookCombo->currentData().toInt(), m_issueMemberCombo->currentData().toInt(), m_dueDateEdit->date())) {
            QMessageBox::warning(&dialog, "Could not issue book", Database::instance().lastError());
            return;
        }
        dialog.accept();
    });
    if (dialog.exec() == QDialog::Accepted) {
        refreshAll();
        refreshLoans();
        notify("Book issued. The collection has been updated.");
    }
    m_issueBookCombo = nullptr;
    m_issueMemberCombo = nullptr;
    m_dueDateEdit = nullptr;
}

void MainWindow::returnSelectedLoan()
{
    const int id = selectedId(m_loansTable);
    if (id < 0) {
        notify("Select an active loan first.", true);
        return;
    }
    if (!Database::instance().returnBook(id)) {
        notify(Database::instance().lastError(), true);
        return;
    }
    refreshAll();
    refreshLoans();
    notify("Book returned. Availability restored.");
}
