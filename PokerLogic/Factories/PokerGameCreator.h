#pragma once

#include "GameCreator.h"

class PokerGameCreator : public GameCreator
{
public:
	std::unique_ptr<IGame> createGame(
		const std::string& playerName,
		BotDifficulty difficulty
	) const override;
};