#pragma once

#include "IBotStrategy.h"

#include "../Enums/StartingHandStrength.h"

class EasyStrategy : public IBotStrategy
{
public:
	std::pair<PlayerAction, int> decideAction(
		const std::array<Card, 2>& privateCards,
		const std::vector<Card>& communityCards,
		GameStage stage,
		int callAmount,
		int playerChips
	) const override;
private:
	StartingHandStrength evaluateStartingHand(
		const std::array<Card, 2>& privateCards
	) const;

	bool isSuited(
		const std::array<Card, 2>& privateCards
	) const;
};