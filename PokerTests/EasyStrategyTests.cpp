#include <gtest/gtest.h>
#include <array>
#include <string>
#include <vector>

#include "Strategies/EasyStrategy.h"

namespace
{
    Card c(CardRank rank, CardSuit suit)
    {
        return Card(rank, suit);
    }

    BotDecisionContext makePreFlopContext(
        std::array<Card, 2> privateCards,
        int callAmount,
        int potSize,
        int playerChips = 1000,
        int minimumRaiseAmount = 2,
        int playersWhoCanAct = 3)
    {
        return BotDecisionContext{
            privateCards,
            {},
            GameStage::PreFlop,
            callAmount,
            minimumRaiseAmount,
            playerChips,
            potSize,
            playersWhoCanAct,
            playersWhoCanAct,
            1,
            0
        };
    }

    BotDecisionContext makePostFlopContext(
        std::array<Card, 2> privateCards,
        std::vector<Card> communityCards,
        GameStage stage,
        int callAmount,
        int potSize,
        int playerChips = 1000,
        int minimumRaiseAmount = 2,
        int playersWhoCanAct = 3)
    {
        return BotDecisionContext{
            privateCards,
            std::move(communityCards),
            stage,
            callAmount,
            minimumRaiseAmount,
            playerChips,
            potSize,
            playersWhoCanAct,
            playersWhoCanAct,
            1,
            0
        };
    }

    void expectDecision(
        const EasyStrategy& strategy,
        const BotDecisionContext& context,
        PlayerAction expectedAction,
        int expectedAmount,
        const char* caseLabel)
    {
        auto [action, amount] = strategy.decideAction(context);
        EXPECT_EQ(action, expectedAction) << "Caz: " << caseLabel;
        EXPECT_EQ(amount, expectedAmount) << "Suma gresita in caz: " << caseLabel;
    }
}


TEST(EasyStrategyPreFlopTest, WeakHand_8PercentPotOddsThreshold)
{
    EasyStrategy strategy;
    std::array<Card, 2> pair3{ c(CardRank::Three, CardSuit::Spades), c(CardRank::Three, CardSuit::Hearts) };

    expectDecision(strategy, makePreFlopContext(pair3, 8, 92), PlayerAction::Call, 0, "Pair3_8pct");
    expectDecision(strategy, makePreFlopContext(pair3, 9, 91), PlayerAction::Fold, 0, "Pair3_9pct");
}

TEST(EasyStrategyPreFlopTest, MediumHand_20PercentPotOddsThreshold)
{
    EasyStrategy strategy;
    std::array<Card, 2> pair4{ c(CardRank::Four, CardSuit::Spades), c(CardRank::Four, CardSuit::Hearts) };
    std::array<Card, 2> pair9{ c(CardRank::Nine, CardSuit::Spades), c(CardRank::Nine, CardSuit::Hearts) };

    expectDecision(strategy, makePreFlopContext(pair4, 20, 80), PlayerAction::Call, 0, "Pair4_20pct");
    expectDecision(strategy, makePreFlopContext(pair4, 21, 79), PlayerAction::Fold, 0, "Pair4_21pct");
    expectDecision(strategy, makePreFlopContext(pair9, 25, 75), PlayerAction::Fold, 0, "Pair9_25pct");

    std::array<Card, 2> sixFiveOffsuit{ c(CardRank::Six, CardSuit::Spades), c(CardRank::Five, CardSuit::Hearts) };
    std::array<Card, 2> sixFiveSuited{ c(CardRank::Six, CardSuit::Spades), c(CardRank::Five, CardSuit::Spades) };
    expectDecision(strategy, makePreFlopContext(sixFiveOffsuit, 15, 85), PlayerAction::Fold, 0, "65o_15pct");
    expectDecision(strategy, makePreFlopContext(sixFiveSuited, 15, 85), PlayerAction::Call, 0, "65s_15pct");

    std::array<Card, 2> eightFive{ c(CardRank::Eight, CardSuit::Spades), c(CardRank::Five, CardSuit::Hearts) };
    expectDecision(strategy, makePreFlopContext(eightFive, 15, 85), PlayerAction::Call, 0, "85o_15pct");
}

