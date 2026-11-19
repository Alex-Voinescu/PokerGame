#pragma once
	
#include "../Enums/CardRank.h"
#include "../Enums/CardSuit.h"

class Card
{
public:
	Card(CardRank rank, CardSuit suit);

	CardRank getRank() const;
	CardSuit getSuit() const;

	bool operator==(const Card& other) const;
	bool operator!=(const Card& other) const;

private:
	CardRank m_rank;
	CardSuit m_suit;
};