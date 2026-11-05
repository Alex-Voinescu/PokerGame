#include "Deck.h"
#include <algorithm>
#include <stdexcept>

namespace
{
	constexpr int RANK_COUNT = 13;
	constexpr int SUIT_COUNT = 4;
	constexpr int DECK_SIZE = RANK_COUNT * SUIT_COUNT;
}

Deck::Deck() 
	: m_generator(std::random_device{}())
{
	initializeDeck();
}

void Deck::shuffle()
{
	std::shuffle(m_cards.begin(), m_cards.end(), m_generator);
}

void Deck::reset()
{
	initializeDeck();
}

Card Deck::drawCard()
{
	if (m_cards.empty())
	{
		throw std::out_of_range("Cannot draw a card from an empty deck.");
	}

	Card card = m_cards.back();
	m_cards.pop_back();

	return card;
}

void Deck::initializeDeck()
{
	m_cards.clear();
	m_cards.reserve(DECK_SIZE);
	
	for (int rank = 2; rank <= 14; rank++)
	{
		for (int suit = 0; suit <= 3; suit++)
		{
			CardRank cardRank = static_cast<CardRank>(rank);
			CardSuit cardSuit = static_cast<CardSuit>(suit);

			m_cards.emplace_back(cardRank, cardSuit);
		}
	}
}

