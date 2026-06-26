#include "mainwindow.h"
#include <QMessageBox>
#include <QDate>
#include <QHeaderView>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QGroupBox>
#include <QDialogButtonBox>
#include <QJsonDocument>
#include <QJsonObject>
#include <QJsonArray>
#include <QUrlQuery>
#include <QNetworkRequest>

MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent)
    , currentPage(1)
    , pageSize(10)
    , isLoggedIn(false)
    , selectedBookId(-1)
    , selectedReaderId(-1)
    , selectedRecordId(-1)
{
    networkManager = new QNetworkAccessManager(this);
    setupUI();
    setupLoginUI();
}

MainWindow::~MainWindow()
{
}

void MainWindow::setupUI()
{
    setWindowTitle("图书管理系统");
    resize(1200, 700);

    stackedWidget = new QStackedWidget(this);
    setCentralWidget(stackedWidget);
}

void MainWindow::setupLoginUI()
{
    QWidget *loginWidget = new QWidget();
    QVBoxLayout *mainLayout = new QVBoxLayout(loginWidget);

    QLabel *titleLabel = new QLabel("图书管理系统");
    titleLabel->setStyleSheet("font-size: 28px; font-weight: bold; color: #2c3e50;");
    titleLabel->setAlignment(Qt::AlignCenter);
    mainLayout->addWidget(titleLabel);

    mainLayout->addStretch();

    QGroupBox *loginBox = new QGroupBox("用户登录");
    QFormLayout *formLayout = new QFormLayout(loginBox);

    usernameEdit = new QLineEdit();
    usernameEdit->setPlaceholderText("请输入用户名");
    passwordEdit = new QLineEdit();
    passwordEdit->setPlaceholderText("请输入密码");
    passwordEdit->setEchoMode(QLineEdit::Password);

    formLayout->addRow("用户名:", usernameEdit);
    formLayout->addRow("密码:", passwordEdit);

    loginButton = new QPushButton("登录");
    loginButton->setStyleSheet("background-color: #3498db; color: white; font-size: 14px; padding: 8px;");
    formLayout->addRow("", loginButton);

    loginErrorLabel = new QLabel();
    loginErrorLabel->setStyleSheet("color: red;");
    loginErrorLabel->setVisible(false);
    formLayout->addRow("", loginErrorLabel);

    mainLayout->addWidget(loginBox);
    mainLayout->addStretch();

    QLabel *infoLabel = new QLabel("测试账号: admin / 123456  或  user1 / 123456");
    infoLabel->setStyleSheet("color: #7f8c8d;");
    infoLabel->setAlignment(Qt::AlignCenter);
    mainLayout->addWidget(infoLabel);

    stackedWidget->addWidget(loginWidget);

    connect(loginButton, &QPushButton::clicked, this, &MainWindow::onLoginClicked);
}

