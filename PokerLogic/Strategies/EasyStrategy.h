#pragma once

#include "IBotStrategy.h"

#include "../Enums/StartingHandStrength.h"

class EasyStrategy : public IBotStrategy
{
public:
	std::pair<PlayerAction, int> decideAction(
		const BotDecisionContext& context
	) const override;

private:
	StartingHandStrength evaluateStartingHand(
		const std::array<Card, 2>& privateCards
	) const;

	bool isSuited(
		const std::array<Card, 2>& privateCards
	) const;
};