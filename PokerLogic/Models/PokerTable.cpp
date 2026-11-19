#include "PokerTable.h"
#include "../Models/Pot.h"
#include "../Evaluation/HandEvaluator.h"

#include <algorithm>
#include <stdexcept>

PokerTable::PokerTable(const std::string& playerName, BotDifficulty difficulty)
	: m_players{
		Player(playerName, PlayerType::Human, INITIAL_CHIPS),
		Player("Bot 1", PlayerType::Bot, INITIAL_CHIPS),
		Player("Bot 2", PlayerType::Bot, INITIAL_CHIPS),
		Player("Bot 3", PlayerType::Bot, INITIAL_CHIPS),
		Player("Bot 4", PlayerType::Bot, INITIAL_CHIPS)
	},
	m_hasActed{}, m_lastBetLevelWhenActed{},
	m_raiseReopenThreshold{},
	m_difficulty(difficulty), m_currentStage(GameStage::PreFlop),
	m_pot(0), m_currentBetRound(0), m_lastFullRaiseAmount(BIG_BLIND),
	m_dealerIndex(0), m_currentPlayerIndex(0), 
	m_smallBlindPlayerIndex(0), m_bigBlindPlayerIndex(0)
{

}

void PokerTable::startHand()
{
	resetHand();

	if (isGameOver())
		return;

	initializeDeck();
	postBlinds();
	dealPrivateCards();
	setFirstPlayerToAct();

	int playersWhoCanAct = getPlayersWhoCanActCount();

	if (getPlayersInHandCount() >= 2 &&
		(playersWhoCanAct == 0 ||
			(playersWhoCanAct == 1 &&
				m_currentPlayerIndex != -1 &&
				m_players[m_currentPlayerIndex].getCurrentBetRound()
				== m_currentBetRound)))
	{
		advanceStage();
	}
}

void PokerTable::processAction(int playerIndex, PlayerAction action, int amount)
{
	if (!isActionValid(playerIndex, action, amount))
		return;

	Player& player = m_players[playerIndex];

	switch (action)
	{
	case PlayerAction::Fold:
		player.setStatus(PlayerStatus::Folded);
		break;
	case PlayerAction::Check:
		break;
	case PlayerAction::Call:
	{	
		int callAmount = m_currentBetRound - player.getCurrentBetRound();
		int paidAmount = std::min(callAmount, player.getChips());

		player.deductChips(paidAmount);
		m_pot += paidAmount;
		player.m_currentBetRound += paidAmount;
		player.m_totalContributionHand += paidAmount;

		if (player.getChips() == 0)
			player.setStatus(PlayerStatus::AllIn);
			
		m_lastBetLevelWhenActed[playerIndex] = m_currentBetRound;
		m_raiseReopenThreshold[playerIndex] = m_lastFullRaiseAmount;

		break;
	}
	case PlayerAction::Bet:
		player.deductChips(amount);
		m_pot += amount;
		player.m_currentBetRound += amount;
		player.m_totalContributionHand += amount;
		m_currentBetRound = player.getCurrentBetRound();
		m_lastFullRaiseAmount = amount;

		if (player.getChips() == 0)
			player.setStatus(PlayerStatus::AllIn);

		m_lastBetLevelWhenActed[playerIndex] = m_currentBetRound;
		m_raiseReopenThreshold[playerIndex] = m_lastFullRaiseAmount;

		for (int i = 0; i < static_cast<int>(m_players.size()); i++)
		{
			if (i != playerIndex &&
				m_players[i].getStatus() == PlayerStatus::Active)
			{
				m_hasActed[i] = false;
			}
		}

		break;
	case PlayerAction::Raise:
	{
		int callAmount = m_currentBetRound - player.getCurrentBetRound();
		int raiseAmount = callAmount + amount;
		
		m_lastFullRaiseAmount = amount;
		player.deductChips(raiseAmount);
		m_pot += raiseAmount;
		player.m_currentBetRound += raiseAmount;
		player.m_totalContributionHand += raiseAmount;
		m_currentBetRound = player.getCurrentBetRound();

		if (player.getChips() == 0)
			player.setStatus(PlayerStatus::AllIn);

		m_lastBetLevelWhenActed[playerIndex] = m_currentBetRound;
		m_raiseReopenThreshold[playerIndex] = m_lastFullRaiseAmount;

		for (int i = 0; i < static_cast<int>(m_players.size()); i++)
		{
			if (i != playerIndex &&
				m_players[i].getStatus() == PlayerStatus::Active)
			{
				m_hasActed[i] = false;
			}
		}

		break;
	}
	case PlayerAction::AllIn:
	{
		int previousBet = m_currentBetRound;
		int amountToPay = player.getChips();
		int newBet = player.getCurrentBetRound() + amountToPay;
		int raiseIncrement = newBet - previousBet;

		player.deductChips(amountToPay);
		m_pot += amountToPay;
		player.m_currentBetRound += amountToPay;
		player.m_totalContributionHand += amountToPay;
		player.setStatus(PlayerStatus::AllIn);

		m_currentBetRound = std::max(m_currentBetRound, 
			player.getCurrentBetRound());

		if (raiseIncrement >= m_lastFullRaiseAmount && 
			raiseIncrement > 0)
		{
			m_lastFullRaiseAmount = raiseIncrement;

			for (int i = 0; i < static_cast<int>(m_players.size()); i++)
			{
				if (i != playerIndex &&
					m_players[i].getStatus() == PlayerStatus::Active)
				{
					m_hasActed[i] = false;
				}
			}
		}

		break;
	}
	default:
		break;
	}

	m_hasActed[playerIndex] = true;
	m_lastBetLevelWhenActed[playerIndex] = m_currentBetRound;

	if (getPlayersInHandCount() == 1)
	{
		endHand();
		return;
	}

	if (isBettingRoundComplete())
	{
		advanceStage();
		return;
	}

	advanceToNextPlayer();
}

