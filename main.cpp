#include <QApplication>
#include "MainWindow.h"

int main(int argc, char *argv[]) {
    QApplication app(argc, argv);
    
    // Giữ ứng dụng chạy ngầm khi đóng cửa sổ (giống setQuitOnLastWindowClosed(False))
    app.setQuitOnLastWindowClosed(false); 

    MainWindow w;
    w.show();

    return app.exec();
}