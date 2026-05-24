#include "MainWindow.h"
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QLabel>
#include <QFile>
#include <QJsonDocument>
#include <QJsonObject>
#include <QJsonArray>
#include <QMenu>
#include <QAction>
#include <QCloseEvent>
#include <QInputDialog>
#include <QMessageBox>
#include <QCoreApplication>
#include <QSettings>
#include <QDir>
#include <QRandomGenerator>
#include <QIcon>
#include <QStandardPaths>
#include <QSet>
#include <QDebug>

MainWindow::MainWindow(QWidget *parent) : QMainWindow(parent), isBlockingActive(true) {
    setWindowTitle("Trình Chặn Web An Toàn");
    setWindowIcon(QIcon(":/icon.ico"));
    setFixedSize(500, 380);

    // 1. Tải cấu hình từ JSON
    loadConfig();

    initMenu();

    // 2. Khởi tạo Giao diện và Khay hệ thống (System Tray)
    initUI();
    initTray();
    setupAutoStart();

    // 3. Khởi tạo và chạy luồng giám sát ngầm
    monitorThread = new MonitorThread(this);
    monitorThread->setKeywords(keywordsList);
    monitorThread->setBlockingActive(isBlockingActive);
    
    // Kết nối tín hiệu phát hiện vi phạm với hàm xử lý
    connect(monitorThread, &MonitorThread::violationDetected, this, &MainWindow::handleViolation);
    
    monitorThread->start();

    keywordSyncService = new KeywordSyncService(this);
    connect(keywordSyncService, &KeywordSyncService::syncSucceeded,
            this, &MainWindow::onKeywordSyncSucceeded);
    connect(keywordSyncService, &KeywordSyncService::syncFailed,
            this, &MainWindow::onKeywordSyncFailed);
    keywordSyncService->startSync();
}

MainWindow::~MainWindow() {
    if (monitorThread->isRunning()) {
        monitorThread->requestInterruption();
        monitorThread->wait();
    }
}

void MainWindow::initUI() {
    QWidget *centralWidget = new QWidget(this);
    setCentralWidget(centralWidget);
    QVBoxLayout *layout = new QVBoxLayout(centralWidget);

    // Nút Bật/Tắt chặn web
    btnToggle = new QPushButton("Đang BẬT chế độ chặn web", this);
    btnToggle->setStyleSheet("background-color: green; color: white; font-weight: bold; padding: 10px;");
    connect(btnToggle, &QPushButton::clicked, this, &MainWindow::toggleBlocking);
    layout->addWidget(btnToggle);

    // Danh sách từ khóa
    layout->addWidget(new QLabel("Danh sách từ khóa bị chặn (áp dụng cho Tên Miền/Tiêu đề):", this));
    kwList = new QListWidget(this);
    kwList->addItems(keywordsList);
    layout->addWidget(kwList);

    // Khu vực nhập từ khóa mới
    QHBoxLayout *kwLayout = new QHBoxLayout();
    kwInput = new QLineEdit(this);
    kwInput->setPlaceholderText("Nhập từ khóa...");
    
    QPushButton *btnAddKw = new QPushButton("Thêm", this);
    connect(btnAddKw, &QPushButton::clicked, this, &MainWindow::addKeyword);
    
    QPushButton *btnDelKw = new QPushButton("Xóa chọn", this);
    connect(btnDelKw, &QPushButton::clicked, this, &MainWindow::removeKeyword);

    kwLayout->addWidget(kwInput);
    kwLayout->addWidget(btnAddKw);
    kwLayout->addWidget(btnDelKw);
    layout->addLayout(kwLayout);
}

