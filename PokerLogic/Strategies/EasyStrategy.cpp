#include "EasyStrategy.h"

#include <algorithm>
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

bool EasyStrategy::isSuited(
	const std::array<Card, 2>& privateCards
) const
{
	return privateCards[0].getSuit() ==
		privateCards[1].getSuit();
}