void MainWindow::setupMainUI()
{
    QWidget *mainWidget = new QWidget();
    QVBoxLayout *mainLayout = new QVBoxLayout(mainWidget);

    QHBoxLayout *toolbarLayout = new QHBoxLayout();
    userInfoLabel = new QLabel(QString("欢迎，%1 (%2)").arg(currentUser).arg(currentRole));
    toolbarLayout->addWidget(userInfoLabel);
    toolbarLayout->addStretch();
    logoutButton = new QPushButton("退出登录");
    toolbarLayout->addWidget(logoutButton);
    mainLayout->addLayout(toolbarLayout);

    tabWidget = new QTabWidget();
    mainLayout->addWidget(tabWidget);

    // 图书管理页面
    QWidget *bookPage = new QWidget();
    QVBoxLayout *bookLayout = new QVBoxLayout(bookPage);

    QHBoxLayout *searchLayout = new QHBoxLayout();
    searchFieldCombo = new QComboBox();
    searchFieldCombo->addItems({"书名", "作者", "分类"});
    searchEdit = new QLineEdit();
    searchEdit->setPlaceholderText("输入搜索关键词...");
    searchButton = new QPushButton("搜索");
    searchLayout->addWidget(searchFieldCombo);
    searchLayout->addWidget(searchEdit);
    searchLayout->addWidget(searchButton);
    searchLayout->addStretch();
    bookLayout->addLayout(searchLayout);

    bookTable = new QTableWidget();
    bookTable->setColumnCount(8);
    QStringList bookHeaders = {"ID", "书名", "作者", "ISBN", "分类", "出版社", "可借/总数", "位置"};
    bookTable->setHorizontalHeaderLabels(bookHeaders);
    bookTable->horizontalHeader()->setSectionResizeMode(QHeaderView::Stretch);
    bookLayout->addWidget(bookTable);

    QHBoxLayout *paginationLayout = new QHBoxLayout();
    prevButton = new QPushButton("上一页");
    nextButton = new QPushButton("下一页");
    pageLabel = new QLabel("第1页");
    paginationLayout->addWidget(prevButton);
    paginationLayout->addWidget(pageLabel);
    paginationLayout->addWidget(nextButton);
    paginationLayout->addStretch();
    bookLayout->addLayout(paginationLayout);

    QHBoxLayout *buttonLayout = new QHBoxLayout();
    addBookButton = new QPushButton("添加图书");
    editBookButton = new QPushButton("编辑图书");
    deleteBookButton = new QPushButton("删除图书");
    borrowButton = new QPushButton("借书");
    returnButton = new QPushButton("还书");
    renewButton = new QPushButton("续借");
    refreshButton = new QPushButton("刷新");
    exportBooksButton = new QPushButton("导出Excel");
    buttonLayout->addWidget(addBookButton);
    buttonLayout->addWidget(editBookButton);
    buttonLayout->addWidget(deleteBookButton);
    buttonLayout->addWidget(borrowButton);
    buttonLayout->addWidget(returnButton);
    buttonLayout->addWidget(renewButton);
    buttonLayout->addWidget(refreshButton);
    buttonLayout->addWidget(exportBooksButton);
    buttonLayout->addStretch();
    bookLayout->addLayout(buttonLayout);

    tabWidget->addTab(bookPage, "图书管理");

    // 读者管理页面
    QWidget *readerPage = new QWidget();
    QVBoxLayout *readerLayout = new QVBoxLayout(readerPage);

    QHBoxLayout *readerSearchLayout = new QHBoxLayout();
    readerSearchEdit = new QLineEdit();
    readerSearchEdit->setPlaceholderText("输入姓名或学号搜索...");
    readerSearchButton = new QPushButton("搜索");
    readerSearchLayout->addWidget(readerSearchEdit);
    readerSearchLayout->addWidget(readerSearchButton);
    readerSearchLayout->addStretch();
    readerLayout->addLayout(readerSearchLayout);

    readerTable = new QTableWidget();
    readerTable->setColumnCount(7);
    QStringList readerHeaders = {"ID", "姓名", "学号", "电话", "邮箱", "最大借阅", "当前借阅"};
    readerTable->setHorizontalHeaderLabels(readerHeaders);
    readerTable->horizontalHeader()->setSectionResizeMode(QHeaderView::Stretch);
    readerLayout->addWidget(readerTable);

    QHBoxLayout *readerButtonLayout = new QHBoxLayout();
    addReaderButton = new QPushButton("添加读者");
    editReaderButton = new QPushButton("编辑读者");
    deleteReaderButton = new QPushButton("删除读者");
    readerButtonLayout->addWidget(addReaderButton);
    readerButtonLayout->addWidget(editReaderButton);
    readerButtonLayout->addWidget(deleteReaderButton);
    readerButtonLayout->addStretch();
    readerLayout->addLayout(readerButtonLayout);

    tabWidget->addTab(readerPage, "读者管理");

    // 借阅记录页面
    QWidget *borrowPage = new QWidget();
    QVBoxLayout *borrowLayout = new QVBoxLayout(borrowPage);

    borrowTable = new QTableWidget();
    borrowTable->setColumnCount(6);
    QStringList borrowHeaders = {"记录ID", "书名", "读者", "借书日期", "应还日期", "状态"};
    borrowTable->setHorizontalHeaderLabels(borrowHeaders);
    borrowTable->horizontalHeader()->setSectionResizeMode(QHeaderView::Stretch);
    borrowLayout->addWidget(borrowTable);

    QHBoxLayout *borrowButtonLayout = new QHBoxLayout();
    exportRecordsButton = new QPushButton("导出记录");
    borrowButtonLayout->addWidget(exportRecordsButton);
    borrowButtonLayout->addStretch();
    borrowLayout->addLayout(borrowButtonLayout);

    tabWidget->addTab(borrowPage, "借阅记录");

    // 逾期列表页面
    QWidget *overduePage = new QWidget();
    QVBoxLayout *overdueLayout = new QVBoxLayout(overduePage);

    overdueTable = new QTableWidget();
    overdueTable->setColumnCount(5);
    QStringList overdueHeaders = {"读者", "书名", "应还日期", "逾期天数", "罚款金额"};
    overdueTable->setHorizontalHeaderLabels(overdueHeaders);
    overdueTable->horizontalHeader()->setSectionResizeMode(QHeaderView::Stretch);
    overdueLayout->addWidget(overdueTable);

    QHBoxLayout *overdueButtonLayout = new QHBoxLayout();
    overdueButton = new QPushButton("刷新逾期");
    calculateFineButton = new QPushButton("计算罚款");
    overdueButtonLayout->addWidget(overdueButton);
    overdueButtonLayout->addWidget(calculateFineButton);
    overdueButtonLayout->addStretch();
    overdueLayout->addLayout(overdueButtonLayout);

    tabWidget->addTab(overduePage, "逾期列表");

    // 连接信号槽
    connect(searchButton, &QPushButton::clicked, this, &MainWindow::onSearchClicked);
    connect(addBookButton, &QPushButton::clicked, this, &MainWindow::onAddBookClicked);
    connect(editBookButton, &QPushButton::clicked, this, &MainWindow::onEditBookClicked);
    connect(deleteBookButton, &QPushButton::clicked, this, &MainWindow::onDeleteBookClicked);
    connect(borrowButton, &QPushButton::clicked, this, &MainWindow::onBorrowClicked);
    connect(returnButton, &QPushButton::clicked, this, &MainWindow::onReturnClicked);
    connect(refreshButton, &QPushButton::clicked, this, &MainWindow::onRefreshClicked);
    connect(prevButton, &QPushButton::clicked, this, &MainWindow::onPrevPageClicked);
    connect(nextButton, &QPushButton::clicked, this, &MainWindow::onNextPageClicked);
    connect(exportBooksButton, &QPushButton::clicked, this, &MainWindow::onExportBooksClicked);
    connect(readerSearchButton, &QPushButton::clicked, this, &MainWindow::onReaderSearchClicked);
    connect(addReaderButton, &QPushButton::clicked, this, &MainWindow::onAddReaderClicked);
    connect(editReaderButton, &QPushButton::clicked, this, &MainWindow::onEditReaderClicked);
    connect(deleteReaderButton, &QPushButton::clicked, this, &MainWindow::onDeleteReaderClicked);
    connect(exportRecordsButton, &QPushButton::clicked, this, &MainWindow::onExportRecordsClicked);
    connect(overdueButton, &QPushButton::clicked, this, &MainWindow::onOverdueClicked);
    connect(calculateFineButton, &QPushButton::clicked, this, &MainWindow::onCalculateFineClicked);
    connect(logoutButton, &QPushButton::clicked, this, &MainWindow::onLogoutClicked);

    connect(bookTable, &QTableWidget::cellClicked, [this](int row, int) {
        selectedBookId = bookTable->item(row, 0)->text().toInt();
    });

    connect(readerTable, &QTableWidget::cellClicked, [this](int row, int) {
        selectedReaderId = readerTable->item(row, 0)->text().toInt();
    });

    connect(borrowTable, &QTableWidget::cellClicked, [this](int row, int) {
        selectedRecordId = borrowTable->item(row, 0)->text().toInt();
    });

    stackedWidget->addWidget(mainWidget);

    loadBooks();
    loadReaders();
    loadBorrowRecords();
    loadOverdueList();
}

