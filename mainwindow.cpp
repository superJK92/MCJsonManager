#include "mainwindow.h"
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QPushButton>
#include <QFileDialog>
#include <QJsonDocument>
#include <QJsonArray>
#include <QJsonObject>
#include <QFile>
#include <QMessageBox>
#include <QDateTime>
#include <QHeaderView>
#include <QLabel>

MainWindow::MainWindow(QWidget *parent) : QMainWindow(parent) {
    networkManager = new QNetworkAccessManager(this);
    setupUi();
    resize(850, 600);
    setWindowTitle("Minecraft JSON Manager");
}

MainWindow::~MainWindow() {}

void MainWindow::setupUi() {
    QWidget *centralWidget = new QWidget(this);
    QVBoxLayout *mainLayout = new QVBoxLayout(centralWidget);

    tabWidget = new QTabWidget(this);

    // --- TAB 1: Whitelist ---
    QWidget *wlPage = new QWidget();
    QVBoxLayout *wlLayout = new QVBoxLayout(wlPage);

    QHBoxLayout *wlTopBar = new QHBoxLayout();
    wlInput = new QLineEdit();
    wlInput->setPlaceholderText("Enter usernames (comma or newline separated)");
    QPushButton *btnFetchWl = new QPushButton("Fetch & Add");
    wlTopBar->addWidget(wlInput);
    wlTopBar->addWidget(btnFetchWl);

    wlTable = new QTableWidget(0, 2);
    wlTable->setHorizontalHeaderLabels({"Name", "UUID"});
    wlTable->horizontalHeader()->setSectionResizeMode(QHeaderView::Stretch);

    wlLayout->addLayout(wlTopBar);
    wlLayout->addWidget(wlTable);
    tabWidget->addTab(wlPage, "Whitelist");

    // --- TAB 2: Banned Players ---
    QWidget *banPage = new QWidget();
    QVBoxLayout *banLayout = new QVBoxLayout(banPage);

    QHBoxLayout *banTopBar = new QHBoxLayout();
    banInput = new QLineEdit();
    banInput->setPlaceholderText("Usernames");
    banReasonInput = new QLineEdit("Banned by an operator.");

    banDurationVal = new QSpinBox();
    banDurationVal->setRange(1, 999);
    banDurationUnit = new QComboBox();
    banDurationUnit->addItems({"forever", "minutes", "hours", "days", "weeks"});

    QPushButton *btnFetchBan = new QPushButton("Ban Player");

    banTopBar->addWidget(banInput);
    banTopBar->addWidget(banReasonInput);
    banTopBar->addWidget(banDurationVal);
    banTopBar->addWidget(banDurationUnit);
    banTopBar->addWidget(btnFetchBan);

    banTable = new QTableWidget(0, 5);
    banTable->setHorizontalHeaderLabels({"Name", "UUID", "Created", "Expires", "Reason"});
    banTable->horizontalHeader()->setSectionResizeMode(QHeaderView::Stretch);

    banLayout->addLayout(banTopBar);
    banLayout->addWidget(banTable);
    tabWidget->addTab(banPage, "Banned Players");

    // --- TAB 3: Ops ---
    QWidget *opPage = new QWidget();
    QVBoxLayout *opLayout = new QVBoxLayout(opPage);

    QHBoxLayout *opTopBar = new QHBoxLayout();
    opInput = new QLineEdit();
    opInput->setPlaceholderText("Usernames");
    opLevelInput = new QSpinBox();
    opLevelInput->setRange(1, 4);
    opLevelInput->setValue(4);
    opBypassesCheck = new QCheckBox("Bypass Player Limit");

    QPushButton *btnFetchOp = new QPushButton("Add Op");

    opTopBar->addWidget(opInput);
    opTopBar->addWidget(opLevelInput);
    opTopBar->addWidget(opBypassesCheck);
    opTopBar->addWidget(btnFetchOp);

    opTable = new QTableWidget(0, 4);
    opTable->setHorizontalHeaderLabels({"Name", "UUID", "Level", "Bypass Limit"});
    opTable->horizontalHeader()->setSectionResizeMode(QHeaderView::Stretch);

    opLayout->addLayout(opTopBar);
    opLayout->addWidget(opTable);
    tabWidget->addTab(opPage, "Ops");

    // --- TAB 4: About ---
    QWidget *aboutPage = new QWidget();
    QVBoxLayout *aboutLayout = new QVBoxLayout(aboutPage);
    aboutLayout->setAlignment(Qt::AlignTop);

    QLabel *titleLabel = new QLabel("<h2>Minecraft JSON Manager</h2>");
    QLabel *versionLabel = new QLabel("<b>Version:</b> 1.0.0");
    QLabel *descLabel = new QLabel("A lightweight utility for managing Minecraft server whitelist, banned-players, and ops JSON files.");

    QPushButton *btnAboutQt = new QPushButton("About Qt");
    btnAboutQt->setFixedWidth(120);

    aboutLayout->addWidget(titleLabel);
    aboutLayout->addWidget(versionLabel);
    aboutLayout->addWidget(descLabel);
    aboutLayout->addSpacing(15);
    aboutLayout->addWidget(btnAboutQt);

    tabWidget->addTab(aboutPage, "About");

    // --- BOTTOM GLOBAL CONTROLS ---
    QHBoxLayout *bottomBar = new QHBoxLayout();
    QPushButton *btnOpen = new QPushButton("Open JSON...");
    QPushButton *btnSave = new QPushButton("Save JSON...");
    QPushButton *btnRemove = new QPushButton("Remove Selected");
    QPushButton *btnClear = new QPushButton("Clear Table");

    bottomBar->addWidget(btnOpen);
    bottomBar->addWidget(btnSave);
    bottomBar->addStretch();
    bottomBar->addWidget(btnRemove);
    bottomBar->addWidget(btnClear);

    mainLayout->addWidget(tabWidget);
    mainLayout->addLayout(bottomBar);
    setCentralWidget(centralWidget);

    // Disable global table controls when "About" tab is selected
    connect(tabWidget, &QTabWidget::currentChanged, this, [=](int index) {
        bool isTableTab = (index != 3);
        btnOpen->setEnabled(isTableTab);
        btnSave->setEnabled(isTableTab);
        btnRemove->setEnabled(isTableTab);
        btnClear->setEnabled(isTableTab);
    });

    // Signals & Slots
    connect(btnFetchWl, &QPushButton::clicked, this, &MainWindow::onFetchWl);
    connect(btnFetchBan, &QPushButton::clicked, this, &MainWindow::onFetchBan);
    connect(btnFetchOp, &QPushButton::clicked, this, &MainWindow::onFetchOp);
    connect(btnOpen, &QPushButton::clicked, this, &MainWindow::onOpenJson);
    connect(btnSave, &QPushButton::clicked, this, &MainWindow::onSaveJson);
    connect(btnRemove, &QPushButton::clicked, this, &MainWindow::onRemoveSelected);
    connect(btnClear, &QPushButton::clicked, this, &MainWindow::onClearTable);
    connect(btnAboutQt, &QPushButton::clicked, this, &MainWindow::onAboutQt);
}

