#include <QApplication>
#include <QDir>
#include <QFileInfo>
#include <iostream>

#include "MainWindow.h"

int main(int argc, char *argv[]) {
    QApplication app(argc, argv);
    QApplication::setApplicationName("cview");

    QString target;
    if (argc >= 2) {
        target = QString::fromLocal8Bit(argv[1]);
    } else {
        target = QDir::currentPath();
    }

    QFileInfo info(target);
    if (!info.exists()) {
        std::cerr << "cview: path does not exist: " << target.toStdString() << "\n";
        return 1;
    }

    const QString dirPath = info.isDir()
        ? info.absoluteFilePath()
        : info.absolutePath();

    MainWindow w(dirPath);
    if (info.isFile()) {
        w.selectFile(info.absoluteFilePath());
    }
    w.show();
    return app.exec();
}
