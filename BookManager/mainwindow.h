#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QMainWindow>
#include <QTableWidget>
#include <QLineEdit>
#include <QPushButton>
#include <QTabWidget>
#include <QComboBox>
#include <QLabel>
#include <QStackedWidget>
#include <QDialog>
#include <QFormLayout>
#include <QSpinBox>
#include <QNetworkAccessManager>
#include <QNetworkReply>
#include <QJsonDocument>
#include <QJsonObject>
#include <QJsonArray>

class MainWindow : public QMainWindow
{
    Q_OBJECT

public:
    MainWindow(QWidget *parent = nullptr);
    ~MainWindow();

private slots:
    void onLoginClicked();
    void onLogoutClicked();
    void onSearchClicked();
    void onAddBookClicked();
    void onEditBookClicked();
    void onDeleteBookClicked();
    void onBorrowClicked();
    void onReturnClicked();
    void onRenewClicked();
    void onRefreshClicked();
    void onPrevPageClicked();
    void onNextPageClicked();
    void onAddReaderClicked();
    void onEditReaderClicked();
    void onDeleteReaderClicked();
    void onReaderSearchClicked();
    void onExportRecordsClicked();
    void onExportBooksClicked();
    void onOverdueClicked();
    void onCalculateFineClicked();

    // 网络请求回调
    void onBooksReply(QNetworkReply *reply);
    void onReadersReply(QNetworkReply *reply);
    void onBorrowRecordsReply(QNetworkReply *reply);
    void onOverdueReply(QNetworkReply *reply);
    void onLoginReply(QNetworkReply *reply);
    void onBorrowReply(QNetworkReply *reply);
    void onReturnReply(QNetworkReply *reply);
    void onAddBookReply(QNetworkReply *reply);
    void onDeleteBookReply(QNetworkReply *reply);

private:
    void setupUI();
    void setupLoginUI();
    void setupMainUI();
    void loadBooks(const QString& keyword = "", int page = 1);
    void loadReaders(const QString& keyword = "");
    void loadBorrowRecords();
    void loadOverdueList();
    void updatePagination();

    // 网络请求
    void sendGetRequest(const QString& url, std::function<void(QNetworkReply*)> callback);
    void sendPostRequest(const QString& url, const QJsonObject& data, std::function<void(QNetworkReply*)> callback);
    void sendDeleteRequest(const QString& url, std::function<void(QNetworkReply*)> callback);

    QNetworkAccessManager *networkManager;

    // UI控件
    QStackedWidget *stackedWidget;
    QLineEdit *usernameEdit;
    QLineEdit *passwordEdit;
    QPushButton *loginButton;
    QLabel *loginErrorLabel;

    QTabWidget *tabWidget;
    QPushButton *logoutButton;
    QLabel *userInfoLabel;

    QComboBox *searchFieldCombo;
    QLineEdit *searchEdit;
    QPushButton *searchButton;
    QTableWidget *bookTable;
    QPushButton *prevButton;
    QPushButton *nextButton;
    QLabel *pageLabel;
    QPushButton *addBookButton;
    QPushButton *editBookButton;
    QPushButton *deleteBookButton;
    QPushButton *borrowButton;
    QPushButton *returnButton;
    QPushButton *renewButton;
    QPushButton *refreshButton;
    QPushButton *exportBooksButton;

    QLineEdit *readerSearchEdit;
    QPushButton *readerSearchButton;
    QTableWidget *readerTable;
    QPushButton *addReaderButton;
    QPushButton *editReaderButton;
    QPushButton *deleteReaderButton;

    QTableWidget *borrowTable;
    QPushButton *exportRecordsButton;

    QTableWidget *overdueTable;
    QPushButton *overdueButton;
    QPushButton *calculateFineButton;

    int currentPage;
    int totalPages;
    int pageSize;
    QString currentKeyword;

    bool isLoggedIn;
    QString currentUser;
    QString currentRole;

    int selectedBookId;
    int selectedReaderId;
    int selectedRecordId;
};

#endif // MAINWINDOW_H
