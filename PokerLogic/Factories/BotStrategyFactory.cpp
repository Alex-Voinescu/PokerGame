#include "BotStrategyFactory.h"

#include "../Strategies/EasyStrategy.h"

std::unique_ptr<IBotStrategy> BotStrategyFactory::createStrategy(
    BotDifficulty difficulty
)
{
    switch (difficulty)
    {
    case BotDifficulty::Easy:
        return std::make_unique<EasyStrategy>();

    case BotDifficulty::Medium:
    case BotDifficulty::Hard:
        return nullptr;
    }

    return nullptr;
}
