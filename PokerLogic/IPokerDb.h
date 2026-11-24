#pragma once
#include <string>
#include <vector>

struct PlayerProfile {
    int id;
    std::string username;
    std::string avatarPath;
    int chipsBalance;
    std::string lastDailyBonus;
};

class IPokerDb
{
public:
	static IPokerDb* create(const std::string& dbPath = "poker.db");

	virtual ~IPokerDb() = default;

	virtual bool createPlayer(const std::string& username, const std::string& avatarPath) = 0;
	virtual std::vector<PlayerProfile> getAllPlayers() = 0;
	virtual bool updateChips(int playerId, int newBalance) = 0;
	virtual bool claimDailyBonus(int playerId, int bonusAmount = 500) = 0;
	virtual bool deletePlayer(int playerId) = 0;
};