void PokerTable::initializeDeck()
{
	m_deck.reset();
	m_deck.shuffle();
}

void PokerTable::dealPrivateCards()
{
	for (Player& player : m_players)
	{
		if (player.m_status == PlayerStatus::Eliminated)
			continue;

		std::array<Card, 2> privateCards{
			m_deck.drawCard(),
			m_deck.drawCard()
		};

		player.setPrivateCards(privateCards);
	}
}

void PokerTable::dealCommunityCards(GameStage stage)
{
	int cardsToDeal = 0;

	switch (stage)
	{
	case GameStage::PreFlop:
		cardsToDeal = 0;
		break;

	case GameStage::Flop:
		cardsToDeal = 3;
		break;

	case GameStage::Turn:
		cardsToDeal = 1;
		break;

	case GameStage::River:
		cardsToDeal = 1;
		break;

	case GameStage::Showdown:
		cardsToDeal = 0;
		break;
	}

	for (int cards = 0; cards < cardsToDeal; cards++)
		m_communityCards.push_back(m_deck.drawCard());
}

bool PokerTable::isActionValid(int playerIndex, PlayerAction action, int amount) const
{
	if (playerIndex < 0 || playerIndex >= static_cast<int>(m_players.size()))
		return false;

	if (playerIndex != m_currentPlayerIndex)
		return false;

	if (m_players[playerIndex].getStatus() != PlayerStatus::Active)
		return false;

	switch (action)
	{
	case PlayerAction::Fold:
		return true;
	case PlayerAction::Check:
		return m_players[playerIndex].getCurrentBetRound() == m_currentBetRound;
	case PlayerAction::Call:
		return m_players[playerIndex].getCurrentBetRound() < m_currentBetRound;
	case PlayerAction::Bet:
		return getPlayersWhoCanActCount() > 1 &&
			m_currentStage != GameStage::PreFlop &&
			m_currentBetRound == 0 &&
			amount >= BIG_BLIND &&
			amount <= m_players[playerIndex].getChips();
	case PlayerAction::Raise:
	{
		bool raiseReopened = !m_hasActed[playerIndex] ||
			(m_currentBetRound - m_lastBetLevelWhenActed[playerIndex]
				>= m_raiseReopenThreshold[playerIndex]);

		return getPlayersWhoCanActCount() > 1 &&
			m_currentBetRound > 0 &&
			m_players[playerIndex].getCurrentBetRound() < m_currentBetRound &&
			raiseReopened &&
			amount >= m_lastFullRaiseAmount &&
			amount + (m_currentBetRound - m_players[playerIndex].getCurrentBetRound())
			<= m_players[playerIndex].getChips();
	}
	case PlayerAction::AllIn:
	{
		if (m_players[playerIndex].getChips() <= 0)
			return false;

		if (getPlayersWhoCanActCount() <= 1)
		{
			int allInBet = m_players[playerIndex].getCurrentBetRound()
				+ m_players[playerIndex].getChips();

			return allInBet <= m_currentBetRound;
		}

		return true;
	}
	default:
		return false;
	}
}

