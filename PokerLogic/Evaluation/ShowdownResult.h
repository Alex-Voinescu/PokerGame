#pragma once

#include <vector>

#include "ShowdownPlayerResult.h"
#include "PotResult.h"

struct ShowdownResult
{
	std::vector<ShowdownPlayerResult> players;
	std::vector<PotResult> pots;
};