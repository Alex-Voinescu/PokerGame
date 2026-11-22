#pragma once

#include <vector>
#include <array>
#include <unordered_map>
#include <optional>

#include "HandResult.h"
#include "../Models/Card.h"
#include "../Enums/HandComparison.h"
#include "../Enums/CardRank.h"

namespace HandEvaluatorConstants
{
	inline constexpr int CARDS_PER_HAND = 5;
}

class HandEvaluator
{
public:

	static HandResult evaluateHand(
		const std::array<Card, 2>& privateCards,
		const std::vector<Card>& communityCards);

	static HandResult evaluateCurrentHand(
		const std::array<Card, 2>& privateCards,
		const std::vector<Card>& communityCards);

	static HandComparison compareHands(
		const HandResult& first,
		const HandResult& second);

private:

	static std::vector<std::array<Card, HandEvaluatorConstants::CARDS_PER_HAND>> generateCombinations(
		const std::array<Card, 2>& privateCards,
		const std::vector<Card>& communityCards);

	static std::array<Card, HandEvaluatorConstants::CARDS_PER_HAND>
		sortCardsDescending(const std::array<Card, HandEvaluatorConstants::CARDS_PER_HAND>& cards);
	static std::array<Card, HandEvaluatorConstants::CARDS_PER_HAND>
		sortCardsAscending(const std::array<Card, HandEvaluatorConstants::CARDS_PER_HAND>& cards);

	static std::unordered_map<CardRank, int> countRanks(
		const std::array<Card, HandEvaluatorConstants::CARDS_PER_HAND>& cards);

	static std::optional<CardRank> findRankWithCount(
		const std::unordered_map<CardRank, int>& rankCounts,
		int targetCount);

	static void appendRemainingRanks(
		std::vector<CardRank>& tieBreakers,
		const std::array<Card, HandEvaluatorConstants::CARDS_PER_HAND>& sortedCards,
		CardRank excludedRank);

	static CardRank getStraightHighCard(
		const std::array<Card, HandEvaluatorConstants::CARDS_PER_HAND>& sortedCards);

	static void appendAllRanks(
		std::vector<CardRank>& tieBreakers,
		const std::array<Card, HandEvaluatorConstants::CARDS_PER_HAND>& sortedCards);

	static HandResult evaluateFiveCards(const std::array<Card, HandEvaluatorConstants::CARDS_PER_HAND>& cards);
	static bool isFlush(const std::array<Card, HandEvaluatorConstants::CARDS_PER_HAND>& cards);
	static bool isStraight(const std::array<Card, HandEvaluatorConstants::CARDS_PER_HAND>& cards);
	static std::vector<CardRank> getTieBreakers(
		const std::array<Card, HandEvaluatorConstants::CARDS_PER_HAND>& cards,
		HandRank rank);
};