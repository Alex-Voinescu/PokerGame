#pragma once

#include <array>
#include <vector>
#include <string>

#include "../Enums/BotDifficulty.h"
#include "../Enums/GameStage.h"
#include "../Enums/PlayerAction.h"
#include "Player.h"
#include "Deck.h"

class PokerTable
{
public:
	PokerTable(const std::string& playerName, BotDifficulty difficulty);

	void startHand();
	void processAction(int playerIndex, PlayerAction action, int amount);

private:
	void initializeDeck();

	void dealPrivateCards();
	void dealCommunityCards(GameStage stage);

	bool isActionValid(int playerIndex, PlayerAction action, int amount) const;
	bool isBettingRoundComplete() const;
	bool isGameOver() const;
	
	void advanceStage();
	void endHand();
	void resetHand();
	void distributePot();
	void moveDealerButton();
	void postBlind(int playerIndex, int blindAmount);
	void postBlinds();
	void setFirstPlayerToAct();
	void advanceToNextPlayer();

	int getNextActivePlayer(int playerIndex) const;
	int getNextPlayerWhoCanAct(int playerIndex) const;
	int getPlayersInHandCount() const;
	int getPlayersWhoCanActCount() const;
	int getPlayersWithChipsCount() const;

	std::array<Player, 5> m_players;
	std::array<bool, 5> m_hasActed;
	std::array<int, 5> m_lastBetLevelWhenActed;
	std::array<int, 5> m_raiseReopenThreshold;

	Deck m_deck;
	std::vector<Card> m_communityCards;

	BotDifficulty m_difficulty;
	GameStage m_currentStage;

	int m_pot;
	int m_currentBetRound;
	int m_lastFullRaiseAmount;
	int m_dealerIndex;
	int m_currentPlayerIndex;
	int m_smallBlindPlayerIndex;
	int m_bigBlindPlayerIndex;
		
	static constexpr int SMALL_BLIND = 1;
	static constexpr int BIG_BLIND = 2;
	static constexpr int INITIAL_CHIPS = 1000;
};