#include "HandEvaluator.h"

#include <algorithm>
#include <cstddef>
#include <optional>
#include <stdexcept>
#include <unordered_map>
#include <utility>

using HandEvaluatorConstants::TOTAL_CARDS;
using HandEvaluatorConstants::CARDS_PER_HAND;
using HandEvaluatorConstants::TOTAL_COMBINATIONS;

HandResult HandEvaluator::evaluateHand(
	const std::array<Card, 2>& privateCards, 
	const std::vector<Card>& communityCards
)
{
	if (communityCards.size() != 5)
		throw std::invalid_argument("HandEvaluator requires exactly 5 community cards.");

	std::vector<std::array<Card, CARDS_PER_HAND>> allCombinations =
		generateCombinations(privateCards, communityCards);

	HandResult bestHand = evaluateFiveCards(allCombinations[0]);

	for (std::size_t i = 1; i < allCombinations.size(); i++)
	{
		HandResult currentHand = evaluateFiveCards(allCombinations[i]);
		HandComparison comparison = compareHands(currentHand, bestHand);
		if (comparison == HandComparison::FirstWins)
		{
			bestHand = currentHand;
		}
	}

	return bestHand;
}

std::vector<std::array<Card, CARDS_PER_HAND>> HandEvaluator::generateCombinations(
	const std::array<Card, 2>& privateCards,
	const std::vector<Card>& communityCards
)
{
	std::vector<Card> allCards;
	allCards.reserve(TOTAL_CARDS);

	allCards.push_back(privateCards[0]);
	allCards.push_back(privateCards[1]);

	for (const Card& card : communityCards)
		allCards.push_back(card);

	std::vector<std::array<Card, CARDS_PER_HAND>> combinations;
	combinations.reserve(TOTAL_COMBINATIONS);

	for (int firstIndex = 0; firstIndex < TOTAL_CARDS - 4; firstIndex++)
		for (int secondIndex = firstIndex + 1; secondIndex < TOTAL_CARDS - 3; secondIndex++)
			for (int thirdIndex = secondIndex + 1; thirdIndex < TOTAL_CARDS - 2; thirdIndex++)
				for (int fourthIndex = thirdIndex + 1; fourthIndex < TOTAL_CARDS - 1; fourthIndex++)
					for (int fifthIndex = fourthIndex + 1; fifthIndex < TOTAL_CARDS; fifthIndex++)
					{
						std::array<Card, CARDS_PER_HAND> combination{
							allCards[firstIndex],
							allCards[secondIndex],
							allCards[thirdIndex],
							allCards[fourthIndex],
							allCards[fifthIndex]
						};

						combinations.push_back(combination);
					}

	return combinations;
}

HandResult HandEvaluator::evaluateFiveCards(const std::array<Card, CARDS_PER_HAND>& cards)
{
	std::array<Card, CARDS_PER_HAND> sortedCards = cards;

	auto comparator = [](const Card& first, const Card& second)
		{
			return first.getRank() > second.getRank();
		};

	std::sort(sortedCards.begin(), sortedCards.end(), comparator);

	bool flush = isFlush(sortedCards);
	bool straight = isStraight(sortedCards);

	std::unordered_map<CardRank, int> rankCounts;

	for (const Card& card : sortedCards)
		rankCounts[card.getRank()]++;

	if (flush && straight &&
		sortedCards[0].getRank() == CardRank::Ace &&
		sortedCards[1].getRank() == CardRank::King &&
		sortedCards[2].getRank() == CardRank::Queen &&
		sortedCards[3].getRank() == CardRank::Jack &&
		sortedCards[4].getRank() == CardRank::Ten)
	{
		return
		{
			HandRank::RoyalFlush,
			{}
		};
	}

	else if (flush && straight)
	{
		return
		{
			HandRank::StraightFlush,
			getTieBreakers(cards, HandRank::StraightFlush)
		};
	}

	int fourOfAKindCount = 0;
	int threeOfAKindCount = 0;
	int pairCount = 0;

	for (const auto& [rank, count] : rankCounts)
	{
		if (count == 4)
			fourOfAKindCount++;
		else if (count == 3)
			threeOfAKindCount++;
		else if (count == 2)
			pairCount++;
	}

	if (fourOfAKindCount == 1)
	{
		return
		{
			HandRank::FourOfAKind,
			getTieBreakers(cards, HandRank::FourOfAKind)
		};
	}

	if (threeOfAKindCount == 1 && pairCount == 1)
	{
		return
		{
			HandRank::FullHouse,
			getTieBreakers(cards, HandRank::FullHouse)
		};
	}

	if (flush)
	{
		return
		{
			HandRank::Flush,
			getTieBreakers(cards, HandRank::Flush)
		};
	}

	if (straight)
	{
		return
		{
			HandRank::Straight,
			getTieBreakers(cards, HandRank::Straight)
		};
	}

	if (threeOfAKindCount == 1)
	{
		return
		{
			HandRank::ThreeOfAKind,
			getTieBreakers(cards, HandRank::ThreeOfAKind)
		};
	}

	if (pairCount == 2)
	{
		return
		{
			HandRank::TwoPair,
			getTieBreakers(cards, HandRank::TwoPair)
		};
	}

	if (pairCount == 1)
	{
		return
		{
			HandRank::OnePair,
			getTieBreakers(cards, HandRank::OnePair)
		};
	}

	return
	{
		HandRank::HighCard,
		getTieBreakers(cards, HandRank::HighCard)
	};
}

