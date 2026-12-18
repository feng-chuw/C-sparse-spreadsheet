#include "window.h"
#include <QApplication>
#include <QMessageBox>

int main(int argc, char* argv[]) {
    QApplication app(argc, argv);
    Window window;
    if (app.arguments().size() > 1 && !window.load(app.arguments().at(1))) {
        QMessageBox::warning(&window, "Open", "Could not load the requested sheet.");
    }
    window.show();
    return app.exec();
}