// --- SHOW ABOUT QT DIALOG ---
void MainWindow::onAboutQt() {
    QMessageBox::aboutQt(this, "About Qt");
}

// --- MOJANG API FETCH ---
void MainWindow::fetchMojangUuid(const QString &username, std::function<void(QString, QString)> callback) {
    QUrl url("https://api.mojang.com/users/profiles/minecraft/" + username.trimmed());
    QNetworkRequest request(url);

    QNetworkReply *reply = networkManager->get(request);
    connect(reply, &QNetworkReply::finished, this, [reply, callback, username]() {
        if (reply->error() == QNetworkReply::NoError) {
            QJsonDocument doc = QJsonDocument::fromJson(reply->readAll());
            QJsonObject obj = doc.object();
            QString name = obj["name"].toString();
            QString uuid = obj["id"].toString();
            callback(name, uuid);
        } else {
            QMessageBox::warning(nullptr, "Error", "Could not fetch UUID for username: " + username);
        }
        reply->deleteLater();
    });
}

void MainWindow::onFetchWl() {
    QStringList names = wlInput->text().split(QRegularExpression("[\n,]+"), Qt::SkipEmptyParts);
    for (const QString &name : names) {
        fetchMojangUuid(name, [this](QString name, QString uuid) {
            int row = wlTable->rowCount();
            wlTable->insertRow(row);
            wlTable->setItem(row, 0, new QTableWidgetItem(name));
            wlTable->setItem(row, 1, new QTableWidgetItem(uuid));
        });
    }
}

