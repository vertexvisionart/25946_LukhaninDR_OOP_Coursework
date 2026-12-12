#include "window.h"
#include <QApplication>

int main(int argc, char* argv[]) {
    QApplication app(argc, argv);
    app.setStyle("Windows");
    Window window;
    window.show();
    return app.exec();
}
