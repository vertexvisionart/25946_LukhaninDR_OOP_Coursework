#include "window.h"
#include <QApplication>
#include <QDir>
#include <QLockFile>
#include <QMessageBox>
#include <QStandardPaths>

int main(int argc, char* argv[]) {
    QApplication app(argc, argv);
    app.setStyle("Fusion");

    QDir dir(QStandardPaths::writableLocation(QStandardPaths::AppDataLocation));
    if (!dir.mkpath(".")) {
        QMessageBox::critical(nullptr, "Банкомат", "Не удалось создать папку для данных.");
        return 1;
    }

    // Два открытых окна могли бы перезаписать операции друг друга.
    QLockFile lock(dir.filePath("session.lock"));
    if (!lock.tryLock()) {
        QMessageBox::warning(nullptr, "Банкомат", lock.error() == QLockFile::LockFailedError
            ? "Банкомат уже запущен." : "Нет доступа к папке данных.");
        return 1;
    }

    Window window(dir.filePath("session.json"));
    window.show();
    return app.exec();
}