HandComparison HandEvaluator::compareHands(const HandResult& first, const HandResult& second)
{
	if (first.rank > second.rank)
		return HandComparison::FirstWins;
	else if (first.rank < second.rank)
		return HandComparison::SecondWins;
	else
	{
		if (first.tieBreakers.size() != second.tieBreakers.size())
			throw std::invalid_argument("HandResult tieBreakers have different sizes.");

		for (std::size_t i = 0; i < first.tieBreakers.size(); i++)
		{
			if (first.tieBreakers[i] > second.tieBreakers[i])
				return HandComparison::FirstWins;
			else if (first.tieBreakers[i] < second.tieBreakers[i])
				return HandComparison::SecondWins;
		}
		return HandComparison::Tie;
	}
}

bool HandEvaluator::isFlush(const std::array<Card, CARDS_PER_HAND>& cards)
{
	const CardSuit firstCardSuit = cards[0].getSuit();

	for (int i = 1; i < CARDS_PER_HAND; i++)
	{
		if (cards[i].getSuit() != firstCardSuit)
			return false;
	}
	return true;
}

bool HandEvaluator::isStraight(const std::array<Card, CARDS_PER_HAND>& cards)
{
	bool isNormalStraight = true;

	auto comparator = [](const Card& first, const Card& second)
		{
			return first.getRank() < second.getRank();
		};

	std::array<Card, CARDS_PER_HAND> sortedCards = cards;
	std::sort(sortedCards.begin(), sortedCards.end(), comparator);

	for (int i = 0; i < CARDS_PER_HAND - 1; i++)
	{
		if (static_cast<int>(sortedCards[i + 1].getRank()) -
			static_cast<int>(sortedCards[i].getRank()) != 1)
		{
			isNormalStraight = false;
			break;
		}
	}

	if (isNormalStraight)
		return true;
	else
	{
		bool isAceLowStraight = sortedCards[0].getRank() == CardRank::Two &&
			sortedCards[1].getRank() == CardRank::Three &&
			sortedCards[2].getRank() == CardRank::Four &&
			sortedCards[3].getRank() == CardRank::Five &&
			sortedCards[4].getRank() == CardRank::Ace;
		return isAceLowStraight;
	}
}