bool PokerTable::isBettingRoundComplete() const
{
	if (getPlayersInHandCount() == 1)
		return true;
	
	if (getPlayersWhoCanActCount() == 0)
		return true;

	for (int i = 0; i < static_cast<int>(m_players.size()); i++)
	{
		const Player& player = m_players[i];

		if (player.getStatus() != PlayerStatus::Active)
			continue;

		if (!m_hasActed[i])
			return false;

		if (player.getCurrentBetRound() < m_currentBetRound)
			return false;
	}

	return true;
}

bool PokerTable::isGameOver() const
{
	return getPlayersWithChipsCount() < 2;
}

void PokerTable::advanceStage()
{
	switch (m_currentStage)
	{
	case GameStage::PreFlop:
		m_currentStage = GameStage::Flop;
		break;
	case GameStage::Flop:
		m_currentStage = GameStage::Turn;
		break;
	case GameStage::Turn:
		m_currentStage = GameStage::River;
		break;
	case GameStage::River:
		m_currentStage = GameStage::Showdown;
		break;
	case GameStage::Showdown:
		break;
	}

	if (m_currentStage == GameStage::Showdown)
	{
		endHand();
		return;
	}

	m_currentBetRound = 0;
	m_lastFullRaiseAmount = BIG_BLIND;

	for (Player& player : m_players)
		player.resetCurrentBetRound();

	std::fill(m_hasActed.begin(), m_hasActed.end(), false);

	std::fill(m_lastBetLevelWhenActed.begin(),
		m_lastBetLevelWhenActed.end(), 0);

	std::fill(m_raiseReopenThreshold.begin(),
		m_raiseReopenThreshold.end(), 0);

	dealCommunityCards(m_currentStage);
	setFirstPlayerToAct();

	if (getPlayersInHandCount() >= 2 &&
		getPlayersWhoCanActCount() <= 1)
	{
		advanceStage();
	}
}

void PokerTable::endHand()
{
	if (getPlayersInHandCount() == 1)
	{
		for (int i = 0; i < static_cast<int>(m_players.size()); i++)
		{
			if (m_players[i].getStatus() == PlayerStatus::Active ||
				m_players[i].getStatus() == PlayerStatus::AllIn)
			{
				m_players[i].addChips(m_pot);
				m_pot = 0;
				break;
			}
		}
	}
	else
	{
		distributePot();
	}

	moveDealerButton();
}

void PokerTable::resetHand()
{
	m_pot = 0;
	m_currentBetRound = 0;
	m_lastFullRaiseAmount = BIG_BLIND;
	m_communityCards.clear();
	m_currentStage = GameStage::PreFlop;

	std::fill(m_hasActed.begin(), m_hasActed.end(), false);

	std::fill(m_lastBetLevelWhenActed.begin(),
		m_lastBetLevelWhenActed.end(), 0);

	std::fill(m_raiseReopenThreshold.begin(),
		m_raiseReopenThreshold.end(), 0);

	for (Player& player : m_players)
	{
		player.m_privateCards.reset();
		player.m_currentBetRound = 0;
		player.m_totalContributionHand = 0;
		player.m_status = (player.m_chips > 0)
			? PlayerStatus::Active : PlayerStatus::Eliminated;
	}
}

