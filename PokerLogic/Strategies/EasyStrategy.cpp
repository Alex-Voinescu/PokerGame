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
	return 0.0;
}

bool EasyStrategy::isSuited(
	const std::array<Card, 2>& privateCards
) const
{
	return privateCards[0].getSuit() ==
		privateCards[1].getSuit();
}