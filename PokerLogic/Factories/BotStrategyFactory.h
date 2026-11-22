#pragma once

#include <memory> 

#include "../Enums/BotDifficulty.h"
#include "../Strategies/IBotStrategy.h"

class BotStrategyFactory
{
public:
	static std::unique_ptr<IBotStrategy> createStrategy(
		BotDifficulty difficulty
	);
};

