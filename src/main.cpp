#include <QApplication>
#include <QFont>
#include "mainwindow.h"

int main(int argc, char *argv[])
{
    QApplication app(argc, argv);
    app.setApplicationName(QStringLiteral("FocusTomato"));
    app.setOrganizationName(QStringLiteral("FocusTomato"));

    // 默认字体，保证中文正常显示
    QFont font = app.font();
    font.setFamily(QStringLiteral("Microsoft YaHei"));
    app.setFont(font);

    MainWindow w;
    w.show();
    return app.exec();
}
