#include <QApplication>
#include "mainwindow.h"
#include "databasemanager.h"

int main(int argc, char *argv[]) {
    QApplication a(argc, argv);
    
    // 初始化数据库
    DatabaseManager::instance().initDatabase();
    
    // 创建并显示主窗口
    MainWindow w;
    w.showMaximized();
    
    return QApplication::exec();
}
