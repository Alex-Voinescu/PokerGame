#include "Player.h"
#include <stdexcept>
#include <limits>

Player::Player(const std::string& name, PlayerType playerType, int chips)
	: m_name(name), m_playerType(playerType), m_chips(chips), 
	m_currentBetRound(0), m_totalContributionHand(0),
	m_status(PlayerStatus::Active), m_privateCards(std::nullopt)
{
	if (chips < 0)
	{
		throw std::invalid_argument("Player chips cannot be negative.");
	}	
}

std::string Player::getName() const
{
	return m_name;
}

PlayerType Player::getPlayerType() const
{
	return m_playerType;
}

int Player::getChips() const
{
	return m_chips;
}

PlayerStatus Player::getStatus() const
{
	return m_status;
}

const std::optional<std::array<Card, 2>>& Player::getPrivateCards() const
{
	return m_privateCards;
}

int Player::getCurrentBetRound() const
{
	return m_currentBetRound;
}

int Player::getTotalContributionHand() const
{
	return m_totalContributionHand;
}

void Player::resetCurrentBetRound()
{
	m_currentBetRound = 0;
}

void Player::resetTotalContributionHand()
{
	m_totalContributionHand = 0;
}

void Player::addChips(int amount)
{
	if (amount < 0)
	{
		throw std::invalid_argument("Cannot add a negative amount of chips.");
	}

	if (amount > std::numeric_limits<int>::max() - m_chips)
	{
		throw std::overflow_error("Adding chips would exceed the maximum integer value.");
	}

	m_chips += amount;
}

void Player::deductChips(int amount)
{
	if (amount < 0)
	{
		throw std::invalid_argument("Cannot deduct a negative amount of chips.");
	}

	if (amount > m_chips)
	{
		throw std::invalid_argument("Player does not have enough chips to deduct.");
	}

	m_chips -= amount;
}

void Player::setPrivateCards(const std::array<Card, 2>& cards)
{
	m_privateCards = cards;
}

void Player::clearPrivateCards()
{
	m_privateCards.reset();
}

void Player::setStatus(PlayerStatus status)
{
	m_status = status;
}