void MainWindow::onFetchBan() {
    QStringList names = banInput->text().split(QRegularExpression("[\n,]+"), Qt::SkipEmptyParts);
    QString reason = banReasonInput->text();
    QString created = QDateTime::currentDateTime().toString("yyyy-MM-dd hh:mm:ss t");

    QString expires = "forever";
    if (banDurationUnit->currentText() != "forever") {
        int val = banDurationVal->value();
        QDateTime expDate = QDateTime::currentDateTime();
        QString unit = banDurationUnit->currentText();
        if (unit == "minutes") expDate = expDate.addSecs(val * 60);
        else if (unit == "hours") expDate = expDate.addSecs(val * 3600);
        else if (unit == "days") expDate = expDate.addDays(val);
        else if (unit == "weeks") expDate = expDate.addDays(val * 7);
        expires = expDate.toString("yyyy-MM-dd hh:mm:ss t");
    }

    for (const QString &name : names) {
        fetchMojangUuid(name, [this, created, expires, reason](QString name, QString uuid) {
            int row = banTable->rowCount();
            banTable->insertRow(row);
            banTable->setItem(row, 0, new QTableWidgetItem(name));
            banTable->setItem(row, 1, new QTableWidgetItem(uuid));
            banTable->setItem(row, 2, new QTableWidgetItem(created));
            banTable->setItem(row, 3, new QTableWidgetItem(expires));
            banTable->setItem(row, 4, new QTableWidgetItem(reason));
        });
    }
}

void MainWindow::onFetchOp() {
    QStringList names = opInput->text().split(QRegularExpression("[\n,]+"), Qt::SkipEmptyParts);
    int level = opLevelInput->value();
    bool bypasses = opBypassesCheck->isChecked();

    for (const QString &name : names) {
        fetchMojangUuid(name, [this, level, bypasses](QString name, QString uuid) {
            int row = opTable->rowCount();
            opTable->insertRow(row);
            opTable->setItem(row, 0, new QTableWidgetItem(name));
            opTable->setItem(row, 1, new QTableWidgetItem(uuid));
            opTable->setItem(row, 2, new QTableWidgetItem(QString::number(level)));
            opTable->setItem(row, 3, new QTableWidgetItem(bypasses ? "true" : "false"));
        });
    }
}