std::vector<CardRank> HandEvaluator::getTieBreakers(
	const std::array<Card, CARDS_PER_HAND>& cards,
	HandRank rank
)
{
	std::vector<CardRank> tieBreakers;
	tieBreakers.reserve(CARDS_PER_HAND);

	std::array<Card, CARDS_PER_HAND> sortedCards = cards;

	auto comparator = [](const Card& first, const Card& second)
		{
			return first.getRank() > second.getRank();
		};

	std::sort(sortedCards.begin(), sortedCards.end(), comparator);

	std::unordered_map<CardRank, int> rankCounts;

	for (const Card& card : sortedCards)
	{
		rankCounts[card.getRank()]++;
	}

	switch (rank)
	{
	case HandRank::HighCard:

		for (const Card& card : sortedCards)
			tieBreakers.push_back(card.getRank());
		break;
	case HandRank::OnePair:
	{
		std::optional<CardRank> pairRank;

		for (const auto& [rank, count] : rankCounts)
		{
			if (count == 2)
			{
				pairRank = rank;
				break;
			}
		}

		if (!pairRank.has_value())
			throw std::logic_error("OnePair hand must contain a pair.");

		tieBreakers.push_back(pairRank.value());

		for (const Card& card : sortedCards)
		{
			if (card.getRank() != pairRank.value())
				tieBreakers.push_back(card.getRank());
		}
		break;
	}
	case HandRank::TwoPair:
	{
		std::optional<std::pair<CardRank, CardRank>> twoPairRanks;
		int pairsFound = 0;

		for (const auto& [rank, count] : rankCounts)
		{
			if (count == 2)
			{
				if (!twoPairRanks.has_value())
				{
					twoPairRanks = std::make_pair(rank, rank);
					pairsFound++;
				}
				else
				{
					twoPairRanks.value().second = rank;
					pairsFound++;
				}
			}
		}

		if (pairsFound != 2)
			throw std::logic_error("TwoPair hand must contain exactly two pairs.");

		if (twoPairRanks->first < twoPairRanks->second)
			std::swap(twoPairRanks->first, twoPairRanks->second);

		tieBreakers.push_back(twoPairRanks->first);
		tieBreakers.push_back(twoPairRanks->second);

		for (const Card& card : sortedCards)
		{
			if (card.getRank() != twoPairRanks->first && card.getRank() != twoPairRanks->second)
			{
				tieBreakers.push_back(card.getRank());
				break;
			}
		}

		break;
	}
	case HandRank::ThreeOfAKind:
	{
		std::optional<CardRank> threeOfAKindRank;

		for (const auto& [rank, count] : rankCounts)
		{
			if (count == 3)
			{
				threeOfAKindRank = rank;
				break;
			}
		}

		if (!threeOfAKindRank.has_value())
			throw std::logic_error("ThreeOfAKind hand must contain three of a kind.");

		tieBreakers.push_back(threeOfAKindRank.value());

		for (const Card& card : sortedCards)
		{
			if (card.getRank() != threeOfAKindRank.value())
				tieBreakers.push_back(card.getRank());
		}

		break;
	}
	case HandRank::Straight:
		if (sortedCards[0].getRank() == CardRank::Ace &&
			sortedCards[1].getRank() == CardRank::Five)
		{
			tieBreakers.push_back(CardRank::Five);
		}
		else
		{
			tieBreakers.push_back(sortedCards[0].getRank());
		}
		break;
	case HandRank::Flush:
		for (const Card& card : sortedCards)
			tieBreakers.push_back(card.getRank());
		break;
	case HandRank::FullHouse:
	{
		std::optional<CardRank> threeOfAKindRank, pairRank;
		for (const auto& [rank, count] : rankCounts)
		{
			if (count == 3)
			{
				threeOfAKindRank = rank;
			}
			else if (count == 2)
			{
				pairRank = rank;
			}
		}

		if (!threeOfAKindRank.has_value() || !pairRank.has_value())
			throw std::logic_error("FullHouse hand must contain three of a kind and a pair.");

		tieBreakers.push_back(threeOfAKindRank.value());
		tieBreakers.push_back(pairRank.value());
		break;
	}
	case HandRank::FourOfAKind:
	{
		std::optional<CardRank> fourOfAKindRank;
		for (const auto& [rank, count] : rankCounts)
		{
			if (count == 4)
			{
				fourOfAKindRank = rank;
				break;
			}
		}

		if (!fourOfAKindRank.has_value())
			throw std::logic_error("FourOfAKind hand must contain four of a kind.");

		tieBreakers.push_back(fourOfAKindRank.value());

		for (const Card& card : sortedCards)
		{
			if (card.getRank() != fourOfAKindRank.value())
				tieBreakers.push_back(card.getRank());
		}

		break;
	}
	case HandRank::StraightFlush:
		if (sortedCards[0].getRank() == CardRank::Ace &&
			sortedCards[1].getRank() == CardRank::Five)
		{
			tieBreakers.push_back(CardRank::Five);
		}
		else
		{
			tieBreakers.push_back(sortedCards[0].getRank());
		}
		break;
	case HandRank::RoyalFlush:
		break;
	}

	return tieBreakers;
}

