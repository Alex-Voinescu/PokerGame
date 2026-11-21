#pragma once

#include "../../Models/Card.h"
#include "../../Enums/PlayerAction.h"
#include "../../Enums/GameStage.h"

#include <vector>

class IGameListener
{
public:
	virtual ~IGameListener() = default;
	virtual void onPlayerAction(
		int playerIndex, 
		PlayerAction action, 
		int amount
	) = 0;
	virtual void onStageChanged(GameStage stage) = 0;
	virtual void onCommunityCardsDealt(const std::vector<Card>& cards) = 0;
	virtual void onPotUpdated(int pot) = 0;
	virtual void onCurrentPlayerChanged(int playerIndex) = 0;
	virtual void onHandEnded() = 0;
	virtual void onPlayerChipsUpdated(int playerIndex, int chips) = 0;
	virtual void onShowdown() = 0;
};