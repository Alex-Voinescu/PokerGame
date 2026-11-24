#include "PokerUI.h"
#include "MainMenuWidget.h"
#include "PokerTableWidget.h"

#include "../PokerLogic/Factories/PokerGameCreator.h"
#include "../PokerLogic/Enums/BotDifficulty.h"

#include <utility>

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
            PokerGameCreator gameCreator;

            auto game = gameCreator.createGame(
                name.toStdString(),
                static_cast<BotDifficulty>(difficulty)
            );  

            auto* table = new PokerTableWidget(
                std::move(game),
                avatar,
                static_cast<BotDifficulty>(difficulty),
                this
            );

            setCentralWidget(table);

            connect(table, &PokerTableWidget::homeRequested,
                this, &PokerUI::showMainMenu);
        });
}
