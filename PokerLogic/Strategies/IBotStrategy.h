#pragma once

#include <utility>

#include "../Enums/PlayerAction.h"
#include "BotDecisionContext.h"

class IBotStrategy
{
public:
	virtual ~IBotStrategy() = default;

	virtual std::pair<PlayerAction, int> decideAction(
		const BotDecisionContext& context
	) const = 0;
};