TEST(EasyStrategyPreFlopTest, StrongHand_35PercentPotOddsThreshold)
{
    EasyStrategy strategy;
    std::array<Card, 2> pair10{ c(CardRank::Ten, CardSuit::Spades), c(CardRank::Ten, CardSuit::Hearts) };

    expectDecision(strategy, makePreFlopContext(pair10, 35, 65), PlayerAction::Call, 0, "Pair10_35pct");
    expectDecision(strategy, makePreFlopContext(pair10, 36, 64), PlayerAction::Fold, 0, "Pair10_36pct");

    std::array<Card, 2> queenJackOffsuit{ c(CardRank::Queen, CardSuit::Spades), c(CardRank::Jack, CardSuit::Hearts) };
    std::array<Card, 2> queenJackSuited{ c(CardRank::Queen, CardSuit::Spades), c(CardRank::Jack, CardSuit::Spades) };
    std::array<Card, 2> kingQueenOffsuit{ c(CardRank::King, CardSuit::Spades), c(CardRank::Queen, CardSuit::Hearts) };
    std::array<Card, 2> kingTenOffsuit{ c(CardRank::King, CardSuit::Spades), c(CardRank::Ten, CardSuit::Hearts) };
    expectDecision(strategy, makePreFlopContext(queenJackOffsuit, 30, 70), PlayerAction::Fold, 0, "QJo_30pct");
    expectDecision(strategy, makePreFlopContext(queenJackSuited, 30, 70), PlayerAction::Call, 0, "QJs_30pct");
    expectDecision(strategy, makePreFlopContext(kingQueenOffsuit, 30, 70), PlayerAction::Call, 0, "KQo_30pct");
    expectDecision(strategy, makePreFlopContext(kingTenOffsuit, 30, 70), PlayerAction::Fold, 0, "KTo_30pct");
}

TEST(EasyStrategyPreFlopTest, RaiseThresholds_SubRaiseStrongAndPremium)
{
    EasyStrategy strategy;
    std::array<Card, 2> pairQ{ c(CardRank::Queen, CardSuit::Spades), c(CardRank::Queen, CardSuit::Hearts) };
    std::array<Card, 2> pairK{ c(CardRank::King, CardSuit::Spades), c(CardRank::King, CardSuit::Hearts) };
    std::array<Card, 2> pairA{ c(CardRank::Ace, CardSuit::Spades), c(CardRank::Ace, CardSuit::Hearts) };

    expectDecision(strategy, makePreFlopContext(pairQ, 2, 100), PlayerAction::Call, 0, "PairQ_Calls");

    expectDecision(strategy, makePreFlopContext(pairK, 2, 100), PlayerAction::Raise, 50, "PairK_Raise50pct");

    expectDecision(strategy, makePreFlopContext(pairA, 2, 100), PlayerAction::Raise, 75, "PairA_Raise75pct");

    std::array<Card, 2> aceKingSuited{ c(CardRank::Ace, CardSuit::Spades), c(CardRank::King, CardSuit::Spades) };
    expectDecision(strategy, makePreFlopContext(aceKingSuited, 2, 100), PlayerAction::Call, 0, "AKs_Calls");
}

TEST(EasyStrategyPreFlopTest, EdgeCases_MinRaiseSingleActorInsufficientChipsAndCheck)
{
    EasyStrategy strategy;
    std::array<Card, 2> pairA{ c(CardRank::Ace, CardSuit::Spades), c(CardRank::Ace, CardSuit::Hearts) };
    std::array<Card, 2> weak72{ c(CardRank::Seven, CardSuit::Spades), c(CardRank::Two, CardSuit::Diamonds) };

    expectDecision(strategy, makePreFlopContext(pairA, 2, 10, 1000, 10, 3), PlayerAction::Raise, 10, "ClampMinRaise");

    expectDecision(strategy, makePreFlopContext(pairA, 2, 100, 1000, 2, 1), PlayerAction::Call, 0, "SingleActorCall");

    expectDecision(strategy, makePreFlopContext(pairA, 2, 100, 50, 2, 3), PlayerAction::Call, 0, "InsufficientChipsCall");

    expectDecision(strategy, makePreFlopContext(pairA, 2, 100, 77, 2, 3), PlayerAction::Raise, 75, "RaiseWithExactChips");
    expectDecision(strategy, makePreFlopContext(pairA, 2, 100, 76, 2, 3), PlayerAction::Call, 0, "RaiseWithOneChipLess");

    std::array<Card, 2> pair3{ c(CardRank::Three, CardSuit::Spades), c(CardRank::Three, CardSuit::Hearts) };
    expectDecision(strategy, makePreFlopContext(pair3, 50, 50, 4, 2, 3), PlayerAction::Call, 0, "ShortStackEffectiveCall");

    expectDecision(strategy, makePreFlopContext(weak72, 0, 10), PlayerAction::Check, 0, "FreeCheck");
}


