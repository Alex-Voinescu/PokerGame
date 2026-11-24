#include "pokerDb.h"
#include <iostream>


IPokerDb* IPokerDb::create(const std::string& dbPath)
{
	return new PokerDb(dbPath);
}

PokerDb::PokerDb(const std::string& dbPath) : db(nullptr)
{
	int status = sqlite3_open(dbPath.c_str(), &db);

	if (status != SQLITE_OK)
	{
		std::cerr << "Failed to open database: " << sqlite3_errmsg(db) << std::endl;
		return;
	}

	initDb();
}

PokerDb::~PokerDb()
{
	if (db != nullptr)
		sqlite3_close(db);
}

bool PokerDb::createPlayer(const std::string& username, const std::string& avatarPath)
{
	const char* sql = "INSERT INTO players (username, avatar_path) VALUES (?, ?);";

	sqlite3_stmt* stmt = nullptr;
	int status = sqlite3_prepare_v2(db, sql, -1, &stmt, nullptr);
	if (status != SQLITE_OK)
	{
		std::cerr << "Failed to prepare statement: " << sqlite3_errmsg(db) << std::endl;
		return false;
	}

	sqlite3_bind_text(stmt, 1, username.c_str(), -1, SQLITE_TRANSIENT);
	sqlite3_bind_text(stmt, 2, avatarPath.c_str(), -1, SQLITE_TRANSIENT);

	status = sqlite3_step(stmt);
	sqlite3_finalize(stmt);

	if (status == SQLITE_DONE)
	{
		return true;
	}

	if (status == SQLITE_CONSTRAINT)
	{
		std::cerr << "Username already exists." << std::endl;
		return false;
	}
	
	std::cerr << "Failed to insert player: " << sqlite3_errmsg(db) << std::endl;
	return false;
}

std::vector<PlayerProfile> PokerDb::getAllPlayers()
{
	std::vector<PlayerProfile> players;
	const char* sql = "SELECT id, username, avatar_path, chips_balance, last_daily_bonus FROM players;";

	sqlite3_stmt* stmt = nullptr;
	int status = sqlite3_prepare_v2(db, sql, -1, &stmt, nullptr);
	if (status != SQLITE_OK)
	{
		std::cerr << "Failed to prepare statement: " << sqlite3_errmsg(db) << std::endl;
		return players;
	}

	while ((status = sqlite3_step(stmt)) == SQLITE_ROW)
	{
		PlayerProfile player;
		player.id = sqlite3_column_int(stmt, 0);
		player.username = reinterpret_cast<const char*>(sqlite3_column_text(stmt, 1));
		player.avatarPath = reinterpret_cast<const char*>(sqlite3_column_text(stmt, 2));
		player.chipsBalance = sqlite3_column_int(stmt, 3);
		player.lastDailyBonus = reinterpret_cast<const char*>(sqlite3_column_text(stmt, 4));
		players.push_back(player);
	}

	sqlite3_finalize(stmt);
	return players;
}

bool PokerDb::updateChips(int playerId, int newBalance)
{
	const char* sql = "UPDATE players SET chips_balance = ? WHERE id = ?;";

	sqlite3_stmt* stmt = nullptr;
	int status = sqlite3_prepare_v2(db, sql, -1, &stmt, nullptr);
	if (status != SQLITE_OK)
	{
		std::cerr << "Failed to prepare statement: " << sqlite3_errmsg(db) << std::endl;
		return false;
	}

	sqlite3_bind_int(stmt, 1, newBalance);
	sqlite3_bind_int(stmt, 2, playerId);

	status = sqlite3_step(stmt);
	sqlite3_finalize(stmt);

	return (status == SQLITE_DONE && sqlite3_changes(db) > 0);
}

bool PokerDb::claimDailyBonus(int playerId, int bonusAmount)
{
	const char* sql = R"(
        UPDATE players 
        SET chips_balance = chips_balance + ?, last_daily_bonus = date('now', 'localtime') 
        WHERE id = ? AND last_daily_bonus != date('now', 'localtime');
    )";

	sqlite3_stmt* stmt = nullptr;
	int status = sqlite3_prepare_v2(db, sql, -1, &stmt, nullptr);
	if (status != SQLITE_OK)
	{
		std::cerr << "Failed to prepare statement: " << sqlite3_errmsg(db) << std::endl;
		return false;
	}

	sqlite3_bind_int(stmt, 1, bonusAmount);
	sqlite3_bind_int(stmt, 2, playerId);

	status = sqlite3_step(stmt);
	sqlite3_finalize(stmt);

	return (status == SQLITE_DONE && sqlite3_changes(db) > 0);
}

bool PokerDb::deletePlayer(int playerId)
{
	const char* sql = "DELETE FROM players WHERE id = ?;";

	sqlite3_stmt* stmt = nullptr;
	int status = sqlite3_prepare_v2(db, sql, -1, &stmt, nullptr);
	if (status != SQLITE_OK)
	{
		std::cerr << "Failed to prepare statement: " << sqlite3_errmsg(db) << std::endl;
		return false;
	}

	sqlite3_bind_int(stmt, 1, playerId);

	status = sqlite3_step(stmt);
	sqlite3_finalize(stmt);

	return (status == SQLITE_DONE && sqlite3_changes(db) > 0);
}

void PokerDb::initDb()
{
    const char* sql = R"(
        CREATE TABLE IF NOT EXISTS players (
            id INTEGER PRIMARY KEY AUTOINCREMENT,
            username TEXT NOT NULL UNIQUE,
            avatar_path TEXT NOT NULL,
            chips_balance INTEGER NOT NULL DEFAULT 1000,
            last_daily_bonus TEXT NOT NULL DEFAULT ''
        );
    )";

    char* errorMessage = nullptr;

	int status = sqlite3_exec(db, sql, nullptr, nullptr, &errorMessage);

	if (status != SQLITE_OK)
	{
		std::cerr << "Failed to create table: " << errorMessage << std::endl;
		sqlite3_free(errorMessage);
	}
}
