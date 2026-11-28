#pragma once

#include "IBotStrategy.h"

class EasyStrategy : public IBotStrategy
{
public:
	std::pair<PlayerAction, int> decideAction(
		const BotDecisionContext& context
	) const override;

private:
	//Preflop
	double evaluateStartingHand(
		const std::array<Card, 2>& privateCards
	) const;

	double calculateConnectivityBonus(
		int highRank,
		int lowRank
	) const;

	double calculateGapPenalty(int gap) const;

	//Postflop
	double evaluateHandStrength(
		const BotDecisionContext& context
	) const;

	double calculateTieBreakerScore(
		const std::vector<CardRank>& tieBreakers
	) const;

	//Draw detection
	bool hasFlushDraw(
		const BotDecisionContext& context
	) const;

	bool hasStraightDraw(
		const BotDecisionContext& context
	) const;

	//Pot odds
	double calculatePotOdds(
		const BotDecisionContext& context
	) const;

	bool isSuited(
		const std::array<Card, 2>& privateCards
	) const;
};