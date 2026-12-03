#include <gtest/gtest.h>
#include <algorithm>
#include <vector>

#include "Evaluation/HandEvaluator.h"
#include "Models/PokerTable.h"

namespace
{
    int sumAllChips(const PokerTable& table)
    {
        int total = table.getPot();
        for (const Player& p : table.getPlayers())
            total += p.getChips();
        return total;
    }

    void checkAroundTable(PokerTable& table, const std::vector<int>& expectedOrder)
    {
        for (int expectedPlayer : expectedOrder)
        {
            ASSERT_EQ(table.getCurrentPlayerIndex(), expectedPlayer);
            ASSERT_TRUE(table.processAction(expectedPlayer, PlayerAction::Check, 0));
        }
    }

    void expectAllDealtCardsDistinct(const PokerTable& table)
    {
        std::vector<Card> cards = table.getCommunityCards();
        for (const Player& p : table.getPlayers())
        {
            ASSERT_TRUE(p.getPrivateCards().has_value());
            cards.push_back((*p.getPrivateCards())[0]);
            cards.push_back((*p.getPrivateCards())[1]);
        }

        for (std::size_t i = 0; i < cards.size(); ++i)
            for (std::size_t j = i + 1; j < cards.size(); ++j)
                EXPECT_NE(cards[i], cards[j]) << "carte dublata la pozitiile " << i << " si " << j;
    }

    void expectPotWentToBestHands(const PokerTable& table, int contribution)
    {
        ASSERT_TRUE(table.getShowdownResult().has_value());
        const ShowdownResult& showdown = *table.getShowdownResult();

        ASSERT_EQ(showdown.players.size(), 5u);
        ASSERT_EQ(showdown.pots.size(), 1u);
        EXPECT_EQ(showdown.pots[0].amount, 5 * contribution);

        HandResult best = showdown.players[0].handResult;
        for (const ShowdownPlayerResult& player : showdown.players)
            if (HandEvaluator::compareHands(player.handResult, best) == HandComparison::FirstWins)
                best = player.handResult;

        std::vector<int> expectedWinners;
        for (const ShowdownPlayerResult& player : showdown.players)
            if (HandEvaluator::compareHands(player.handResult, best) == HandComparison::Tie)
                expectedWinners.push_back(player.playerIndex);

        std::vector<int> actualWinners = showdown.pots[0].winners;
        std::sort(actualWinners.begin(), actualWinners.end());
        std::sort(expectedWinners.begin(), expectedWinners.end());
        EXPECT_EQ(actualWinners, expectedWinners);

        for (int i = 0; i < 5; ++i)
        {
            bool isWinner = std::find(expectedWinners.begin(), expectedWinners.end(), i) != expectedWinners.end();
            if (!isWinner)
                EXPECT_EQ(table.getPlayers()[i].getChips(), 1000 - contribution) << "jucator " << i;
            else
                EXPECT_GT(table.getPlayers()[i].getChips(), 1000 - contribution) << "jucator " << i;
        }
    }
}


TEST(PokerTableTest, InitialHandSetup_BlindsPositionsAndPot)
{
    PokerTable table("Hero", BotDifficulty::Easy);
    table.startHand();

    EXPECT_EQ(table.getCurrentStage(), GameStage::PreFlop);
    EXPECT_EQ(table.getDealerIndex(), 0);
    EXPECT_EQ(table.getSmallBlindPlayerIndex(), 1);
    EXPECT_EQ(table.getBigBlindPlayerIndex(), 2);
    EXPECT_EQ(table.getCurrentPlayerIndex(), 3);

    EXPECT_EQ(table.getPot(), 3);
    EXPECT_EQ(table.getCurrentBet(), 2);
    EXPECT_EQ(table.getMinimumRaiseAmount(), 2);
    EXPECT_TRUE(table.getCommunityCards().empty());
    EXPECT_FALSE(table.getShowdownResult().has_value());
    EXPECT_FALSE(table.isGameOver());

    const auto& players = table.getPlayers();
    EXPECT_EQ(players[0].getChips(), 1000);
    EXPECT_EQ(players[1].getChips(), 999);
    EXPECT_EQ(players[2].getChips(), 998);
    EXPECT_EQ(players[3].getChips(), 1000);
    EXPECT_EQ(players[4].getChips(), 1000);

    for (int i = 0; i < 5; ++i)
    {
        EXPECT_TRUE(players[i].getPrivateCards().has_value());
        EXPECT_EQ(players[i].getStatus(), PlayerStatus::Active);
    }
}


