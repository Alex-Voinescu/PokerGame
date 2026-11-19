
#include "PokerUI.h"
#include "MainMenuWidget.h"
#include "PokerTableWidget.h"

PokerUI::PokerUI(QWidget* parent)
    : QMainWindow(parent)
{
    ui.setupUi(this);

    resize(1100, 680);

    showMainMenu();
}

PokerUI::~PokerUI()
{}

void PokerUI::showMainMenu()
{
    auto* menu = new MainMenuWidget(this);

    setCentralWidget(menu);

    connect(menu, &MainMenuWidget::startGameRequested,
        this,
        [this](const QString& name, int avatar, int difficulty)
        {
            auto* game = new PokerTableWidget(
                name,
                avatar,
                difficulty,
                this
            );

            setCentralWidget(game);

            connect(game, &PokerTableWidget::homeRequested,
                this, &PokerUI::showMainMenu);
        });
}
