#include <gtest/gtest.h>
#include <array>
#include <vector>
#include <stdexcept>

#include "Evaluation/HandEvaluator.h"

namespace
{
    Card c(CardRank rank, CardSuit suit)
    {
        return Card(rank, suit);
    }
}


TEST(HandEvaluatorRanksTest, HighCard)
{
    std::array<Card, 2> priv{ c(CardRank::Ace, CardSuit::Spades), c(CardRank::Nine, CardSuit::Hearts) };
    std::vector<Card> comm{
        c(CardRank::King, CardSuit::Clubs),
        c(CardRank::Seven, CardSuit::Diamonds),
        c(CardRank::Five, CardSuit::Spades),
        c(CardRank::Three, CardSuit::Hearts),
        c(CardRank::Two, CardSuit::Clubs)
    };

    HandResult res = HandEvaluator::evaluateHand(priv, comm);
    EXPECT_EQ(res.rank, HandRank::HighCard);
    ASSERT_EQ(res.tieBreakers.size(), 5u);
    EXPECT_EQ(res.tieBreakers[0], CardRank::Ace);
    EXPECT_EQ(res.tieBreakers[1], CardRank::King);
    EXPECT_EQ(res.tieBreakers[2], CardRank::Nine);
    EXPECT_EQ(res.tieBreakers[3], CardRank::Seven);
    EXPECT_EQ(res.tieBreakers[4], CardRank::Five);
}

TEST(HandEvaluatorRanksTest, OnePair)
{
    std::array<Card, 2> priv{ c(CardRank::Queen, CardSuit::Spades), c(CardRank::Queen, CardSuit::Hearts) };
    std::vector<Card> comm{
        c(CardRank::Ace, CardSuit::Clubs),
        c(CardRank::Ten, CardSuit::Diamonds),
        c(CardRank::Six, CardSuit::Spades),
        c(CardRank::Four, CardSuit::Hearts),
        c(CardRank::Two, CardSuit::Clubs)
    };

    HandResult res = HandEvaluator::evaluateHand(priv, comm);
    EXPECT_EQ(res.rank, HandRank::OnePair);
    ASSERT_EQ(res.tieBreakers.size(), 4u);
    EXPECT_EQ(res.tieBreakers[0], CardRank::Queen);
    EXPECT_EQ(res.tieBreakers[1], CardRank::Ace);
    EXPECT_EQ(res.tieBreakers[2], CardRank::Ten);
    EXPECT_EQ(res.tieBreakers[3], CardRank::Six);
}

TEST(HandEvaluatorRanksTest, TwoPair)
{
    std::array<Card, 2> priv{ c(CardRank::Jack, CardSuit::Spades), c(CardRank::Eight, CardSuit::Hearts) };
    std::vector<Card> comm{
        c(CardRank::Jack, CardSuit::Clubs),
        c(CardRank::Eight, CardSuit::Diamonds),
        c(CardRank::Four, CardSuit::Spades),
        c(CardRank::Three, CardSuit::Hearts),
        c(CardRank::Two, CardSuit::Clubs)
    };

    HandResult res = HandEvaluator::evaluateHand(priv, comm);
    EXPECT_EQ(res.rank, HandRank::TwoPair);
    ASSERT_EQ(res.tieBreakers.size(), 3u);
    EXPECT_EQ(res.tieBreakers[0], CardRank::Jack);
    EXPECT_EQ(res.tieBreakers[1], CardRank::Eight);
    EXPECT_EQ(res.tieBreakers[2], CardRank::Four); // kicker mai mic decat ambele perechi
}

TEST(HandEvaluatorRanksTest, ThreeOfAKind)
{
    std::array<Card, 2> priv{ c(CardRank::Seven, CardSuit::Spades), c(CardRank::Seven, CardSuit::Hearts) };
    std::vector<Card> comm{
        c(CardRank::Seven, CardSuit::Clubs),
        c(CardRank::Ace, CardSuit::Diamonds),
        c(CardRank::Jack, CardSuit::Spades),
        c(CardRank::Four, CardSuit::Hearts),
        c(CardRank::Two, CardSuit::Clubs)
    };

    HandResult res = HandEvaluator::evaluateHand(priv, comm);
    EXPECT_EQ(res.rank, HandRank::ThreeOfAKind);
    ASSERT_EQ(res.tieBreakers.size(), 3u);
    EXPECT_EQ(res.tieBreakers[0], CardRank::Seven);
    EXPECT_EQ(res.tieBreakers[1], CardRank::Ace);
    EXPECT_EQ(res.tieBreakers[2], CardRank::Jack);
}