TEST(PokerTableTest, FoldWin_ExactChipsAndDealerRotation)
{
    PokerTable table("Hero", BotDifficulty::Easy);
    table.startHand();

    EXPECT_TRUE(table.processAction(3, PlayerAction::Fold, 0));
    EXPECT_TRUE(table.processAction(4, PlayerAction::Fold, 0));
    EXPECT_TRUE(table.processAction(0, PlayerAction::Fold, 0));
    EXPECT_TRUE(table.processAction(1, PlayerAction::Fold, 0));

    EXPECT_EQ(table.getPot(), 0);
    EXPECT_FALSE(table.getShowdownResult().has_value());
    EXPECT_EQ(table.getDealerIndex(), 1);

    const auto& players = table.getPlayers();
    EXPECT_EQ(players[0].getChips(), 1000);
    EXPECT_EQ(players[1].getChips(), 999);
    EXPECT_EQ(players[2].getChips(), 1001);
    EXPECT_EQ(players[3].getChips(), 1000);
    EXPECT_EQ(players[4].getChips(), 1000);
    EXPECT_EQ(sumAllChips(table), 5000);
}


TEST(PokerTableTest, ActionValidation_RejectsIllegalMoves)
{
    PokerTable table("Hero", BotDifficulty::Easy);
    table.startHand();

    EXPECT_FALSE(table.processAction(-1, PlayerAction::Fold, 0));
    EXPECT_FALSE(table.processAction(5, PlayerAction::Fold, 0));
    EXPECT_FALSE(table.processAction(0, PlayerAction::Call, 0));

    EXPECT_FALSE(table.processAction(3, PlayerAction::Check, 0));

    EXPECT_FALSE(table.processAction(3, PlayerAction::Bet, 4));

    EXPECT_FALSE(table.processAction(3, PlayerAction::Raise, 1));

    EXPECT_FALSE(table.processAction(3, PlayerAction::Raise, 999));

    EXPECT_TRUE(table.processAction(3, PlayerAction::Call, 0));
    EXPECT_EQ(table.getPlayers()[3].getChips(), 998);
    EXPECT_EQ(table.getCurrentPlayerIndex(), 4);

    EXPECT_TRUE(table.processAction(4, PlayerAction::Raise, 4));
    EXPECT_EQ(table.getCurrentBet(), 6);
    EXPECT_EQ(table.getMinimumRaiseAmount(), 4);
    EXPECT_EQ(table.getPlayers()[4].getChips(), 994);

    EXPECT_FALSE(table.processAction(0, PlayerAction::Raise, 3));

    EXPECT_TRUE(table.processAction(0, PlayerAction::Call, 0));
    EXPECT_TRUE(table.processAction(1, PlayerAction::Call, 0));
    EXPECT_TRUE(table.processAction(2, PlayerAction::Call, 0));

    ASSERT_EQ(table.getCurrentStage(), GameStage::PreFlop);
    EXPECT_EQ(table.getCurrentPlayerIndex(), 3);
    EXPECT_TRUE(table.processAction(3, PlayerAction::Call, 0));

    ASSERT_EQ(table.getCurrentStage(), GameStage::Flop);
    EXPECT_EQ(table.getCurrentBet(), 0);
    EXPECT_EQ(table.getCurrentPlayerIndex(), 1);

    EXPECT_FALSE(table.processAction(1, PlayerAction::Call, 0));
    EXPECT_FALSE(table.processAction(1, PlayerAction::Raise, 2));
    EXPECT_FALSE(table.processAction(1, PlayerAction::Bet, 1));
    EXPECT_FALSE(table.processAction(1, PlayerAction::Bet, 995));

    EXPECT_TRUE(table.processAction(1, PlayerAction::Bet, 10));
    EXPECT_EQ(table.getCurrentBet(), 10);
    EXPECT_EQ(table.getMinimumRaiseAmount(), 10);
    EXPECT_EQ(table.getPlayers()[1].getChips(), 984);
}


TEST(PokerTableTest, PreFlopBigBlindOption_AllowsCheckOrRaise)
{
    PokerTable checkTable("Hero", BotDifficulty::Easy);
    checkTable.startHand();

    EXPECT_TRUE(checkTable.processAction(3, PlayerAction::Call, 0));
    EXPECT_TRUE(checkTable.processAction(4, PlayerAction::Call, 0));
    EXPECT_TRUE(checkTable.processAction(0, PlayerAction::Call, 0));
    EXPECT_TRUE(checkTable.processAction(1, PlayerAction::Call, 0));

    EXPECT_EQ(checkTable.getCurrentStage(), GameStage::PreFlop);
    EXPECT_EQ(checkTable.getCurrentPlayerIndex(), 2);

    EXPECT_TRUE(checkTable.processAction(2, PlayerAction::Check, 0));
    EXPECT_EQ(checkTable.getCurrentStage(), GameStage::Flop);
    EXPECT_EQ(checkTable.getCommunityCards().size(), 3u);

    PokerTable raiseTable("Hero", BotDifficulty::Easy);
    raiseTable.startHand();

    EXPECT_TRUE(raiseTable.processAction(3, PlayerAction::Call, 0));
    EXPECT_TRUE(raiseTable.processAction(4, PlayerAction::Call, 0));
    EXPECT_TRUE(raiseTable.processAction(0, PlayerAction::Call, 0));
    EXPECT_TRUE(raiseTable.processAction(1, PlayerAction::Call, 0));
    ASSERT_EQ(raiseTable.getCurrentPlayerIndex(), 2);

    EXPECT_TRUE(raiseTable.processAction(2, PlayerAction::Raise, 2));

    EXPECT_EQ(raiseTable.getCurrentStage(), GameStage::PreFlop);
    EXPECT_EQ(raiseTable.getCurrentBet(), 4);
    EXPECT_EQ(raiseTable.getPlayers()[2].getChips(), 996);
    EXPECT_EQ(raiseTable.getCurrentPlayerIndex(), 3);
}


