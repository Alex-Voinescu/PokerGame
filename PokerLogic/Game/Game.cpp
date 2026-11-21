#include "Game.h"

Game::Game(const std::string& playerName, BotDifficulty difficulty)
	: m_pokerTable(playerName, difficulty)
{
}

void Game::startHand()
{
	m_pokerTable.startHand();
}

void Game::performAction(PlayerAction action, int amount)
{
	int currentPlayerIndex = m_pokerTable.getCurrentPlayerIndex();

	m_pokerTable.processAction(currentPlayerIndex, action, amount);
}

std::vector<PlayerInfo> Game::getPlayers() const
{
	std::vector<PlayerInfo> players;

	for (const Player& player : m_pokerTable.getPlayers())
	{
		players.push_back({
			player.getName(),
			player.getChips(),
			player.getStatus(),
			player.getPlayerType()
			});
	}

	return players;
}

std::vector<Card> Game::getCommunityCards() const
{
	return m_pokerTable.getCommunityCards();
}

GameStage Game::getCurrentStage() const
{
	return m_pokerTable.getCurrentStage();
}

int Game::getPot() const
{
	return m_pokerTable.getPot();
}

int Game::getCurrentPlayerIndex() const
{
	return m_pokerTable.getCurrentPlayerIndex();
}

int Game::getCurrentBet() const
{
	return m_pokerTable.getCurrentBet();
}
