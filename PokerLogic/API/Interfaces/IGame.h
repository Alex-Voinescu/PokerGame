#pragma once

#include <array>
#include <memory>
#include <optional>
#include <string>
#include <vector>

#include "../../Enums/BotDifficulty.h"
#include "../../Enums/GameStage.h"
#include "../../Enums/PlayerAction.h"
#include "../../Enums/PlayerStatus.h"
#include "../../Enums/PlayerType.h"
#include "../../Evaluation/ShowdownResult.h"
#include "../../Models/Card.h"
#include "IGameListener.h"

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

	static std::unique_ptr<IGame> createGame(
		const std::string& playerName,
		BotDifficulty difficulty
	);

	virtual void addListener(IGameListener* listener) = 0;
	virtual void removeListener(IGameListener* listener) = 0;

	virtual void startHand() = 0;
	virtual void performAction(PlayerAction action, int amount = 0) = 0;
	virtual void playNextBotTurn() = 0;

	virtual std::vector<PlayerInfo> getPlayers() const = 0;
	virtual std::vector<Card> getCommunityCards() const = 0;
	virtual std::optional<std::array<Card, 2>> getHumanPlayerCards() const = 0;
	virtual const std::optional<ShowdownResult>& getShowdownResult() const = 0;
	virtual int getHumanPlayerCurrentBetRound() const = 0;
	virtual int getMinimumRaiseAmount() const = 0;

	virtual GameStage getCurrentStage() const = 0;
	virtual int getPot() const = 0;
	virtual int getCurrentPlayerIndex() const = 0;
	virtual int getCurrentBet() const = 0;

	virtual int getDealerIndex() const = 0;
	virtual int getSmallBlindPlayerIndex() const = 0;
	virtual int getBigBlindPlayerIndex() const = 0;

	virtual bool isGameOver() const = 0;
};