void MainWindow::onLoginClicked()
{
    QString username = usernameEdit->text();
    QString password = passwordEdit->text();

    QUrl url("http://127.0.0.1:8000/api/login");
    QUrlQuery query;
    query.addQueryItem("username", username);
    query.addQueryItem("password", password);
    url.setQuery(query);

    QNetworkRequest request(url);
    QNetworkReply *reply = networkManager->get(request);
    connect(reply, &QNetworkReply::finished, this, [this, reply]() {
        onLoginReply(reply);
    });
}

void MainWindow::onLoginReply(QNetworkReply *reply)
{
    reply->deleteLater();

    if (reply->error() != QNetworkReply::NoError) {
        loginErrorLabel->setText("网络错误：" + reply->errorString());
        loginErrorLabel->setVisible(true);
        return;
    }

    QByteArray data = reply->readAll();
    QJsonDocument doc = QJsonDocument::fromJson(data);
    QJsonObject obj = doc.object();

    if (obj.value("success").toBool()) {
        isLoggedIn = true;
        currentUser = usernameEdit->text();
        currentRole = obj.value("user").toObject().value("role").toString();

        setupMainUI();
        stackedWidget->setCurrentIndex(1);
    } else {
        loginErrorLabel->setText(obj.value("message").toString());
        loginErrorLabel->setVisible(true);
    }
}

