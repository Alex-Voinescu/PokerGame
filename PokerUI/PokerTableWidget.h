#pragma once

#include <QWidget>
#include <QString>

#include <memory>
#include <vector>
#include <optional>
#include <array>

#include "../PokerLogic/API/Interfaces/IGame.h"
#include "../PokerLogic/API/Interfaces/IGameListener.h"
#include "../PokerLogic/Enums/BotDifficulty.h"

class QSlider;
class QLabel;
class QPushButton;
class QPaintEvent;
class QResizeEvent;
class QTimer;

class PokerTableWidget : public QWidget, public IGameListener
{
    Q_OBJECT

public:
    explicit PokerTableWidget(
        std::unique_ptr<IGame> game,
        int avatarIndex,
        BotDifficulty difficulty,
        QWidget* parent = nullptr
    );

    ~PokerTableWidget() override;

signals:
    void homeRequested();

protected:
    void paintEvent(QPaintEvent* event) override;
    void resizeEvent(QResizeEvent* event) override;

    //IGameListener
    void onPlayerAction(int playerIndex, PlayerAction action, int amount) override;
    void onStageChanged(GameStage stage) override;
    void onCommunityCardsDealt(const std::vector<Card>& cards) override;
    void onPotUpdated(int pot) override;
    void onCurrentPlayerChanged(int playerIndex) override;
    void onHandEnded() override;
    void onPlayerChipsUpdated(int playerIndex, int chips) override;
    void onShowdown() override;

private:
    std::unique_ptr<IGame> m_game;

    QTimer* m_botTimer;
    QTimer* m_nextHandTimer;
    bool m_handActive = false;

    int avatarIndex;
    BotDifficulty m_difficulty;

    std::vector<PlayerInfo> m_players;
    std::vector<Card> m_communityCards;
    std::optional<std::array<Card, 2>> m_humanCards;
    std::optional<ShowdownResult> m_showdownResult;

    int m_pot = 0;
    int m_currentPlayerIndex = -1;
    int m_currentBet = 0;

    int m_dealerIndex = -1;
    int m_smallBlindPlayerIndex = -1;
    int m_bigBlindPlayerIndex = -1;

    int m_raiseMinimum = 0;
    int m_raiseMaximum = 0;
    PlayerAction m_pendingBetAction = PlayerAction::Raise;

    GameStage m_currentStage = GameStage::PreFlop;

    QString statusText;

    QPushButton* homeButton;
    QPushButton* foldButton;
    QPushButton* callButton;
    QPushButton* raiseButton;
    QPushButton* allInButton;

    QSlider* raiseSlider;
    QLabel* raiseAmountLabel;
    QPushButton* confirmRaiseButton;
    QPushButton* cancelRaiseButton;

    void setupButtons();
    void refreshGameState();

    void scheduleNextBotTurn();
    void processNextBotTurn();
    void startNextHand();

    QString getRankSymbol(CardRank rank) const;
    QString getSuitSymbol(CardSuit suit) const;
    QString getHandRankName(HandRank rank) const;
};
