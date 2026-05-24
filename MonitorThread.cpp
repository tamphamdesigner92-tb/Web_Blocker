#include "MonitorThread.h"
#include <QUrl>
#include <windows.h>
// #include <UIAutomation.h> // Sẽ cần thiết cho phiên bản lấy URL nâng cao
#include <QMutexLocker>

MonitorThread::MonitorThread(QObject *parent) : QThread(parent) {}

void MonitorThread::setKeywords(const QStringList &kw) {
    QMutexLocker locker(&mutex); // KHÓA LẠI: Bắt luồng ngầm phải đợi đến khi cập nhật xong từ khóa
    keywords = kw; }
void MonitorThread::setBlockingActive(bool active) { 
    QMutexLocker locker(&mutex);
    isBlockingActive = active; }

void MonitorThread::run() {
    while (!isInterruptionRequested()) {
        QThread::msleep(1000); // Ngủ 1 giây

        if (!isBlockingActive) continue;

        QString currentUrl = getUrlOnWindows();

        if (!currentUrl.isEmpty() && checkIfDomainIsBlocked(currentUrl)) {
            emit violationDetected(currentUrl); // Báo về MainWindow hiển thị thông báo
            closeCurrentTab(); // Đóng tab ngay lập tức
            QThread::msleep(1500); // Chờ 1.5s
        }
    }
}

bool MonitorThread::checkIfDomainIsBlocked(const QString &urlStr) {
    QMutexLocker locker(&mutex); // KHÓA LẠI: Đang đọc từ khóa để chặn web, cấm luồng chính vào xóa!
    QString fixedUrl = urlStr;
    if (!fixedUrl.startsWith("http")) fixedUrl.prepend("http://");
    
    QUrl url(fixedUrl);
    QString domain = url.host().toLower();

    for (const QString &kw : keywords) {
        if (domain.contains(kw.trimmed().toLower())) return true;
    }
    return false;
}

void MonitorThread::closeCurrentTab() {
    // Tương đương pyautogui.hotkey('ctrl', 'w')
    INPUT inputs[4] = {0};
    inputs[0].type = INPUT_KEYBOARD; inputs[0].ki.wVk = VK_CONTROL;
    inputs[1].type = INPUT_KEYBOARD; inputs[1].ki.wVk = 'W';
    inputs[2].type = INPUT_KEYBOARD; inputs[2].ki.wVk = 'W'; inputs[2].ki.dwFlags = KEYEVENTF_KEYUP;
    inputs[3].type = INPUT_KEYBOARD; inputs[3].ki.wVk = VK_CONTROL; inputs[3].ki.dwFlags = KEYEVENTF_KEYUP;
    SendInput(4, inputs, sizeof(INPUT));
}

QString MonitorThread::getUrlOnWindows() {
    // LƯU Ý: Để lấy chính xác URL bằng C++, bạn cần dùng COM và UIAutomation.
    // Vì mã UIAutomation trong C++ rất dài (khoảng 150 dòng), tạm thời đây là cấu trúc giữ chỗ.
    // Nếu cửa sổ hiện tại có tiêu đề chứa từ khóa, ta cũng có thể bắt nó qua GetWindowTextW.
    
    HWND hwnd = GetForegroundWindow();
    if (hwnd) {
        wchar_t windowTitle[256];
        GetWindowTextW(hwnd, windowTitle, 256);
        QString title = QString::fromWCharArray(windowTitle).toLower();
        
        // Cách workaround đơn giản thay vì đọc URL: đọc Title của trình duyệt
        for(const auto& kw : keywords) {
            if(title.contains(kw.trimmed().toLower())) {
                return kw; // Trả về từ khóa bị vi phạm để trigger hàm đóng tab
            }
        }
    }
    return "";
}