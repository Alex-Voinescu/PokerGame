#pragma once

#include <string>
#include <array>
#include <optional>

#include "../Enums/PlayerType.h"
#include "../Enums/PlayerStatus.h"
#include "Card.h"

class Player
{
public:
	Player(const std::string& name, PlayerType playerType, int chips);

	std::string getName() const;
	PlayerType getPlayerType() const;
	int getChips() const;
	PlayerStatus getStatus() const;
	const std::optional<std::array<Card, 2>>& getPrivateCards() const;
	int getCurrentBetRound() const;
	int getTotalContributionHand() const;

	void addChips(int amount);
	void deductChips(int amount);
	void setPrivateCards(const std::array<Card, 2>& cards);
	void clearPrivateCards();

private:
	friend class PokerTable;
	
	std::string m_name;
	PlayerType m_playerType;
	int m_chips;
	int m_currentBetRound;
	int m_totalContributionHand;
	PlayerStatus m_status;
	std::optional<std::array<Card, 2>> m_privateCards;

	void setStatus(PlayerStatus status);
	void resetCurrentBetRound();
	void resetTotalContributionHand();
};

