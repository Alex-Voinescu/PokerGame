#pragma once

#include <memory>
#include <string>

#include "../API/Interfaces/IGame.h"
#include "../Enums/BotDifficulty.h"

class GameCreator
{
public:
	virtual ~GameCreator() = default;

	virtual std::unique_ptr<IGame> createGame(
		const std::string& playerName,
		BotDifficulty difficulty
	) const = 0;
};