void MainWindow::onLogoutClicked()
{
    isLoggedIn = false;
    stackedWidget->setCurrentIndex(0);
    usernameEdit->clear();
    passwordEdit->clear();
    loginErrorLabel->setVisible(false);
}

void MainWindow::loadBooks(const QString& keyword, int page)
{
    currentKeyword = keyword;
    currentPage = page;

    QUrl url("http://127.0.0.1:8000/api/books");
    QUrlQuery query;
    if (!keyword.isEmpty()) {
        query.addQueryItem("keyword", keyword);
    }
    query.addQueryItem("page", QString::number(page));
    query.addQueryItem("page_size", QString::number(pageSize));
    url.setQuery(query);

    QNetworkRequest request(url);
    QNetworkReply *reply = networkManager->get(request);
    connect(reply, &QNetworkReply::finished, [this, reply]() {
        onBooksReply(reply);
    });
}

void MainWindow::onBooksReply(QNetworkReply *reply)
{
    reply->deleteLater();

    if (reply->error() != QNetworkReply::NoError) {
        QMessageBox::warning(this, "错误", "获取图书数据失败：" + reply->errorString());
        return;
    }

    QByteArray data = reply->readAll();
    QJsonDocument doc = QJsonDocument::fromJson(data);
    QJsonObject obj = doc.object();
    QJsonArray books = obj.value("data").toArray();
    int total = obj.value("total").toInt();

    totalPages = (total + pageSize - 1) / pageSize;
    if (totalPages == 0) totalPages = 1;

    bookTable->setRowCount(0);
    for (int i = 0; i < books.size(); ++i) {
        QJsonObject book = books[i].toObject();
        int row = bookTable->rowCount();
        bookTable->insertRow(row);
        bookTable->setItem(row, 0, new QTableWidgetItem(QString::number(book.value("book_id").toInt())));
        bookTable->setItem(row, 1, new QTableWidgetItem(book.value("title").toString()));
        bookTable->setItem(row, 2, new QTableWidgetItem(book.value("author").toString()));
        bookTable->setItem(row, 3, new QTableWidgetItem(book.value("isbn").toString()));
        bookTable->setItem(row, 4, new QTableWidgetItem(book.value("category").toString()));
        bookTable->setItem(row, 5, new QTableWidgetItem(book.value("publisher").toString()));

        QString copies = QString("%1 / %2").arg(book.value("available_copies").toInt())
                                           .arg(book.value("total_copies").toInt());
        bookTable->setItem(row, 6, new QTableWidgetItem(copies));
        bookTable->setItem(row, 7, new QTableWidgetItem(book.value("location").toString()));
    }

    updatePagination();
}

void MainWindow::loadReaders(const QString& keyword)
{
    QUrl url("http://127.0.0.1:8000/api/readers");
    if (!keyword.isEmpty()) {
        QUrlQuery query;
        query.addQueryItem("keyword", keyword);
        url.setQuery(query);
    }

    QNetworkRequest request(url);
    QNetworkReply *reply = networkManager->get(request);
    connect(reply, &QNetworkReply::finished, [this, reply]() {
        onReadersReply(reply);
    });
}

