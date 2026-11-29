#pragma once

#include <array>
#include <vector>

#include "../Enums/GameStage.h"
#include "../Models/Card.h"

struct BotDecisionContext
{
	std::array<Card, 2> privateCards;
	std::vector<Card> communityCards;

	GameStage stage;

	int callAmount;
	int minimumRaiseAmount;
	int playerChips;
	int potSize;

	int playersInHand;
	int playersWhoCanAct;

	int playerIndex;
	int dealerIndex;
};