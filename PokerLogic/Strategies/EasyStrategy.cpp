#include "EasyStrategy.h"

#include "../Evaluation/HandEvaluator.h"

#include <algorithm>
#include <array>
#include <cstddef>
#include <vector>
#include <utility>

std::pair<PlayerAction, int> EasyStrategy::decideAction(
	const BotDecisionContext& context
) const
{
	return { PlayerAction::Check, 0 };
}

double EasyStrategy::evaluateStartingHand(
	const std::array<Card, 2>& privateCards
) const
{
	int firstRank = static_cast<int>(privateCards[0].getRank());
	int secondRank = static_cast<int>(privateCards[1].getRank());

	int highRank = std::max(firstRank, secondRank);
	int lowRank = std::min(firstRank, secondRank);

	bool isPair = firstRank == secondRank;
	bool suited = isSuited(privateCards);

	int gap = highRank - lowRank - 1;

	double highCardStrength = static_cast<double>(highRank) / 14.0;
	double lowCardStrength = static_cast<double>(lowRank) / 14.0;

	double baseScore = highCardStrength * 0.6 +
		lowCardStrength * 0.4;

	double combinationScore = 0.0;

	if (isPair)
		combinationScore += 0.60;

	if (suited)
		combinationScore += 0.20;

	combinationScore +=
		calculateConnectivityBonus(highRank, lowRank) / 0.05 * 0.20;
	combinationScore -=
		calculateGapPenalty(gap) / 0.12 * 0.20;

	double score = baseScore * 0.75 +
		combinationScore * 0.25;

	return std::clamp(score, 0.0, 1.0);
}

double EasyStrategy::calculateConnectivityBonus(
	int highRank,
	int lowRank
) const
{
	if (highRank == lowRank)
		return 0.0;

	constexpr int STRAIGHT_COUNT = 10;
	constexpr double MAX_CONNECTIVITY_BONUS = 0.05;

	int consecutiveSequences = 0;

	for (int startRank = 2; startRank <= 10; startRank++)
	{
		int endRank = startRank + 4;

		if (lowRank >= startRank && highRank <= endRank)
			consecutiveSequences++;
	}

	//Special case: Ace-low straight (A-2-3-4-5)
	if (lowRank >= 2 && lowRank <= 5 &&
		highRank == 14)
	{
		consecutiveSequences++;
	}

	return MAX_CONNECTIVITY_BONUS *
		static_cast<double>(consecutiveSequences) / STRAIGHT_COUNT;
}

double EasyStrategy::calculateGapPenalty(int gap) const
{
	if (gap < 0)
		return 0.0;

	switch (gap)
	{
	case 0:
		return 0.0;
	case 1:
		return 0.02;
	case 2:
		return 0.05;
	case 3:
		return 0.08;
	default:
		return 0.12;
	}
}

double EasyStrategy::evaluateHandStrength(
	const BotDecisionContext& context) const
{
	HandResult handResult = HandEvaluator::evaluateCurrentHand(
		context.privateCards,
		context.communityCards
	);

	constexpr double CATEGORY_RANGE = 0.099;

	int categoryIndex = 0;

	switch (handResult.rank)
	{
	case HandRank::HighCard:		categoryIndex = 0; break;
	case HandRank::OnePair:			categoryIndex = 1; break;
	case HandRank::TwoPair:			categoryIndex = 2; break;
	case HandRank::ThreeOfAKind:	categoryIndex = 3; break;
	case HandRank::Straight:		categoryIndex = 4; break;
	case HandRank::Flush:			categoryIndex = 5; break;
	case HandRank::FullHouse:		categoryIndex = 6; break;
	case HandRank::FourOfAKind:		categoryIndex = 7; break;
	case HandRank::StraightFlush:	categoryIndex = 8; break;
	case HandRank::RoyalFlush:		return 1.0;
	default:						return 0.0;
	}

	double categoryBase = categoryIndex * CATEGORY_RANGE;

	double tieBreakerScore = calculateTieBreakerScore(
		handResult.tieBreakers
	);

	return std::clamp(
		categoryBase + tieBreakerScore * CATEGORY_RANGE,
		0.0,
		1.0
	);
}

double EasyStrategy::calculateTieBreakerScore(
	const std::vector<CardRank>& tieBreakers
) const
{
	if (tieBreakers.empty())
		return 0.0;

	constexpr double BASE = 13.0;
	constexpr double MAX_RANK_DIGIT = 12.0;

	double score = 0.0;
	double maxScore = 0.0;

	for (const CardRank& cardRank : tieBreakers)
	{
		double rank = static_cast<double>(
			static_cast<int>(cardRank)
			);

		double normalizedRank = rank - 2.0;

		score = score * BASE + normalizedRank;
		maxScore = maxScore * BASE + MAX_RANK_DIGIT;
	}

	return maxScore > 0.0 ? score / maxScore : 0.0;
}

bool EasyStrategy::hasFlushDraw(
	const BotDecisionContext& context
) const
{
	std::array<int, 4> suitCounts{};

	for (const Card& card : context.privateCards)
	{
		int suitIndex = static_cast<int>(card.getSuit());
		suitCounts[suitIndex]++;
	}

	for (const Card& card : context.communityCards)
	{
		int suitIndex = static_cast<int>(card.getSuit());
		suitCounts[suitIndex]++;
	}

	for (int count : suitCounts)
	{
		if (count == 4)
			return true;
	}

	return false;
}

bool EasyStrategy::hasStraightDraw(
	const BotDecisionContext& context
) const
{
	std::array<bool, 15> ranks{};

	for (const Card& card : context.privateCards)
	{
		int rank = static_cast<int>(card.getRank());
		ranks[rank] = true;
	}

	for (const Card& card : context.communityCards)
	{
		int rank = static_cast<int>(card.getRank());
		ranks[rank] = true;
	}

	//Check all possible 5-card sequences (2-6 through 10-A).
	for (int startRank = 2; startRank <= 10; startRank++)
	{
		int consecutiveRanks = 0;

		for (int rank = startRank; rank < startRank + 5; rank++)
		{
			if (ranks[rank])
				consecutiveRanks++;
		}

		if (consecutiveRanks == 4)
			return true;
	}

	//Special case: Ace-low straight (A-2-3-4-5).
	if (ranks[14])
	{
		int consecutiveRanks = 0;

		for (int rank = 2; rank <= 5; rank++)
		{
			if (ranks[rank])
				consecutiveRanks++;
		}

		if (consecutiveRanks == 3)
			return true;
	}

	return false;
}

double EasyStrategy::calculatePotOdds(
	const BotDecisionContext& context
) const
{
	if (context.callAmount <= 0)
		return 0.0;

	double potSize = static_cast<double>(context.potSize);
	double callAmount = static_cast<double>(context.callAmount);

	return callAmount / (potSize + callAmount);
}

bool EasyStrategy::isSuited(
	const std::array<Card, 2>& privateCards
) const
{
	return privateCards[0].getSuit() ==
		privateCards[1].getSuit();
}