void MainWindow::onReadersReply(QNetworkReply *reply)
{
    reply->deleteLater();

    if (reply->error() != QNetworkReply::NoError) {
        QMessageBox::warning(this, "错误", "获取读者数据失败：" + reply->errorString());
        return;
    }

    QByteArray data = reply->readAll();
    QJsonDocument doc = QJsonDocument::fromJson(data);
    QJsonObject obj = doc.object();
    QJsonArray readers = obj.value("data").toArray();

    readerTable->setRowCount(0);
    for (int i = 0; i < readers.size(); ++i) {
        QJsonObject reader = readers[i].toObject();
        int row = readerTable->rowCount();
        readerTable->insertRow(row);
        readerTable->setItem(row, 0, new QTableWidgetItem(QString::number(reader.value("reader_id").toInt())));
        readerTable->setItem(row, 1, new QTableWidgetItem(reader.value("name").toString()));
        readerTable->setItem(row, 2, new QTableWidgetItem(reader.value("student_id").toString()));
        readerTable->setItem(row, 3, new QTableWidgetItem(reader.value("phone").toString()));
        readerTable->setItem(row, 4, new QTableWidgetItem(reader.value("email").toString()));
        readerTable->setItem(row, 5, new QTableWidgetItem(QString::number(reader.value("max_borrow").toInt())));
        readerTable->setItem(row, 6, new QTableWidgetItem(QString::number(reader.value("borrowed_count").toInt())));
    }
}

void MainWindow::loadBorrowRecords()
{
    QUrl url("http://127.0.0.1:8000/api/borrow_records");
    QNetworkRequest request(url);
    QNetworkReply *reply = networkManager->get(request);
    connect(reply, &QNetworkReply::finished, [this, reply]() {
        onBorrowRecordsReply(reply);
    });
}

void MainWindow::onBorrowRecordsReply(QNetworkReply *reply)
{
    reply->deleteLater();

    if (reply->error() != QNetworkReply::NoError) {
        return;
    }

    QByteArray data = reply->readAll();
    QJsonDocument doc = QJsonDocument::fromJson(data);
    QJsonObject obj = doc.object();
    QJsonArray records = obj.value("data").toArray();

    borrowTable->setRowCount(0);
    for (int i = 0; i < records.size(); ++i) {
        QJsonObject record = records[i].toObject();
        int row = borrowTable->rowCount();
        borrowTable->insertRow(row);
        borrowTable->setItem(row, 0, new QTableWidgetItem(QString::number(record.value("record_id").toInt())));
        borrowTable->setItem(row, 1, new QTableWidgetItem(record.value("title").toString()));
        borrowTable->setItem(row, 2, new QTableWidgetItem(record.value("name").toString()));
        borrowTable->setItem(row, 3, new QTableWidgetItem(record.value("borrow_date").toString()));
        borrowTable->setItem(row, 4, new QTableWidgetItem(record.value("due_date").toString()));

        QString status = record.value("status").toString();
        if (status == "borrowed") status = "借阅中";
        else if (status == "returned") status = "已归还";
        borrowTable->setItem(row, 5, new QTableWidgetItem(status));
    }
}

void MainWindow::loadOverdueList()
{
    QUrl url("http://127.0.0.1:8000/api/overdue");
    QNetworkRequest request(url);
    QNetworkReply *reply = networkManager->get(request);
    connect(reply, &QNetworkReply::finished, [this, reply]() {
        onOverdueReply(reply);
    });
}

void MainWindow::onOverdueReply(QNetworkReply *reply)
{
    reply->deleteLater();

    if (reply->error() != QNetworkReply::NoError) {
        return;
    }

    QByteArray data = reply->readAll();
    QJsonDocument doc = QJsonDocument::fromJson(data);
    QJsonObject obj = doc.object();
    QJsonArray overdue = obj.value("data").toArray();

    overdueTable->setRowCount(0);
    for (int i = 0; i < overdue.size(); ++i) {
        QJsonObject item = overdue[i].toObject();
        int row = overdueTable->rowCount();
        overdueTable->insertRow(row);
        overdueTable->setItem(row, 0, new QTableWidgetItem(item.value("name").toString()));
        overdueTable->setItem(row, 1, new QTableWidgetItem(item.value("title").toString()));
        overdueTable->setItem(row, 2, new QTableWidgetItem(item.value("due_date").toString()));
        overdueTable->setItem(row, 3, new QTableWidgetItem(QString::number(item.value("overdue_days").toInt()) + "天"));
        double fine = item.value("overdue_days").toInt() * 1.0;
        overdueTable->setItem(row, 4, new QTableWidgetItem("¥" + QString::number(fine)));
    }
}

