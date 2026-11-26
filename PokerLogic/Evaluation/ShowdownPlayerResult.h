#pragma once

#include <array>

#include "../Models/Card.h"
#include "HandResult.h"

struct ShowdownPlayerResult
{
	int playerIndex;
	std::array<Card, 2> privateCards;
	HandResult handResult;
};