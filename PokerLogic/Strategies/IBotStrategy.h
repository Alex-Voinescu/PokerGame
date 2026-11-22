#pragma once

#include <array>
#include <vector>
#include <utility>

#include "../Enums/GameStage.h"
#include "../Enums/PlayerAction.h"
#include "../Models/Card.h"

class IBotStrategy
{
public:
	virtual ~IBotStrategy() = default;

	virtual std::pair<PlayerAction, int> decideAction(
		const std::array<Card, 2>& privateCards,
		const std::vector<Card>& communityCards,
		GameStage stage,
		int callAmount,
		int playerChips
	) const = 0;
};