void MainWindow::updatePagination()
{
    pageLabel->setText(QString("第%1页 / 共%2页").arg(currentPage).arg(totalPages));
    prevButton->setEnabled(currentPage > 1);
    nextButton->setEnabled(currentPage < totalPages);
}

void MainWindow::onSearchClicked()
{
    loadBooks(searchEdit->text(), 1);
}

void MainWindow::onPrevPageClicked()
{
    if (currentPage > 1) {
        loadBooks(currentKeyword, currentPage - 1);
    }
}

void MainWindow::onNextPageClicked()
{
    if (currentPage < totalPages) {
        loadBooks(currentKeyword, currentPage + 1);
    }
}

void MainWindow::onAddBookClicked()
{
    if (currentRole != "admin") {
        QMessageBox::warning(this, "权限不足", "只有管理员可以添加图书！");
        return;
    }

    QDialog dialog(this);
    dialog.setWindowTitle("添加图书");
    dialog.setMinimumWidth(400);

    QFormLayout *form = new QFormLayout(&dialog);

    QLineEdit *titleEdit = new QLineEdit();
    QLineEdit *authorEdit = new QLineEdit();
    QLineEdit *isbnEdit = new QLineEdit();
    QComboBox *categoryCombo = new QComboBox();
    categoryCombo->addItems({"编程", "数据库", "设计模式", "算法", "网络", "操作系统"});
    QLineEdit *publisherEdit = new QLineEdit();
    QSpinBox *yearSpin = new QSpinBox();
    yearSpin->setRange(1900, 2025);
    yearSpin->setValue(2023);
    QSpinBox *totalSpin = new QSpinBox();
    totalSpin->setRange(1, 100);
    totalSpin->setValue(1);
    QLineEdit *locationEdit = new QLineEdit();

    form->addRow("书名:", titleEdit);
    form->addRow("作者:", authorEdit);
    form->addRow("ISBN:", isbnEdit);
    form->addRow("分类:", categoryCombo);
    form->addRow("出版社:", publisherEdit);
    form->addRow("出版年份:", yearSpin);
    form->addRow("总数量:", totalSpin);
    form->addRow("书架位置:", locationEdit);

    QDialogButtonBox *buttons = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel);
    form->addRow(buttons);

    connect(buttons, &QDialogButtonBox::accepted, &dialog, &QDialog::accept);
    connect(buttons, &QDialogButtonBox::rejected, &dialog, &QDialog::reject);

    if (dialog.exec() == QDialog::Accepted) {
        QJsonObject book;
        book["title"] = titleEdit->text();
        book["author"] = authorEdit->text();
        book["isbn"] = isbnEdit->text();
        book["category"] = categoryCombo->currentText();
        book["publisher"] = publisherEdit->text();
        book["publish_year"] = yearSpin->value();
        book["total_copies"] = totalSpin->value();
        book["location"] = locationEdit->text();

        QUrl url("http://127.0.0.1:8000/api/books");
        QNetworkRequest request(url);
        request.setHeader(QNetworkRequest::ContentTypeHeader, "application/json");

        QNetworkReply *reply = networkManager->post(request, QJsonDocument(book).toJson());
        connect(reply, &QNetworkReply::finished, [this, reply]() {
            onAddBookReply(reply);
        });
    }
}

void MainWindow::onAddBookReply(QNetworkReply *reply)
{
    reply->deleteLater();
    if (reply->error() == QNetworkReply::NoError) {
        QMessageBox::information(this, "成功", "图书添加成功！");
        loadBooks(currentKeyword, currentPage);
    } else {
        QMessageBox::warning(this, "失败", "添加失败：" + reply->errorString());
    }
}