TEST(PokerTableTest, FullStageProgression_FlopTurnRiverShowdown)
{
    PokerTable table("Hero", BotDifficulty::Easy);
    table.startHand();

    EXPECT_TRUE(table.processAction(3, PlayerAction::Call, 0));
    EXPECT_TRUE(table.processAction(4, PlayerAction::Call, 0));
    EXPECT_TRUE(table.processAction(0, PlayerAction::Call, 0));
    EXPECT_TRUE(table.processAction(1, PlayerAction::Call, 0));
    EXPECT_TRUE(table.processAction(2, PlayerAction::Check, 0));

    ASSERT_EQ(table.getCurrentStage(), GameStage::Flop);
    EXPECT_EQ(table.getCommunityCards().size(), 3u);
    EXPECT_EQ(table.getPot(), 10);
    checkAroundTable(table, { 1, 2, 3, 4, 0 });

    ASSERT_EQ(table.getCurrentStage(), GameStage::Turn);
    EXPECT_EQ(table.getCommunityCards().size(), 4u);
    checkAroundTable(table, { 1, 2, 3, 4, 0 });

    ASSERT_EQ(table.getCurrentStage(), GameStage::River);
    EXPECT_EQ(table.getCommunityCards().size(), 5u);
    checkAroundTable(table, { 1, 2, 3, 4, 0 });

    EXPECT_EQ(table.getCurrentStage(), GameStage::Showdown);
    EXPECT_EQ(table.getCommunityCards().size(), 5u);
    EXPECT_EQ(table.getPot(), 0);
    EXPECT_EQ(table.getDealerIndex(), 1);
    EXPECT_EQ(sumAllChips(table), 5000);

    expectAllDealtCardsDistinct(table);
    expectPotWentToBestHands(table, 2);
}


TEST(PokerTableTest, AllInByAllPlayers_AutoAdvancesDirectlyToShowdown)
{
    PokerTable table("Hero", BotDifficulty::Easy);
    table.startHand();

    EXPECT_TRUE(table.processAction(3, PlayerAction::AllIn, 0));
    EXPECT_TRUE(table.processAction(4, PlayerAction::AllIn, 0));
    EXPECT_TRUE(table.processAction(0, PlayerAction::AllIn, 0));
    EXPECT_TRUE(table.processAction(1, PlayerAction::AllIn, 0));
    EXPECT_TRUE(table.processAction(2, PlayerAction::AllIn, 0));

    EXPECT_EQ(table.getCurrentStage(), GameStage::Showdown);
    EXPECT_EQ(table.getCommunityCards().size(), 5u);
    EXPECT_EQ(table.getPot(), 0);
    EXPECT_EQ(sumAllChips(table), 5000);

    expectAllDealtCardsDistinct(table);
    expectPotWentToBestHands(table, 1000);

    int playersWithChips = 0;
    for (const Player& p : table.getPlayers())
        if (p.getChips() > 0)
            ++playersWithChips;
    EXPECT_EQ(table.isGameOver(), table.getPlayers()[0].getChips() == 0 || playersWithChips < 2);
}


TEST(PokerTableTest, SecondHand_RotatesDealerAndBlinds)
{
    PokerTable table("Hero", BotDifficulty::Easy);
    table.startHand();

    EXPECT_TRUE(table.processAction(3, PlayerAction::Fold, 0));
    EXPECT_TRUE(table.processAction(4, PlayerAction::Fold, 0));
    EXPECT_TRUE(table.processAction(0, PlayerAction::Fold, 0));
    EXPECT_TRUE(table.processAction(1, PlayerAction::Fold, 0));
    ASSERT_EQ(table.getDealerIndex(), 1);

    table.startHand();

    EXPECT_EQ(table.getCurrentStage(), GameStage::PreFlop);
    EXPECT_EQ(table.getDealerIndex(), 1);
    EXPECT_EQ(table.getSmallBlindPlayerIndex(), 2);
    EXPECT_EQ(table.getBigBlindPlayerIndex(), 3);
    EXPECT_EQ(table.getCurrentPlayerIndex(), 4);
    EXPECT_FALSE(table.getShowdownResult().has_value());
}
