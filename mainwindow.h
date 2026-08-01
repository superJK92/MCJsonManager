#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QMainWindow>
#include <QTableWidget>
#include <QLineEdit>
#include <QComboBox>
#include <QSpinBox>
#include <QCheckBox>
#include <QNetworkAccessManager>
#include <QNetworkReply>

class MainWindow : public QMainWindow {
    Q_OBJECT

public:
    MainWindow(QWidget *parent = nullptr);
    ~MainWindow();

private slots:
    void onFetchWl();
    void onFetchBan();
    void onFetchOp();
    
    void onOpenJson();
    void onSaveJson();
    void onRemoveSelected();
    void onClearTable();
    void onAboutQt(); // <--- New slot for About Qt button

private:
    void setupUi();
    void fetchMojangUuid(const QString &username, std::function<void(QString name, QString uuid)> callback);

    QTabWidget *tabWidget;

    // Whitelist Tab
    QTableWidget *wlTable;
    QLineEdit *wlInput;

    // Banned Tab
    QTableWidget *banTable;
    QLineEdit *banInput;
    QLineEdit *banReasonInput;
    QSpinBox *banDurationVal;
    QComboBox *banDurationUnit;

    // Ops Tab
    QTableWidget *opTable;
    QLineEdit *opInput;
    QSpinBox *opLevelInput;
    QCheckBox *opBypassesCheck;

    QNetworkAccessManager *networkManager;
};

#endif // MAINWINDOW_H