void MainWindow::onDeleteBookClicked()
{
    if (currentRole != "admin") {
        QMessageBox::warning(this, "权限不足", "只有管理员可以删除图书！");
        return;
    }

    if (selectedBookId == -1) {
        QMessageBox::warning(this, "提示", "请先选择要删除的图书！");
        return;
    }

    int ret = QMessageBox::question(this, "确认删除", "确定要删除这本图书吗？");
    if (ret == QMessageBox::Yes) {
        QUrl url("http://127.0.0.1:8000/api/books/" + QString::number(selectedBookId));
        QNetworkRequest request(url);
        QNetworkReply *reply = networkManager->deleteResource(request);
        connect(reply, &QNetworkReply::finished, [this, reply]() {
            onDeleteBookReply(reply);
        });
    }
}

void MainWindow::onDeleteBookReply(QNetworkReply *reply)
{
    reply->deleteLater();
    if (reply->error() == QNetworkReply::NoError) {
        QMessageBox::information(this, "成功", "图书删除成功！");
        loadBooks(currentKeyword, currentPage);
        selectedBookId = -1;
    } else {
        QMessageBox::warning(this, "失败", "删除失败：" + reply->errorString());
    }
}

void MainWindow::onEditBookClicked()
{
    QMessageBox::information(this, "提示", "编辑功能开发中");
}

void MainWindow::onBorrowClicked()
{
    if (selectedBookId == -1) {
        QMessageBox::warning(this, "提示", "请先在图书列表中选择一本书！");
        return;
    }

    if (selectedReaderId == -1) {
        QMessageBox::warning(this, "提示", "请切换到「读者管理」页面选择一个读者！");
        return;
    }

    QJsonObject borrowData;
    borrowData["book_id"] = selectedBookId;
    borrowData["reader_id"] = selectedReaderId;

    QUrl url("http://127.0.0.1:8000/api/borrow");
    QNetworkRequest request(url);
    request.setHeader(QNetworkRequest::ContentTypeHeader, "application/json");

    QNetworkReply *reply = networkManager->post(request, QJsonDocument(borrowData).toJson());
    connect(reply, &QNetworkReply::finished, [this, reply]() {
        onBorrowReply(reply);
    });
}

void MainWindow::onBorrowReply(QNetworkReply *reply)
{
    reply->deleteLater();

    if (reply->error() != QNetworkReply::NoError) {
        QMessageBox::warning(this, "失败", "借书失败：" + reply->errorString());
        return;
    }

    QByteArray data = reply->readAll();
    QJsonDocument doc = QJsonDocument::fromJson(data);
    QJsonObject obj = doc.object();

    if (obj.value("success").toBool()) {
        QMessageBox::information(this, "成功", obj.value("message").toString());
        loadBooks(currentKeyword, currentPage);
        loadReaders();
        loadBorrowRecords();
        loadOverdueList();
    } else {
        QMessageBox::warning(this, "失败", obj.value("message").toString());
    }
}

void MainWindow::onReturnClicked()
{
    if (selectedRecordId == -1) {
        QMessageBox::warning(this, "提示", "请先在「借阅记录」页面选择要归还的图书！");
        tabWidget->setCurrentIndex(2);
        return;
    }

    QUrl url("http://127.0.0.1:8000/api/return/" + QString::number(selectedRecordId));
    QNetworkRequest request(url);
    QNetworkReply *reply = networkManager->put(request, QByteArray());
    connect(reply, &QNetworkReply::finished, [this, reply]() {
        onReturnReply(reply);
    });
}

void MainWindow::onReturnReply(QNetworkReply *reply)
{
    reply->deleteLater();

    if (reply->error() != QNetworkReply::NoError) {
        QMessageBox::warning(this, "失败", "还书失败：" + reply->errorString());
        return;
    }

    QMessageBox::information(this, "成功", "还书成功！");
    loadBooks(currentKeyword, currentPage);
    loadReaders();
    loadBorrowRecords();
    loadOverdueList();
    selectedRecordId = -1;
}

void MainWindow::onRenewClicked()
{
    QMessageBox::information(this, "提示", "续借功能开发中");
}

