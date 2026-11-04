#include "PokerUI.h"
#include <QtWidgets/QApplication>

int main(int argc, char *argv[])
{
    QApplication app(argc, argv);
    PokerUI window;
    window.show();
    return app.exec();
}
