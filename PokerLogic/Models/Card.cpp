#include "Card.h"

Card::Card(CardRank rank, CardSuit suit) 
	: m_rank(rank), m_suit(suit)
{}

CardRank Card::getRank() const
{
	return m_rank;
}

CardSuit Card::getSuit() const
{
	return m_suit;
}

bool Card::operator==(const Card& other) const
{
	return m_rank == other.m_rank && m_suit == other.m_suit;
}

bool Card::operator!=(const Card& other) const
{
	return !(*this == other);
}
