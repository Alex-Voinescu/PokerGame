#pragma once

#include "../API/Interfaces/IGame.h"
#include "../Models/PokerTable.h"

#include <vector>

class Game : public IGame
{
public:
	Game(const std::string& playerName, BotDifficulty difficulty);

	void addListener(IGameListener* listener) override;
	void removeListener(IGameListener* listener) override;

	void startHand() override;
	void performAction(PlayerAction action, int amount = 0) override;
	void playNextBotTurn() override;

	std::vector<PlayerInfo> getPlayers() const override;
	std::vector<Card> getCommunityCards() const override;
	std::optional<std::array<Card, 2>> getHumanPlayerCards() const override;
	const std::optional<ShowdownResult>& getShowdownResult() const override;
	int getHumanPlayerCurrentBetRound() const override;
	int getMinimumRaiseAmount() const override;

	GameStage getCurrentStage() const override;
	int getPot() const override;
	int getCurrentPlayerIndex() const override;
	int getCurrentBet() const override;

	int getDealerIndex() const override;
	int getSmallBlindPlayerIndex() const override;
	int getBigBlindPlayerIndex() const override;

	bool isGameOver() const override;
private:
	void dispatchEvents();

	PokerTable m_pokerTable;
	std::vector<IGameListener*> m_listeners;
};

