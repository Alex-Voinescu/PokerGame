#include <gtest/gtest.h>
#include <gmock/gmock.h>
#include <memory>
#include <vector>

#include "API/Interfaces/IGame.h"
#include "API/Interfaces/IGameListener.h"

using ::testing::_;
using ::testing::AnyNumber;
using ::testing::InSequence;
using ::testing::NiceMock;
using ::testing::SizeIs;
using ::testing::StrictMock;

class MockGameListener : public IGameListener
{
public:
    MOCK_METHOD(void, onPlayerAction, (int playerIndex, PlayerAction action, int amount), (override));
    MOCK_METHOD(void, onStageChanged, (GameStage stage), (override));
    MOCK_METHOD(void, onCommunityCardsDealt, (const std::vector<Card>& cards), (override));
    MOCK_METHOD(void, onPotUpdated, (int pot), (override));
    MOCK_METHOD(void, onCurrentPlayerChanged, (int playerIndex), (override));
    MOCK_METHOD(void, onHandEnded, (), (override));
    MOCK_METHOD(void, onPlayerChipsUpdated, (int playerIndex, int chips), (override));
    MOCK_METHOD(void, onShowdown, (), (override));
};


TEST(GameListenerTest, StartHand_EmitsExactEventSequence)
{
    auto game = IGame::createGame("Hero", BotDifficulty::Easy);
    StrictMock<MockGameListener> listener;
    game->addListener(&listener);

    {
        InSequence seq;
        EXPECT_CALL(listener, onPlayerChipsUpdated(1, 999));
        EXPECT_CALL(listener, onPotUpdated(1));

        EXPECT_CALL(listener, onPlayerChipsUpdated(2, 998));
        EXPECT_CALL(listener, onPotUpdated(3));

        EXPECT_CALL(listener, onCurrentPlayerChanged(3));
    }

    game->startHand();
}


TEST(GameListenerTest, InvalidAction_TriggersNoListenerCallbacks)
{
    auto game = IGame::createGame("Hero", BotDifficulty::Easy);
    StrictMock<MockGameListener> listener;

    game->startHand();
    game->addListener(&listener);

    game->performAction(PlayerAction::Check, 0);

    game->performAction(PlayerAction::Bet, 10);

    game->performAction(PlayerAction::Raise, 1);

    {
        InSequence seq;
        EXPECT_CALL(listener, onPlayerChipsUpdated(3, 998));
        EXPECT_CALL(listener, onPotUpdated(5));
        EXPECT_CALL(listener, onPlayerAction(3, PlayerAction::Call, 2));
        EXPECT_CALL(listener, onCurrentPlayerChanged(4));
    }
    game->performAction(PlayerAction::Call, 0);
}


TEST(GameListenerTest, AddListener_IgnoresNullptrAndPreventsDuplicates)
{
    auto game = IGame::createGame("Hero", BotDifficulty::Easy);
    StrictMock<MockGameListener> listener;

    game->addListener(nullptr);
    game->addListener(&listener);
    game->addListener(&listener);

    EXPECT_CALL(listener, onPlayerChipsUpdated(1, 999)).Times(1);
    EXPECT_CALL(listener, onPotUpdated(1)).Times(1);
    EXPECT_CALL(listener, onPlayerChipsUpdated(2, 998)).Times(1);
    EXPECT_CALL(listener, onPotUpdated(3)).Times(1);
    EXPECT_CALL(listener, onCurrentPlayerChanged(3)).Times(1);

    game->startHand();
}

TEST(GameListenerTest, RemoveListener_StopsReceivingSubsequentEvents)
{
    auto game = IGame::createGame("Hero", BotDifficulty::Easy);
    StrictMock<MockGameListener> listener1;
    StrictMock<MockGameListener> listener2;

    game->addListener(&listener1);
    game->addListener(&listener2);

    EXPECT_CALL(listener1, onPlayerChipsUpdated(_, _)).Times(2);
    EXPECT_CALL(listener1, onPotUpdated(_)).Times(2);
    EXPECT_CALL(listener1, onCurrentPlayerChanged(3)).Times(1);

    EXPECT_CALL(listener2, onPlayerChipsUpdated(_, _)).Times(2);
    EXPECT_CALL(listener2, onPotUpdated(_)).Times(2);
    EXPECT_CALL(listener2, onCurrentPlayerChanged(3)).Times(1);

    game->startHand();

    game->removeListener(&listener1);
    game->removeListener(&listener1);

    EXPECT_CALL(listener2, onPlayerAction(3, PlayerAction::Fold, 0)).Times(1);
    EXPECT_CALL(listener2, onCurrentPlayerChanged(4)).Times(1);

    game->performAction(PlayerAction::Fold, 0);
}


