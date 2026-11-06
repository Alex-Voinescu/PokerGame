#include "PokerUI.h"
#include "MainMenuWidget.h"

#include <QMessageBox>

PokerUI::PokerUI(QWidget* parent)
    : QMainWindow(parent)
{
    ui.setupUi(this);

    auto* menu = new MainMenuWidget(this);
    setCentralWidget(menu);

    connect(menu, &MainMenuWidget::startGameRequested,
        this,
        [this](const QString& name, int avatar, int difficulty)
        {
            QString difficultyName;

            switch (difficulty)
            {
            case 0: difficultyName = "Easy"; break;
            case 1: difficultyName = "Medium"; break;
            case 2: difficultyName = "Hard"; break;
            }

            QMessageBox::information(
                this,
                "Profile selected",
                QString("Player: %1\nAvatar ID: %2\nDifficulty: %3")
                .arg(name)
                .arg(avatar)
                .arg(difficultyName)
            );
        });
}

PokerUI::~PokerUI()
{}