TEST(HandEvaluatorRanksTest, StraightStandard)
{
    std::array<Card, 2> priv{ c(CardRank::Nine, CardSuit::Spades), c(CardRank::Eight, CardSuit::Hearts) };
    std::vector<Card> comm{
        c(CardRank::Seven, CardSuit::Clubs),
        c(CardRank::Six, CardSuit::Diamonds),
        c(CardRank::Five, CardSuit::Spades),
        c(CardRank::King, CardSuit::Hearts),
        c(CardRank::Two, CardSuit::Clubs)
    };

    HandResult res = HandEvaluator::evaluateHand(priv, comm);
    EXPECT_EQ(res.rank, HandRank::Straight);
    ASSERT_EQ(res.tieBreakers.size(), 1u);
    EXPECT_EQ(res.tieBreakers[0], CardRank::Nine);
}

TEST(HandEvaluatorRanksTest, StraightWheelAceLow)
{
    std::array<Card, 2> priv{ c(CardRank::Ace, CardSuit::Spades), c(CardRank::Two, CardSuit::Hearts) };
    std::vector<Card> comm{
        c(CardRank::Three, CardSuit::Clubs),
        c(CardRank::Four, CardSuit::Diamonds),
        c(CardRank::Five, CardSuit::Spades),
        c(CardRank::King, CardSuit::Hearts),
        c(CardRank::Nine, CardSuit::Clubs)
    };

    HandResult res = HandEvaluator::evaluateHand(priv, comm);
    EXPECT_EQ(res.rank, HandRank::Straight);
    ASSERT_EQ(res.tieBreakers.size(), 1u);
    EXPECT_EQ(res.tieBreakers[0], CardRank::Five);
}

TEST(HandEvaluatorRanksTest, Flush)
{
    std::array<Card, 2> priv{ c(CardRank::Ace, CardSuit::Hearts), c(CardRank::Ten, CardSuit::Hearts) };
    std::vector<Card> comm{
        c(CardRank::Eight, CardSuit::Hearts),
        c(CardRank::Five, CardSuit::Hearts),
        c(CardRank::Two, CardSuit::Hearts),
        c(CardRank::King, CardSuit::Clubs),
        c(CardRank::Queen, CardSuit::Diamonds)
    };

    HandResult res = HandEvaluator::evaluateHand(priv, comm);
    EXPECT_EQ(res.rank, HandRank::Flush);
    ASSERT_EQ(res.tieBreakers.size(), 5u);
    EXPECT_EQ(res.tieBreakers[0], CardRank::Ace);
    EXPECT_EQ(res.tieBreakers[4], CardRank::Two);
}

TEST(HandEvaluatorRanksTest, FullHouse)
{
    std::array<Card, 2> priv{ c(CardRank::King, CardSuit::Spades), c(CardRank::King, CardSuit::Hearts) };
    std::vector<Card> comm{
        c(CardRank::King, CardSuit::Clubs),
        c(CardRank::Four, CardSuit::Diamonds),
        c(CardRank::Four, CardSuit::Spades),
        c(CardRank::Ace, CardSuit::Hearts),
        c(CardRank::Two, CardSuit::Clubs)
    };

    HandResult res = HandEvaluator::evaluateHand(priv, comm);
    EXPECT_EQ(res.rank, HandRank::FullHouse);
    ASSERT_EQ(res.tieBreakers.size(), 2u);
    EXPECT_EQ(res.tieBreakers[0], CardRank::King);
    EXPECT_EQ(res.tieBreakers[1], CardRank::Four);
}

TEST(HandEvaluatorRanksTest, FourOfAKind)
{
    std::array<Card, 2> priv{ c(CardRank::Ten, CardSuit::Spades), c(CardRank::Ten, CardSuit::Hearts) };
    std::vector<Card> comm{
        c(CardRank::Ten, CardSuit::Clubs),
        c(CardRank::Ten, CardSuit::Diamonds),
        c(CardRank::Ace, CardSuit::Spades),
        c(CardRank::King, CardSuit::Hearts),
        c(CardRank::Two, CardSuit::Clubs)
    };

    HandResult res = HandEvaluator::evaluateHand(priv, comm);
    EXPECT_EQ(res.rank, HandRank::FourOfAKind);
    ASSERT_EQ(res.tieBreakers.size(), 2u);
    EXPECT_EQ(res.tieBreakers[0], CardRank::Ten);
    EXPECT_EQ(res.tieBreakers[1], CardRank::Ace);
}