void MainWindow::initTray() {
    trayIcon = new QSystemTrayIcon(this);
    trayIcon->setIcon(QIcon(":/icon.ico"));

    QMenu *trayMenu = new QMenu(this);
    
    QAction *showAction = new QAction("Mở giao diện", this);
    connect(showAction, &QAction::triggered, this, &MainWindow::show);
    trayMenu->addAction(showAction);
    
    QAction *changePwdAction = new QAction("Đổi mật khẩu", this);
    connect(changePwdAction, &QAction::triggered, this, &MainWindow::changePassword);
    trayMenu->addAction(changePwdAction);
    
    trayMenu->addSeparator(); // Đường kẻ ngang phân cách

    QAction *quitAction = new QAction("Bắt buộc thoát", this);
    connect(quitAction, &QAction::triggered, this, [this]() {
        // Yêu cầu mật khẩu trước khi thoát giống bản Python
        bool ok;
        QString text = QInputDialog::getText(this, "Yêu cầu mật khẩu",
                                             "Vui lòng nhập mật khẩu hiện tại:", QLineEdit::Password,
                                             "", &ok);
        if (ok && text == password) {
            QCoreApplication::quit();
        } else if (ok) {
            QMessageBox::warning(this, "Lỗi", "Sai mật khẩu!");
        }
    });
    trayMenu->addAction(quitAction);

    trayIcon->setContextMenu(trayMenu);
    trayIcon->show();
}

void MainWindow::loadConfig() {
    QFile file(getConfigPath()); // Gọi hàm lấy đường dẫn ẩn
    if (file.open(QIODevice::ReadOnly)) {
        QByteArray encryptedData = file.readAll();
        QByteArray jsonData = QByteArray::fromBase64(encryptedData); // Giải mã Base64
        
        QJsonDocument doc(QJsonDocument::fromJson(jsonData));
        QJsonObject config = doc.object();

        password = config["password"].toString();
        QJsonArray kwArray = config["keywords"].toArray();
        for (const QJsonValue &val : kwArray) {
            keywordsList.append(val.toString());
        }
        keywordsList = normalizeAndDedupe(keywordsList);
        file.close();
    } else {
        // Mặc định nếu chạy lần đầu (chưa có file sys_core.dat)
        password = "123";
        keywordsList << "thien dia" << "jav" << "viet69" << "lauxanh" << "vlxx";
        keywordsList = normalizeAndDedupe(keywordsList);
    }
}

void MainWindow::saveConfig() {
    QJsonObject config;
    config["password"] = password;
    QJsonArray kwArray;
    for (const QString &kw : keywordsList) {
        kwArray.append(kw);
    }
    config["keywords"] = kwArray;

    QFile file(getConfigPath());
    if (file.open(QIODevice::WriteOnly)) {
        QJsonDocument doc(config);
        QByteArray jsonData = doc.toJson();
        QByteArray encryptedData = jsonData.toBase64(); // Mã hóa toàn bộ JSON thành Base64
        
        file.write(encryptedData);
        file.close();
    }
}

void MainWindow::toggleBlocking() {
    // Yêu cầu mật khẩu, nếu sai thì dừng lại ngay
    if (!checkPassword()) return;

    // Đổi trạng thái
    isBlockingActive = !isBlockingActive;
    monitorThread->setBlockingActive(isBlockingActive);

    // Cập nhật giao diện
    if (isBlockingActive) {
        btnToggle->setText("Đang BẬT chế độ chặn web");
        btnToggle->setStyleSheet("background-color: green; color: white; font-weight: bold; padding: 10px;");
        QMessageBox::information(this, "Trạng thái", "Đã BẬT chế độ chặn web!");
    } else {
        btnToggle->setText("Đang TẮT chế độ chặn web");
        btnToggle->setStyleSheet("background-color: gray; color: white; font-weight: bold; padding: 10px;");
        QMessageBox::information(this, "Trạng thái", "Đã TẮT chế độ chặn web!");
    }
}

