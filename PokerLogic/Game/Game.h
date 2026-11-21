#pragma once

#include "../API/Interfaces/IGame.h"
#include "../Models/PokerTable.h"

class Game : public IGame
{
public:
	Game(const std::string& playerName, BotDifficulty difficulty);

	void startHand() override;

	void performAction(PlayerAction action, int amount = 0) override;

	std::vector<PlayerInfo> getPlayers() const override;
	std::vector<Card> getCommunityCards() const override;
	GameStage getCurrentStage() const override;
	int getPot() const override;
	int getCurrentPlayerIndex() const override;
	int getCurrentBet() const override;
private:
	PokerTable m_pokerTable;
};

