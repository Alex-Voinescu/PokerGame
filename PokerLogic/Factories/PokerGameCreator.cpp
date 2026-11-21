#include "PokerGameCreator.h"
#include "../Game/Game.h"

#include <memory>

std::unique_ptr<IGame> PokerGameCreator::createGame(
	const std::string& playerName,
	BotDifficulty difficulty
) const
{
	return std::make_unique<Game>(playerName, difficulty);
}