TEST(HandEvaluatorRanksTest, WheelStraightFlush)
{
    std::array<Card, 2> priv{ c(CardRank::Ace, CardSuit::Clubs), c(CardRank::Two, CardSuit::Clubs) };
    std::vector<Card> comm{
        c(CardRank::Three, CardSuit::Clubs),
        c(CardRank::Four, CardSuit::Clubs),
        c(CardRank::Five, CardSuit::Clubs),
        c(CardRank::King, CardSuit::Hearts),
        c(CardRank::Queen, CardSuit::Diamonds)
    };

    HandResult res = HandEvaluator::evaluateHand(priv, comm);
    EXPECT_EQ(res.rank, HandRank::StraightFlush);
    ASSERT_EQ(res.tieBreakers.size(), 1u);
    EXPECT_EQ(res.tieBreakers[0], CardRank::Five);
}

TEST(HandEvaluatorRanksTest, RoyalFlush)
{
    std::array<Card, 2> priv{ c(CardRank::Ace, CardSuit::Diamonds), c(CardRank::King, CardSuit::Diamonds) };
    std::vector<Card> comm{
        c(CardRank::Queen, CardSuit::Diamonds),
        c(CardRank::Jack, CardSuit::Diamonds),
        c(CardRank::Ten, CardSuit::Diamonds),
        c(CardRank::Two, CardSuit::Clubs),
        c(CardRank::Three, CardSuit::Hearts)
    };

    HandResult res = HandEvaluator::evaluateHand(priv, comm);
    EXPECT_EQ(res.rank, HandRank::RoyalFlush);
    EXPECT_TRUE(res.tieBreakers.empty());
}


TEST(HandEvaluatorBestFiveTest, PicksHigherStraightOverWheelWhenSixCardsFormStraight)
{
    std::array<Card, 2> priv{ c(CardRank::Six, CardSuit::Spades), c(CardRank::Two, CardSuit::Hearts) };
    std::vector<Card> comm{
        c(CardRank::Three, CardSuit::Clubs),
        c(CardRank::Four, CardSuit::Diamonds),
        c(CardRank::Five, CardSuit::Spades),
        c(CardRank::Ace, CardSuit::Hearts),
        c(CardRank::King, CardSuit::Clubs)
    };

    HandResult res = HandEvaluator::evaluateHand(priv, comm);
    EXPECT_EQ(res.rank, HandRank::Straight);
    ASSERT_EQ(res.tieBreakers.size(), 1u);
    EXPECT_EQ(res.tieBreakers[0], CardRank::Six);
}

TEST(HandEvaluatorBestFiveTest, PicksHighestFlushCardsWhenSixCardsOfSameSuit)
{
    std::array<Card, 2> priv{ c(CardRank::Ace, CardSuit::Spades), c(CardRank::Three, CardSuit::Spades) };
    std::vector<Card> comm{
        c(CardRank::King, CardSuit::Spades),
        c(CardRank::Queen, CardSuit::Spades),
        c(CardRank::Nine, CardSuit::Spades),
        c(CardRank::Four, CardSuit::Spades),
        c(CardRank::Two, CardSuit::Hearts)
    };

    HandResult res = HandEvaluator::evaluateHand(priv, comm);
    EXPECT_EQ(res.rank, HandRank::Flush);
    ASSERT_EQ(res.tieBreakers.size(), 5u);
    EXPECT_EQ(res.tieBreakers[0], CardRank::Ace);
    EXPECT_EQ(res.tieBreakers[1], CardRank::King);
    EXPECT_EQ(res.tieBreakers[2], CardRank::Queen);
    EXPECT_EQ(res.tieBreakers[3], CardRank::Nine);
    EXPECT_EQ(res.tieBreakers[4], CardRank::Four);
}


TEST(HandEvaluatorCompareTest, HigherRankWins)
{
    HandResult flush{ HandRank::Flush,{ CardRank::Ace, CardRank::Ten, CardRank::Eight, CardRank::Five, CardRank::Two } };
    HandResult straight{ HandRank::Straight,{ CardRank::Ace } };

    EXPECT_EQ(HandEvaluator::compareHands(flush, straight), HandComparison::FirstWins);
    EXPECT_EQ(HandEvaluator::compareHands(straight, flush), HandComparison::SecondWins);
}