TEST(EasyStrategyPostFlopTest, HighCard_ChecksOrFoldsEvenToTinyBet)
{
    EasyStrategy strategy;
    std::array<Card, 2> priv{ c(CardRank::Ace, CardSuit::Spades), c(CardRank::King, CardSuit::Hearts) };
    std::vector<Card> flop{
        c(CardRank::Nine, CardSuit::Clubs),
        c(CardRank::Five, CardSuit::Diamonds),
        c(CardRank::Two, CardSuit::Spades)
    };

    expectDecision(strategy, makePostFlopContext(priv, flop, GameStage::Flop, 0, 20), PlayerAction::Check, 0, "HighCard_Check");
    expectDecision(strategy, makePostFlopContext(priv, flop, GameStage::Flop, 1, 100), PlayerAction::Fold, 0, "HighCard_Fold");
}

TEST(EasyStrategyPostFlopTest, OnePair_CallsUpTo8PercentPotOdds)
{
    EasyStrategy strategy;
    std::array<Card, 2> priv{ c(CardRank::Ace, CardSuit::Spades), c(CardRank::King, CardSuit::Hearts) };
    std::vector<Card> flop{
        c(CardRank::Ace, CardSuit::Clubs),
        c(CardRank::Seven, CardSuit::Diamonds),
        c(CardRank::Two, CardSuit::Spades)
    };

    expectDecision(strategy, makePostFlopContext(priv, flop, GameStage::Flop, 0, 20), PlayerAction::Check, 0, "TopPair_Check");
    expectDecision(strategy, makePostFlopContext(priv, flop, GameStage::Flop, 8, 92), PlayerAction::Call, 0, "TopPair_Call8pct");
    expectDecision(strategy, makePostFlopContext(priv, flop, GameStage::Flop, 9, 91), PlayerAction::Fold, 0, "TopPair_Fold9pct");
}

TEST(EasyStrategyPostFlopTest, ThreeOfAKind_Crosses30PercentBetThreshold)
{
    EasyStrategy strategy;

    std::array<Card, 2> lowTrips{ c(CardRank::Two, CardSuit::Spades), c(CardRank::Two, CardSuit::Hearts) };
    std::vector<Card> lowFlop{
        c(CardRank::Two, CardSuit::Clubs),
        c(CardRank::Four, CardSuit::Diamonds),
        c(CardRank::Three, CardSuit::Spades)
    };
    expectDecision(strategy, makePostFlopContext(lowTrips, lowFlop, GameStage::Flop, 0, 40), PlayerAction::Check, 0, "LowTrips_Check");

    std::array<Card, 2> highTrips{ c(CardRank::Ace, CardSuit::Spades), c(CardRank::Ace, CardSuit::Hearts) };
    std::vector<Card> highFlop{
        c(CardRank::Ace, CardSuit::Clubs),
        c(CardRank::King, CardSuit::Diamonds),
        c(CardRank::Queen, CardSuit::Spades)
    };
    expectDecision(strategy, makePostFlopContext(highTrips, highFlop, GameStage::Flop, 0, 40), PlayerAction::Bet, 20, "HighTrips_Bet");
    expectDecision(strategy, makePostFlopContext(highTrips, highFlop, GameStage::Flop, 0, 4, 1000, 10), PlayerAction::Bet, 10, "HighTrips_BetClampedToMinimum");
    expectDecision(strategy, makePostFlopContext(highTrips, highFlop, GameStage::Flop, 0, 40, 10), PlayerAction::Check, 0, "HighTrips_NotEnoughChipsToBet");

    std::array<Card, 2> midTrips{ c(CardRank::Seven, CardSuit::Spades), c(CardRank::Seven, CardSuit::Hearts) };
    std::vector<Card> midFlop{
        c(CardRank::Seven, CardSuit::Clubs),
        c(CardRank::King, CardSuit::Diamonds),
        c(CardRank::Two, CardSuit::Spades)
    };
    expectDecision(strategy, makePostFlopContext(midTrips, midFlop, GameStage::Flop, 0, 40), PlayerAction::Bet, 20, "MidTrips_Bet");
    expectDecision(strategy, makePostFlopContext(highTrips, highFlop, GameStage::Turn, 20, 80), PlayerAction::Call, 0, "HighTrips_Call20pct");
    expectDecision(strategy, makePostFlopContext(highTrips, highFlop, GameStage::Turn, 21, 79), PlayerAction::Fold, 0, "HighTrips_Fold21pct");
}