void MainWindow::addKeyword() {
    // 1. Lấy toàn bộ chuỗi người dùng nhập vào
    QString input = kwInput->text();
    
    // 2. Cắt chuỗi thành một danh sách dựa trên dấu phẩy (,)
    // Qt::SkipEmptyParts giúp loại bỏ các phần tử rỗng nếu người dùng gõ dư dấu phẩy (VD: "a,,b")
    QStringList newKeywords = input.split(",", Qt::SkipEmptyParts);
    
    bool isAdded = false; // Biến cờ để kiểm tra xem có từ khóa nào thực sự được thêm không

    // 3. Duyệt qua từng từ khóa vừa được cắt ra
    for (QString kw : newKeywords) {
        kw = kw.trimmed().toLower(); // Chuẩn hóa nhất quán với danh sách đồng bộ
        
        // Kiểm tra điều kiện: Từ khóa không rỗng và chưa tồn tại trong danh sách
        if (!kw.isEmpty() && !keywordsList.contains(kw)) {
            keywordsList.append(kw);
            kwList->addItem(kw);
            isAdded = true; // Đánh dấu là đã có thêm mới
        }
    }

    // 4. Nếu có ít nhất 1 từ khóa được thêm thành công thì mới lưu và cập nhật
    if (isAdded) {
        saveConfig();
        monitorThread->setKeywords(keywordsList); // Cập nhật cho luồng ngầm
    }
    
    // Dọn sạch ô nhập liệu dù có thêm thành công hay không
    kwInput->clear();
}

void MainWindow::removeKeyword() {
    QList<QListWidgetItem*> selectedItems = kwList->selectedItems();
    if (selectedItems.isEmpty()) return;

    if (!checkPassword()) return; // Yêu cầu mật khẩu trước khi xóa

    for (QListWidgetItem *item : selectedItems) {
        QString kw = item->text();
        keywordsList.removeAll(kw);
        // Trong Qt, chỉ cần gọi delete item là nó tự động rút an toàn khỏi giao diện
        delete item; 
    }
    
    saveConfig();
    monitorThread->setKeywords(keywordsList);
}

void MainWindow::onKeywordSyncSucceeded(const QStringList &remoteKeywords) {
    QStringList merged = keywordsList;
    merged.append(remoteKeywords);
    merged = normalizeAndDedupe(merged);

    if (merged == keywordsList) {
        qDebug() << "Keyword sync: no changes after merge";
        return;
    }

    keywordsList = merged;
    kwList->clear();
    kwList->addItems(keywordsList);
    monitorThread->setKeywords(keywordsList);
    saveConfig();

    qDebug() << "Keyword sync: local list updated to" << keywordsList.size() << "keywords";
}

void MainWindow::onKeywordSyncFailed(const QString &errorMessage) {
    qDebug() << "Keyword sync fallback to local list:" << errorMessage;
}

void MainWindow::handleViolation(const QString &url) {
    // Hiển thị thông báo (Bong bóng) ở góc phải màn hình
    trayIcon->showMessage("Đã chặn!", "Trang web vi phạm đã bị hệ thống buộc đóng.", QSystemTrayIcon::Warning, 2000);
}

void MainWindow::closeEvent(QCloseEvent *event) {
    // Ghi đè sự kiện bấm nút X đỏ để thu nhỏ xuống khay hệ thống
    event->ignore();
    this->hide();
    trayIcon->showMessage("Trình Chặn Web", "Đang chạy ngầm để bảo vệ.", QSystemTrayIcon::Information, 2000);
}

bool MainWindow::checkPassword() {
    bool ok;
    QString text = QInputDialog::getText(this, "Yêu cầu mật khẩu",
                                         "Vui lòng nhập mật khẩu hiện tại:", QLineEdit::Password,
                                         "", &ok);
    if (ok) {
        // Sử dụng .trimmed() để cắt bỏ dấu cách lỡ bấm nhầm
        if (text.trimmed() == password.trimmed()) {
            return true;
        } else {
            QMessageBox::warning(this, "Lỗi", "Sai mật khẩu!");
        }
    }
    return false;
}

void MainWindow::setupAutoStart() {
    // Đường dẫn trỏ tới Registry tự khởi động của Windows
    QSettings bootUpSettings("HKEY_CURRENT_USER\\Software\\Microsoft\\Windows\\CurrentVersion\\Run", QSettings::NativeFormat);
    
    // Lấy đường dẫn tuyệt đối của file .exe hiện tại
    QString appPath = QDir::toNativeSeparators(QCoreApplication::applicationFilePath());
    
    // Thêm key WebBlockerApp để Windows tự chạy file .exe khi bật máy
    bootUpSettings.setValue("WebBlockerApp", "\"" + appPath + "\"");
}

