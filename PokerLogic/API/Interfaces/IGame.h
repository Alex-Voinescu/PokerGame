#pragma once

#include <string>
#include <vector>

#include "../../Enums/BotDifficulty.h"
#include "../../Enums/GameStage.h"
#include "../../Enums/PlayerAction.h"
#include "../../Enums/PlayerStatus.h"
#include "../../Enums/PlayerType.h"
#include "../../Models/Card.h"

struct PlayerInfo
{
	std::string name;
	int chips;
	PlayerStatus status;
	PlayerType type;
};

class IGame
{
public:
	virtual ~IGame() = default;

	//Game lifecycle
	virtual void startHand() = 0;

	//Player actions
	virtual void performAction(PlayerAction action, int amount = 0) = 0;

	//Game information
	virtual std::vector<PlayerInfo> getPlayers() const = 0;
	virtual std::vector<Card> getCommunityCards() const = 0;
	virtual GameStage getCurrentStage() const = 0;
	virtual int getPot() const = 0;
	virtual int getCurrentPlayerIndex() const = 0;
	virtual int getCurrentBet() const = 0;
};