TEST(EasyStrategyPostFlopTest, StraightFlushAndRoyalFlush_Above40PercentRaiseThreshold)
{
    EasyStrategy strategy;

    std::array<Card, 2> straightPriv{ c(CardRank::Nine, CardSuit::Spades), c(CardRank::Eight, CardSuit::Hearts) };
    std::vector<Card> turnBoard{
        c(CardRank::Seven, CardSuit::Clubs),
        c(CardRank::Six, CardSuit::Diamonds),
        c(CardRank::Five, CardSuit::Spades),
        c(CardRank::Two, CardSuit::Hearts)
    };
    expectDecision(strategy, makePostFlopContext(straightPriv, turnBoard, GameStage::Turn, 0, 60), PlayerAction::Bet, 30, "Straight_Bet");
    expectDecision(strategy, makePostFlopContext(straightPriv, turnBoard, GameStage::Turn, 10, 60), PlayerAction::Raise, 30, "Straight_Raise");

    std::array<Card, 2> wheelPriv{ c(CardRank::Ace, CardSuit::Spades), c(CardRank::Two, CardSuit::Hearts) };
    std::vector<Card> wheelBoard{
        c(CardRank::Three, CardSuit::Clubs),
        c(CardRank::Four, CardSuit::Diamonds),
        c(CardRank::Five, CardSuit::Spades),
        c(CardRank::King, CardSuit::Hearts),
        c(CardRank::Nine, CardSuit::Clubs)
    };
    expectDecision(strategy, makePostFlopContext(wheelPriv, wheelBoard, GameStage::River, 10, 60), PlayerAction::Raise, 30, "Wheel_Raise");

    std::array<Card, 2> flushPriv{ c(CardRank::Ace, CardSuit::Hearts), c(CardRank::Ten, CardSuit::Hearts) };
    std::vector<Card> riverFlush{
        c(CardRank::Eight, CardSuit::Hearts),
        c(CardRank::Five, CardSuit::Hearts),
        c(CardRank::Two, CardSuit::Hearts),
        c(CardRank::King, CardSuit::Clubs),
        c(CardRank::Three, CardSuit::Diamonds)
    };
    expectDecision(strategy, makePostFlopContext(flushPriv, riverFlush, GameStage::River, 10, 60), PlayerAction::Raise, 30, "Flush_Raise");
    expectDecision(strategy, makePostFlopContext(flushPriv, riverFlush, GameStage::River, 10, 60, 40), PlayerAction::Raise, 30, "Flush_RaiseWithExactChips");
    expectDecision(strategy, makePostFlopContext(flushPriv, riverFlush, GameStage::River, 10, 60, 39), PlayerAction::Call, 0, "Flush_NotEnoughChipsToRaise_Calls");

    std::array<Card, 2> royalPriv{ c(CardRank::Ace, CardSuit::Spades), c(CardRank::King, CardSuit::Spades) };
    std::vector<Card> riverRoyal{
        c(CardRank::Queen, CardSuit::Spades),
        c(CardRank::Jack, CardSuit::Spades),
        c(CardRank::Ten, CardSuit::Spades),
        c(CardRank::Two, CardSuit::Clubs),
        c(CardRank::Three, CardSuit::Hearts)
    };
    expectDecision(strategy, makePostFlopContext(royalPriv, riverRoyal, GameStage::River, 35, 65, 1000, 2, 1), PlayerAction::Call, 0, "Royal_Call35pct");
}

TEST(EasyStrategyPostFlopTest, Showdown_ChecksWhenNoBet)
{
    EasyStrategy strategy;
    std::array<Card, 2> priv{ c(CardRank::Seven, CardSuit::Clubs), c(CardRank::Two, CardSuit::Diamonds) };
    std::vector<Card> river{
        c(CardRank::King, CardSuit::Spades),
        c(CardRank::Nine, CardSuit::Hearts),
        c(CardRank::Five, CardSuit::Clubs),
        c(CardRank::Four, CardSuit::Diamonds),
        c(CardRank::Jack, CardSuit::Spades)
    };

    expectDecision(strategy, makePostFlopContext(priv, river, GameStage::Showdown, 0, 50), PlayerAction::Check, 0, "Showdown_Check");
}