TEST(HandEvaluatorCompareTest, SameRankDecidedByKicker)
{
    std::vector<Card> comm{
        c(CardRank::King, CardSuit::Clubs),
        c(CardRank::Nine, CardSuit::Diamonds),
        c(CardRank::Five, CardSuit::Spades),
        c(CardRank::Three, CardSuit::Hearts),
        c(CardRank::Two, CardSuit::Clubs)
    };

    HandResult aceKicker = HandEvaluator::evaluateHand(
        { c(CardRank::King, CardSuit::Spades), c(CardRank::Ace, CardSuit::Hearts) }, comm);
    HandResult queenKicker = HandEvaluator::evaluateHand(
        { c(CardRank::King, CardSuit::Hearts), c(CardRank::Queen, CardSuit::Spades) }, comm);

    EXPECT_EQ(HandEvaluator::compareHands(aceKicker, queenKicker), HandComparison::FirstWins);
    EXPECT_EQ(HandEvaluator::compareHands(queenKicker, aceKicker), HandComparison::SecondWins);
}

TEST(HandEvaluatorCompareTest, ExactTieWhenBoardPlays)
{
    std::vector<Card> comm{
        c(CardRank::Ace, CardSuit::Spades),
        c(CardRank::King, CardSuit::Spades),
        c(CardRank::Queen, CardSuit::Spades),
        c(CardRank::Jack, CardSuit::Spades),
        c(CardRank::Ten, CardSuit::Spades)
    };

    HandResult p1 = HandEvaluator::evaluateHand(
        { c(CardRank::Two, CardSuit::Hearts), c(CardRank::Three, CardSuit::Hearts) }, comm);
    HandResult p2 = HandEvaluator::evaluateHand(
        { c(CardRank::Four, CardSuit::Clubs), c(CardRank::Five, CardSuit::Clubs) }, comm);

    EXPECT_EQ(HandEvaluator::compareHands(p1, p2), HandComparison::Tie);
}


TEST(HandEvaluatorCurrentHandTest, WorksWithThreeFourAndFiveCommunityCards)
{
    std::array<Card, 2> priv{ c(CardRank::Ace, CardSuit::Spades), c(CardRank::Ace, CardSuit::Hearts) };

    std::vector<Card> flop{
        c(CardRank::King, CardSuit::Clubs),
        c(CardRank::Seven, CardSuit::Diamonds),
        c(CardRank::Two, CardSuit::Spades)
    };
    EXPECT_EQ(HandEvaluator::evaluateCurrentHand(priv, flop).rank, HandRank::OnePair);

    std::vector<Card> turn = flop;
    turn.push_back(c(CardRank::Ace, CardSuit::Clubs));
    EXPECT_EQ(HandEvaluator::evaluateCurrentHand(priv, turn).rank, HandRank::ThreeOfAKind);

    std::vector<Card> river = turn;
    river.push_back(c(CardRank::King, CardSuit::Hearts));
    EXPECT_EQ(HandEvaluator::evaluateCurrentHand(priv, river).rank, HandRank::FullHouse);
}


TEST(HandEvaluatorExceptionsTest, ThrowsWhenCommunityCardsCountIsInvalid)
{
    std::array<Card, 2> priv{ c(CardRank::Ace, CardSuit::Spades), c(CardRank::King, CardSuit::Spades) };
    std::vector<Card> fourCards{
        c(CardRank::Ten, CardSuit::Clubs),
        c(CardRank::Nine, CardSuit::Diamonds),
        c(CardRank::Eight, CardSuit::Spades),
        c(CardRank::Seven, CardSuit::Hearts)
    };
    std::vector<Card> twoCards{
        c(CardRank::Ten, CardSuit::Clubs),
        c(CardRank::Nine, CardSuit::Diamonds)
    };
    std::vector<Card> sixCards = fourCards;
    sixCards.push_back(c(CardRank::Six, CardSuit::Clubs));
    sixCards.push_back(c(CardRank::Five, CardSuit::Diamonds));

    EXPECT_THROW(HandEvaluator::evaluateHand(priv, fourCards), std::invalid_argument);
    EXPECT_THROW(HandEvaluator::evaluateHand(priv, sixCards), std::invalid_argument);

    EXPECT_THROW(HandEvaluator::evaluateCurrentHand(priv, twoCards), std::invalid_argument);
    EXPECT_THROW(HandEvaluator::evaluateCurrentHand(priv, sixCards), std::invalid_argument);
}

TEST(HandEvaluatorExceptionsTest, CompareHandsThrowsWhenTieBreakersSizesDiffer)
{
    HandResult first{ HandRank::OnePair,{ CardRank::Ace, CardRank::King } };
    HandResult second{ HandRank::OnePair,{ CardRank::Ace } };

    EXPECT_THROW(HandEvaluator::compareHands(first, second), std::invalid_argument);
}
