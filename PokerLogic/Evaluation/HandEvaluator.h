#pragma once

#include <vector>
#include <array>

#include "HandResult.h"
#include "../Models/Card.h"
#include "../Enums/HandComparison.h"
#include "../Enums/CardRank.h"

namespace HandEvaluatorConstants
{
	inline constexpr int TOTAL_CARDS = 7;
	inline constexpr int CARDS_PER_HAND = 5;
	inline constexpr int TOTAL_COMBINATIONS = 21;
}

class HandEvaluator
{
public:

	static HandResult evaluateHand(
		const std::array<Card, 2>& privateCards,
		const std::vector<Card>& communityCards
	);

	static HandComparison compareHands(
		const HandResult& first, 
		const HandResult& second
	);

private:

	static std::vector<std::array<Card, HandEvaluatorConstants::CARDS_PER_HAND>> generateCombinations(
		const std::array<Card, 2>& privateCards,
		const std::vector<Card>& communityCards
	);
	static HandResult evaluateFiveCards(const std::array<Card, HandEvaluatorConstants::CARDS_PER_HAND>& cards);
	static bool isFlush(const std::array<Card, HandEvaluatorConstants::CARDS_PER_HAND>& cards);
	static bool isStraight(const std::array<Card, HandEvaluatorConstants::CARDS_PER_HAND>& cards);
	static std::vector<CardRank> getTieBreakers(
		const std::array<Card, HandEvaluatorConstants::CARDS_PER_HAND>& cards,
		HandRank rank
	);
};

