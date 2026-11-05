#pragma once

#include <vector>
#include <random>

#include "Card.h"

class Deck
{
public:
	Deck();
	void shuffle();
	void reset();
	Card drawCard();
private:
	void initializeDeck();

	std::vector<Card> m_cards;
	std::mt19937 m_generator;
};