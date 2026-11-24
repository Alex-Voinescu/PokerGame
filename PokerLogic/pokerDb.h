#pragma once
#include "sqlite3.h"
#include "IPokerDb.h"

class PokerDb : public IPokerDb
{
	friend class IPokerDb;

private:
	sqlite3* db;
	void initDb();
	PokerDb(const std::string& dbPath = "poker.db");

public:
	~PokerDb() override;

	bool createPlayer(const std::string& username, const std::string& avatarPath) override;
	std::vector<PlayerProfile> getAllPlayers() override;

	bool updateChips(int playerId, int newBalance) override;
    bool claimDailyBonus(int playerId, int bonusAmount = 500) override;

	bool deletePlayer(int playerId) override;
};

