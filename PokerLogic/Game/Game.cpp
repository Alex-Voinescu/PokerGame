#include "Game.h"
#include "GameEvent.h"

#include <algorithm>

Game::Game(const std::string& playerName, BotDifficulty difficulty)
	: m_pokerTable(playerName, difficulty)
{
}

std::unique_ptr<IGame> IGame::createGame(
	const std::string& playerName,
	BotDifficulty difficulty)
{
	return std::make_unique<Game>(playerName, difficulty);
}

void Game::addListener(IGameListener* listener)
{
	if (listener == nullptr)
		return;

	auto it = std::find(m_listeners.begin(), m_listeners.end(), listener);

	if (it == m_listeners.end())
		m_listeners.push_back(listener);
}

void Game::removeListener(IGameListener * listener)
{
	auto it = std::find(m_listeners.begin(), m_listeners.end(), listener);

	if (it != m_listeners.end())
		m_listeners.erase(it);
}

void Game::startHand()
{
	m_pokerTable.startHand();
	dispatchEvents();
}

void Game::performAction(PlayerAction action, int amount)
{
	int currentPlayerIndex = m_pokerTable.getCurrentPlayerIndex();

	if (!m_pokerTable.processAction(currentPlayerIndex, action, amount))
		return;

	dispatchEvents();
}

void Game::playNextBotTurn()
{
	if (m_pokerTable.processNextBotTurn())
		dispatchEvents();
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

std::optional<std::array<Card, 2>> Game::getHumanPlayerCards() const
{
	const auto& players = m_pokerTable.getPlayers();
	for (const Player& player : players)
	{
		if (player.getPlayerType() == PlayerType::Human)
			return player.getPrivateCards();
	}

	return std::nullopt;
}

const std::optional<ShowdownResult>& Game::getShowdownResult() const
{
	return m_pokerTable.getShowdownResult();
}

int Game::getHumanPlayerCurrentBetRound() const
{
	const auto& players = m_pokerTable.getPlayers();

	for (const Player& player : players)
	{
		if (player.getPlayerType() == PlayerType::Human)
			return player.getCurrentBetRound();
	}

	return 0;
}

int Game::getMinimumRaiseAmount() const
{
	return m_pokerTable.getMinimumRaiseAmount();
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

int Game::getDealerIndex() const
{
	return m_pokerTable.getDealerIndex();
}

int Game::getSmallBlindPlayerIndex() const
{
	return m_pokerTable.getSmallBlindPlayerIndex();
}

int Game::getBigBlindPlayerIndex() const
{
	return m_pokerTable.getBigBlindPlayerIndex();
}

bool Game::isGameOver() const
{
	return m_pokerTable.isGameOver();
}

void Game::dispatchEvents()
{
	std::vector<GameEvent> events = m_pokerTable.takeEvents();

	for (const GameEvent& event : events)
	{
		for (IGameListener* listener : m_listeners)
		{
			switch (event.type)
			{ 
			case GameEventType::PlayerAction:
				listener->onPlayerAction(
					event.playerIndex,
					event.action,
					event.amount
				);
				break;

			case GameEventType::StageChanged:
				listener->onStageChanged(event.stage);
				break;

			case GameEventType::CommunityCardsDealt:
				listener->onCommunityCardsDealt(event.cards);
				break;

			case GameEventType::PotUpdated:
				listener->onPotUpdated(event.amount);
				break;

			case GameEventType::CurrentPlayerChanged:
				listener->onCurrentPlayerChanged(event.playerIndex);
				break;

			case GameEventType::HandEnded:
				listener->onHandEnded();
				break;

			case GameEventType::PlayerChipsUpdated:
				listener->onPlayerChipsUpdated(
					event.playerIndex,
					event.amount
				);
				break;
			
			case GameEventType::Showdown:
				listener->onShowdown();
				break;
			}
		}
	}
}
