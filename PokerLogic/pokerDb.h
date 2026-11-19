#pragma once
#include "sqlite3.h"
#include <string>
#include <vector>

struct PlayerProfile {
    int id;
    std::string username;
    std::string avatarPath;
    int chipsBalance;
    std::string lastDailyBonus;
};

class pokerDb
{
private:
	sqlite3* db;
	void initDb();

public:
	pokerDb(const std::string& dbPath = "poker.db");
    ~pokerDb();

    bool createPlayer(const std::string& username, const std::string& avatarPath);
	std::vector<PlayerProfile> getAllPlayers();

	bool updateChips(int playerId, int newBalance);
    bool claimDailyBonus(int playerId, int bonusAmount = 500);

	bool deletePlayer(int playerId);
};