void PokerTable::distributePot()
{
	int initialPot = m_pot;
	int totalRefunded = 0;
	int totalDistributed = 0;

	for (const Player& player : m_players)
	{
		if (player.getStatus() == PlayerStatus::Active ||
			player.getStatus() == PlayerStatus::AllIn)
		{
			if (!player.getPrivateCards().has_value())
				throw std::logic_error("Player in hand has no private cards");
		}
	}

	std::vector<int> contributionLevels;

	for (const Player& player : m_players)
	{
		int contribution = player.getTotalContributionHand();
		
		if (contribution > 0)
			contributionLevels.push_back(contribution);
	}

	std::sort(contributionLevels.begin(), contributionLevels.end());

	contributionLevels.erase(
		std::unique(contributionLevels.begin(), contributionLevels.end()),
		contributionLevels.end()
	);

	std::vector<Pot> pots;
	int previousLevel = 0;

	for (int level : contributionLevels)
	{
		int contributionAmount = level - previousLevel;
		int contributingPlayers = 0;

		for (const Player& player : m_players)
		{
			if (player.getTotalContributionHand() >= level)
				contributingPlayers++;
		}

		int potAmount = contributionAmount * contributingPlayers;

		if (contributingPlayers > 1)
		{
			Pot pot;
			pot.amount = potAmount;

			for (int i = 0; i < static_cast<int>(m_players.size()); i++)
			{
				if (m_players[i].getTotalContributionHand() >= level &&
					m_players[i].getStatus() != PlayerStatus::Folded)
				{
					pot.eligiblePlayers.push_back(i);
				}
			}

			pots.push_back(pot);
		}

		if (contributingPlayers == 1)
		{
			bool refunded = false;

			for (Player& player : m_players)
			{
				if (player.getTotalContributionHand() >= level)
				{
					player.addChips(contributionAmount);
					player.m_totalContributionHand -= contributionAmount;
					m_pot -= contributionAmount;
					totalRefunded += contributionAmount;

					refunded = true;
					break;
				}
			}

			if (!refunded)
				throw std::logic_error("Uncalled contribution has no owner");
		}
		previousLevel = level;
	}

	for (const Pot& pot : pots)
	{
		if (pot.eligiblePlayers.empty())
			throw std::logic_error("Pot has no eligible players");
	}

	for (const Pot& pot : pots)
	{
		std::vector<int> winners;
		int bestPlayerIndex = pot.eligiblePlayers[0];

		winners.push_back(bestPlayerIndex);

		const auto& privateCards = m_players[bestPlayerIndex].getPrivateCards();	

		HandResult bestHand = HandEvaluator::evaluateHand(
			*privateCards, m_communityCards);

		for (int i = 1; i < static_cast<int>(pot.eligiblePlayers.size()); i++)
		{
			int playerIndex = pot.eligiblePlayers[i];

			const auto& privateCards = m_players[playerIndex].getPrivateCards();

			HandResult currentHand = HandEvaluator::evaluateHand(
				*privateCards, m_communityCards);

			HandComparison comparison =
				HandEvaluator::compareHands(currentHand, bestHand);

			if (comparison == HandComparison::FirstWins)
			{
				bestHand = currentHand;
				winners.clear();
				winners.push_back(playerIndex);
			}
			else if(comparison == HandComparison::Tie)
			{
				winners.push_back(playerIndex);
			}
		}

		int share = pot.amount / static_cast<int>(winners.size());
		int remainder = pot.amount % static_cast<int>(winners.size());

		for (int winnerIndex : winners)
		{
			m_players[winnerIndex].addChips(share);
			totalDistributed += share;
		}

		int currentIndex = m_dealerIndex;
		
		while (remainder > 0)
		{
			currentIndex = (currentIndex + 1) % static_cast<int>(m_players.size());
			
			if (std::find(winners.begin(), winners.end(), currentIndex)
				!= winners.end())
			{
				m_players[currentIndex].addChips(1);
				totalDistributed++;
				remainder--;
			}
		}
	}

	if (totalRefunded + totalDistributed != initialPot)
		throw std::logic_error("Chip conservation error");

	m_pot = 0;
}

void PokerTable::moveDealerButton()
{
	int numberOfPlayers = static_cast<int>(m_players.size());

	m_dealerIndex = getNextActivePlayer(
		(m_dealerIndex + 1) % numberOfPlayers
	);
}