TEST(GameStateQueryTest, HumanCardsAndPlayersInfo_BeforeAndAfterStartHand)
{
    auto game = IGame::createGame("Hero", BotDifficulty::Easy);

    EXPECT_FALSE(game->getHumanPlayerCards().has_value());

    const auto initialPlayers = game->getPlayers();
    ASSERT_EQ(initialPlayers.size(), 5u);
    EXPECT_EQ(initialPlayers[0].name, "Hero");
    EXPECT_EQ(initialPlayers[0].type, PlayerType::Human);
    EXPECT_EQ(initialPlayers[0].chips, 1000);

    game->startHand();

    const auto humanCards = game->getHumanPlayerCards();
    ASSERT_TRUE(humanCards.has_value());
    EXPECT_NE((*humanCards)[0], (*humanCards)[1]);

    EXPECT_EQ(game->getCurrentStage(), GameStage::PreFlop);
    EXPECT_TRUE(game->getCommunityCards().empty());
    EXPECT_EQ(game->getPot(), 3);
    EXPECT_EQ(game->getCurrentBet(), 2);
    EXPECT_EQ(game->getMinimumRaiseAmount(), 2);
    EXPECT_EQ(game->getDealerIndex(), 0);
    EXPECT_EQ(game->getSmallBlindPlayerIndex(), 1);
    EXPECT_EQ(game->getBigBlindPlayerIndex(), 2);
    EXPECT_EQ(game->getCurrentPlayerIndex(), 3);
    EXPECT_EQ(game->getHumanPlayerCurrentBetRound(), 0);
    EXPECT_FALSE(game->getShowdownResult().has_value());
    EXPECT_FALSE(game->isGameOver());

    const auto players = game->getPlayers();
    EXPECT_EQ(players[1].chips, 999);
    EXPECT_EQ(players[2].chips, 998);
    EXPECT_EQ(players[1].type, PlayerType::Bot);
    EXPECT_EQ(players[1].status, PlayerStatus::Active);
}


TEST(GameListenerTest, AllInHand_NotifiesStagesCommunityCardsShowdownAndHandEnd)
{
    auto game = IGame::createGame("Hero", BotDifficulty::Easy);
    NiceMock<MockGameListener> listener;
    game->addListener(&listener);

    game->startHand();

    EXPECT_CALL(listener, onPotUpdated(_)).Times(AnyNumber());

    {
        InSequence seq;
        EXPECT_CALL(listener, onPlayerAction(3, PlayerAction::AllIn, 1000));
        EXPECT_CALL(listener, onPlayerAction(4, PlayerAction::AllIn, 1000));
        EXPECT_CALL(listener, onPlayerAction(0, PlayerAction::AllIn, 1000));
        EXPECT_CALL(listener, onPlayerAction(1, PlayerAction::AllIn, 999));
        EXPECT_CALL(listener, onPlayerAction(2, PlayerAction::AllIn, 998));

        EXPECT_CALL(listener, onStageChanged(GameStage::Flop));
        EXPECT_CALL(listener, onCommunityCardsDealt(SizeIs(3)));
        EXPECT_CALL(listener, onStageChanged(GameStage::Turn));
        EXPECT_CALL(listener, onCommunityCardsDealt(SizeIs(1)));
        EXPECT_CALL(listener, onStageChanged(GameStage::River));
        EXPECT_CALL(listener, onCommunityCardsDealt(SizeIs(1)));
        EXPECT_CALL(listener, onStageChanged(GameStage::Showdown));
        EXPECT_CALL(listener, onShowdown());
        EXPECT_CALL(listener, onPotUpdated(0));
        EXPECT_CALL(listener, onHandEnded());
    }

    for (int i = 0; i < 5; ++i)
    {
        game->performAction(PlayerAction::AllIn, 0);

        if (i == 2)
            EXPECT_EQ(game->getHumanPlayerCurrentBetRound(), 1000);
    }

    EXPECT_EQ(game->getCurrentStage(), GameStage::Showdown);
    EXPECT_EQ(game->getCommunityCards().size(), 5u);
    EXPECT_TRUE(game->getShowdownResult().has_value());

    int playersWithChips = 0;
    for (const PlayerInfo& player : game->getPlayers())
        if (player.chips > 0)
            ++playersWithChips;
    EXPECT_EQ(game->isGameOver(), game->getPlayers()[0].chips == 0 || playersWithChips < 2);
}


TEST(GameListenerTest, PlayNextBotTurn_ActsForBotsButNotForHuman)
{
    auto game = IGame::createGame("Hero", BotDifficulty::Easy);
    NiceMock<MockGameListener> listener;
    game->startHand();
    game->addListener(&listener);

    ASSERT_EQ(game->getCurrentPlayerIndex(), 3);
    EXPECT_CALL(listener, onPlayerAction(3, _, _)).Times(1);
    EXPECT_CALL(listener, onCurrentPlayerChanged(4)).Times(1);
    game->playNextBotTurn();

    EXPECT_CALL(listener, onPlayerAction(4, _, _)).Times(1);
    EXPECT_CALL(listener, onCurrentPlayerChanged(0)).Times(1);
    game->playNextBotTurn();

    ASSERT_EQ(game->getCurrentPlayerIndex(), 0);
    EXPECT_CALL(listener, onPlayerAction(_, _, _)).Times(0);
    EXPECT_CALL(listener, onCurrentPlayerChanged(_)).Times(0);
    game->playNextBotTurn();
    EXPECT_EQ(game->getCurrentPlayerIndex(), 0);
}
