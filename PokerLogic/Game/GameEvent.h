#pragma once

#include "../Enums/GameStage.h"
#include "../Enums/PlayerAction.h"
#include "../Models/Card.h"

#include <vector>

enum class GameEventType
{
	PlayerAction,
	StageChanged,
	CommunityCardsDealt,
	PotUpdated,
	CurrentPlayerChanged,
	HandEnded,
	PlayerChipsUpdated,
	Showdown
};

struct GameEvent
{
	GameEventType type = GameEventType::PlayerAction;

	int playerIndex = -1;
	int amount = 0;

	GameStage stage = GameStage::PreFlop;
	PlayerAction action = PlayerAction::Fold;

	std::vector<Card> cards;
};