void PokerTable::postBlind(int playerIndex, int blindAmount)
{
	Player& player = m_players[playerIndex];

	int amount = std::min(blindAmount, player.m_chips);

	player.m_chips -= amount;
	player.m_currentBetRound += amount;
	player.m_totalContributionHand += amount;

	m_pot += amount;

	if (player.m_chips == 0)
	{
		player.m_status = PlayerStatus::AllIn;
	}
}

void PokerTable::postBlinds()
{
	int playersWithChips = getPlayersWithChipsCount();
	int numberOfPlayers = static_cast<int>(m_players.size());

	if (playersWithChips == 2)
	{
		m_smallBlindPlayerIndex = getNextActivePlayer(
			m_dealerIndex % numberOfPlayers
		);

		m_bigBlindPlayerIndex = getNextActivePlayer(
			(m_smallBlindPlayerIndex + 1) % numberOfPlayers
		);
	}
	else
	{
		m_smallBlindPlayerIndex = getNextActivePlayer(
			(m_dealerIndex + 1) % numberOfPlayers
		);

		m_bigBlindPlayerIndex = getNextActivePlayer(
			(m_smallBlindPlayerIndex + 1) % numberOfPlayers
		);
	}

	postBlind(m_smallBlindPlayerIndex, SMALL_BLIND);
	postBlind(m_bigBlindPlayerIndex, BIG_BLIND);

	m_currentBetRound = std::max(
		m_players[m_smallBlindPlayerIndex].m_currentBetRound,
		m_players[m_bigBlindPlayerIndex].m_currentBetRound
	);
}

void PokerTable::setFirstPlayerToAct()
{
	if (m_currentStage == GameStage::Showdown)
	{
		m_currentPlayerIndex = -1;
		return;
	}

	int numberOfPlayers = static_cast<int>(m_players.size());

	if (getPlayersWhoCanActCount() == 0)
	{
		m_currentPlayerIndex = -1;
		return;
	}

	if (m_currentStage == GameStage::PreFlop)
	{
		if (getPlayersInHandCount() == 2)
		{
			m_currentPlayerIndex = getNextPlayerWhoCanAct(
				m_smallBlindPlayerIndex);
		}
		else
		{
			m_currentPlayerIndex = getNextPlayerWhoCanAct(
				(m_bigBlindPlayerIndex + 1) % numberOfPlayers);
		}
	}
	else
	{
		m_currentPlayerIndex = getNextPlayerWhoCanAct(
			(m_dealerIndex + 1) % numberOfPlayers);
	}
}

void PokerTable::advanceToNextPlayer()
{
	int nextPlayerIndex = (m_currentPlayerIndex + 1) % m_players.size();
	m_currentPlayerIndex = getNextPlayerWhoCanAct(nextPlayerIndex);
}

int PokerTable::getNextActivePlayer(int playerIndex) const
{
	int numberOfPlayers = static_cast<int>(m_players.size());

	while (m_players[playerIndex].m_status == PlayerStatus::Eliminated ||
		m_players[playerIndex].m_chips <= 0)
	{
		playerIndex = (playerIndex + 1) % numberOfPlayers;
	}

	return playerIndex;
}

int PokerTable::getNextPlayerWhoCanAct(int playerIndex) const
{
	if (getPlayersWhoCanActCount() == 0)
		return -1;

	int numberOfPlayers = static_cast<int>(m_players.size());

	while (m_players[playerIndex].getStatus() != PlayerStatus::Active)
	{
		playerIndex = (playerIndex + 1) % numberOfPlayers;
	}

	return playerIndex;
}

int PokerTable::getPlayersInHandCount() const
{
	int count = 0;

	for (const Player& player : m_players)
	{
		if (player.getStatus() == PlayerStatus::Active ||
			player.getStatus() == PlayerStatus::AllIn)
		{
			count++;
		}
	}

	return count;
}

int PokerTable::getPlayersWhoCanActCount() const
{
	int count = 0;

	for (const Player& player : m_players)
	{
		if (player.getStatus() == PlayerStatus::Active)
			count++;
	}

	return count;
}

int PokerTable::getPlayersWithChipsCount() const
{
	int count = 0;

	for (const Player& player : m_players)
	{
		if (player.getChips() > 0)
			count++;
	}

	return count;
}