// --- FILE OPEN & SAVE ---
void MainWindow::onOpenJson() {
    QString fileName = QFileDialog::getOpenFileName(this, "Open JSON File", "", "JSON Files (*.json)");
    if (fileName.isEmpty()) return;

    QFile file(fileName);
    if (!file.open(QIODevice::ReadOnly)) return;

    QJsonDocument doc = QJsonDocument::fromJson(file.readAll());
    file.close();

    if (!doc.isArray()) {
        QMessageBox::warning(this, "Error", "Invalid JSON format: Expected a JSON array.");
        return;
    }

    QJsonArray array = doc.array();
    int currentTab = tabWidget->currentIndex();

    if (currentTab == 0) { // Whitelist
        wlTable->setRowCount(0);
        for (const QJsonValue &val : array) {
            QJsonObject obj = val.toObject();
            int r = wlTable->rowCount();
            wlTable->insertRow(r);
            wlTable->setItem(r, 0, new QTableWidgetItem(obj["name"].toString()));
            wlTable->setItem(r, 1, new QTableWidgetItem(obj["uuid"].toString()));
        }
    } else if (currentTab == 1) { // Banned
        banTable->setRowCount(0);
        for (const QJsonValue &val : array) {
            QJsonObject obj = val.toObject();
            int r = banTable->rowCount();
            banTable->insertRow(r);
            banTable->setItem(r, 0, new QTableWidgetItem(obj["name"].toString()));
            banTable->setItem(r, 1, new QTableWidgetItem(obj["uuid"].toString()));
            banTable->setItem(r, 2, new QTableWidgetItem(obj["created"].toString()));
            banTable->setItem(r, 3, new QTableWidgetItem(obj["expires"].toString()));
            banTable->setItem(r, 4, new QTableWidgetItem(obj["reason"].toString()));
        }
    } else if (currentTab == 2) { // Ops
        opTable->setRowCount(0);
        for (const QJsonValue &val : array) {
            QJsonObject obj = val.toObject();
            int r = opTable->rowCount();
            opTable->insertRow(r);
            opTable->setItem(r, 0, new QTableWidgetItem(obj["name"].toString()));
            opTable->setItem(r, 1, new QTableWidgetItem(obj["uuid"].toString()));
            opTable->setItem(r, 2, new QTableWidgetItem(QString::number(obj["level"].toInt(4))));
            opTable->setItem(r, 3, new QTableWidgetItem(obj["bypassesPlayerLimit"].toBool() ? "true" : "false"));
        }
    }
}

void MainWindow::onSaveJson() {
    int currentTab = tabWidget->currentIndex();
    QString defaultName = (currentTab == 0) ? "whitelist.json" : (currentTab == 1) ? "banned-players.json" : "ops.json";

    QString fileName = QFileDialog::getSaveFileName(this, "Save JSON File", defaultName, "JSON Files (*.json)");
    if (fileName.isEmpty()) return;

    QJsonArray array;

    if (currentTab == 0) {
        for (int i = 0; i < wlTable->rowCount(); ++i) {
            QJsonObject obj;
            obj["name"] = wlTable->item(i, 0)->text();
            obj["uuid"] = wlTable->item(i, 1)->text();
            array.append(obj);
        }
    } else if (currentTab == 1) {
        for (int i = 0; i < banTable->rowCount(); ++i) {
            QJsonObject obj;
            obj["name"] = banTable->item(i, 0)->text();
            obj["uuid"] = banTable->item(i, 1)->text();
            obj["created"] = banTable->item(i, 2)->text();
            obj["expires"] = banTable->item(i, 3)->text();
            obj["reason"] = banTable->item(i, 4)->text();
            array.append(obj);
        }
    } else if (currentTab == 2) {
        for (int i = 0; i < opTable->rowCount(); ++i) {
            QJsonObject obj;
            obj["name"] = opTable->item(i, 0)->text();
            obj["uuid"] = opTable->item(i, 1)->text();
            obj["level"] = opTable->item(i, 2)->text().toInt();
            obj["bypassesPlayerLimit"] = (opTable->item(i, 3)->text() == "true");
            array.append(obj);
        }
    }

    QFile file(fileName);
    if (file.open(QIODevice::WriteOnly)) {
        QJsonDocument doc(array);
        file.write(doc.toJson(QJsonDocument::Indented));
        file.close();
        QMessageBox::information(this, "Saved", "File saved successfully!");
    }
}

void MainWindow::onRemoveSelected() {
    int currentTab = tabWidget->currentIndex();
    if (currentTab > 2) return;

    QTableWidget *activeTable = (currentTab == 0) ? wlTable : (currentTab == 1) ? banTable : opTable;
    int currentRow = activeTable->currentRow();
    if (currentRow >= 0) {
        activeTable->removeRow(currentRow);
    }
}

void MainWindow::onClearTable() {
    int currentTab = tabWidget->currentIndex();
    if (currentTab > 2) return;

    QTableWidget *activeTable = (currentTab == 0) ? wlTable : (currentTab == 1) ? banTable : opTable;
    activeTable->setRowCount(0);
}