void MainWindow::changePassword() {
    QDialog dialog(this);
    dialog.setWindowTitle("Đổi mật khẩu");
    dialog.setFixedSize(350, 220);
    QFormLayout layout(&dialog);

    QLineEdit *oldPwd = new QLineEdit(&dialog);
    oldPwd->setEchoMode(QLineEdit::Password);
    
    QLineEdit *newPwd = new QLineEdit(&dialog);
    newPwd->setEchoMode(QLineEdit::Password);
    
    QLineEdit *confirmPwd = new QLineEdit(&dialog);
    confirmPwd->setEchoMode(QLineEdit::Password);

    layout.addRow("Mật khẩu cũ:", oldPwd);
    layout.addRow("Mật khẩu mới:", newPwd);
    layout.addRow("Xác nhận:", confirmPwd);

    // Nút tạo mật khẩu ngẫu nhiên
    QPushButton *btnGen = new QPushButton("Tự tạo mật khẩu ngẫu nhiên", &dialog);
    layout.addRow(btnGen);
    connect(btnGen, &QPushButton::clicked, [&]() {
        // Danh sách ký tự dùng để tạo mật khẩu
        QString chars = "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789!@#$%^&*";
        QString randomPwd;
        for(int i = 0; i < 10; ++i) { // Độ dài mật khẩu là 10 ký tự
            int index = QRandomGenerator::global()->bounded(chars.length());
            randomPwd.append(chars.at(index));
        }
        
        newPwd->setText(randomPwd);
        newPwd->setEchoMode(QLineEdit::Normal); // Hiện mật khẩu ra để copy
        confirmPwd->setText(randomPwd);
        confirmPwd->setEchoMode(QLineEdit::Normal);
        
        QMessageBox::information(&dialog, "Mật khẩu tự tạo", 
                                 "Mật khẩu mới của bạn là: " + randomPwd + "\n\nHãy copy và lưu lại ở nơi an toàn!");
    });

    // Nút lưu
    QPushButton *btnSave = new QPushButton("Lưu thay đổi", &dialog);
    layout.addRow(btnSave);
    connect(btnSave, &QPushButton::clicked, [&]() {
        if (oldPwd->text() != password) {
            QMessageBox::warning(&dialog, "Lỗi", "Mật khẩu cũ không chính xác!");
            return;
        }
        if (newPwd->text() != confirmPwd->text() || newPwd->text().isEmpty()) {
            QMessageBox::warning(&dialog, "Lỗi", "Mật khẩu mới không hợp lệ hoặc không khớp!");
            return;
        }
        
        password = newPwd->text(); // Cập nhật biến mật khẩu
        saveConfig();              // Lưu vào file app_config.json
        QMessageBox::information(&dialog, "Thành công", "Đổi mật khẩu thành công!");
        dialog.accept();           // Đóng cửa sổ
    });

    dialog.exec(); // Hiển thị Dialog
}

void MainWindow::initMenu() {
    // Tạo thanh Menu Bar ở trên cùng giống hệt bản Python
    QMenuBar *menuBar = this->menuBar();
    QMenu *settingsMenu = menuBar->addMenu("Cài đặt");

    // Thêm nút Đổi mật khẩu
    QAction *changePwdAction = new QAction("Đổi mật khẩu", this);
    connect(changePwdAction, &QAction::triggered, this, &MainWindow::changePassword);
    settingsMenu->addAction(changePwdAction);
}

QString MainWindow::getConfigPath() {
    // Trỏ vào thư mục AppData\Local ẩn của Windows
    QString path = QStandardPaths::writableLocation(QStandardPaths::AppLocalDataLocation);
    QDir dir(path);
    if (!dir.exists()) {
        dir.mkpath("."); // Tạo thư mục nếu chưa có
    }
    return dir.filePath("sys_core.dat"); // Đổi đuôi thành .dat ngụy trang
}

QStringList MainWindow::normalizeAndDedupe(const QStringList &keywords) const {
    QStringList normalized;
    QSet<QString> seen;

    for (QString keyword : keywords) {
        keyword = keyword.trimmed().toLower();
        if (keyword.isEmpty() || seen.contains(keyword)) {
            continue;
        }
        seen.insert(keyword);
        normalized.append(keyword);
    }

    return normalized;
}