void MainWindow::onRefreshClicked()
{
    loadBooks(currentKeyword, currentPage);
    loadReaders();
    loadBorrowRecords();
    loadOverdueList();
    QMessageBox::information(this, "提示", "数据已刷新");
}

void MainWindow::onReaderSearchClicked()
{
    loadReaders(readerSearchEdit->text());
}

void MainWindow::onAddReaderClicked()
{
    if (currentRole != "admin") {
        QMessageBox::warning(this, "权限不足", "只有管理员可以添加读者！");
        return;
    }

    QDialog dialog(this);
    dialog.setWindowTitle("添加读者");
    dialog.setMinimumWidth(400);

    QFormLayout *form = new QFormLayout(&dialog);

    QLineEdit *nameEdit = new QLineEdit();
    QLineEdit *studentIdEdit = new QLineEdit();
    QLineEdit *phoneEdit = new QLineEdit();
    QLineEdit *emailEdit = new QLineEdit();
    QSpinBox *maxSpin = new QSpinBox();
    maxSpin->setRange(1, 10);
    maxSpin->setValue(5);

    form->addRow("姓名:", nameEdit);
    form->addRow("学号:", studentIdEdit);
    form->addRow("电话:", phoneEdit);
    form->addRow("邮箱:", emailEdit);
    form->addRow("最大借阅数:", maxSpin);

    QDialogButtonBox *buttons = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel);
    form->addRow(buttons);

    connect(buttons, &QDialogButtonBox::accepted, &dialog, &QDialog::accept);
    connect(buttons, &QDialogButtonBox::rejected, &dialog, &QDialog::reject);

    if (dialog.exec() == QDialog::Accepted) {
        QJsonObject reader;
        reader["name"] = nameEdit->text();
        reader["student_id"] = studentIdEdit->text();
        reader["phone"] = phoneEdit->text();
        reader["email"] = emailEdit->text();
        reader["max_borrow"] = maxSpin->value();

        QUrl url("http://127.0.0.1:8000/api/readers");
        QNetworkRequest request(url);
        request.setHeader(QNetworkRequest::ContentTypeHeader, "application/json");

        QNetworkReply *reply = networkManager->post(request, QJsonDocument(reader).toJson());
        connect(reply, &QNetworkReply::finished, [this, reply]() {
            reply->deleteLater();
            if (reply->error() == QNetworkReply::NoError) {
                QMessageBox::information(this, "成功", "读者添加成功！");
                loadReaders();
            }
        });
    }
}

void MainWindow::onEditReaderClicked()
{
    QMessageBox::information(this, "提示", "编辑功能开发中");
}

void MainWindow::onDeleteReaderClicked()
{
    if (currentRole != "admin") {
        QMessageBox::warning(this, "权限不足", "只有管理员可以删除读者！");
        return;
    }

    int row = readerTable->currentRow();
    if (row < 0) {
        QMessageBox::warning(this, "提示", "请先选择要删除的读者！");
        return;
    }

    int readerId = readerTable->item(row, 0)->text().toInt();

    int ret = QMessageBox::question(this, "确认删除", "确定要删除这位读者吗？");
    if (ret == QMessageBox::Yes) {
        QUrl url("http://127.0.0.1:8000/api/readers/" + QString::number(readerId));
        QNetworkRequest request(url);
        QNetworkReply *reply = networkManager->deleteResource(request);
        connect(reply, &QNetworkReply::finished, [this, reply]() {
            reply->deleteLater();
            if (reply->error() == QNetworkReply::NoError) {
                QMessageBox::information(this, "成功", "读者删除成功！");
                loadReaders();
            }
        });
    }
}

void MainWindow::onExportBooksClicked()
{
    QMessageBox::information(this, "导出", "图书列表导出功能");
}

void MainWindow::onExportRecordsClicked()
{
    QMessageBox::information(this, "导出", "借阅记录导出功能");
}

void MainWindow::onOverdueClicked()
{
    loadOverdueList();
    QMessageBox::information(this, "逾期提醒", "已刷新逾期列表");
}

void MainWindow::onCalculateFineClicked()
{
    QMessageBox::information(this, "提示", "罚款计算功能开发中");
}
