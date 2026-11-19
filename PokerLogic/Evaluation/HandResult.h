#pragma once

#include <vector>

#include "../Enums/CardRank.h"
#include "HandRank.h"

struct HandResult
{
	HandRank rank;
	std::vector<CardRank> tieBreakers;
};