#include "EasyStrategy.h"

#include "../Evaluation/HandEvaluator.h"

#include <algorithm>
#include <utility>

namespace
{
	constexpr int RAISE_AMOUNT = 4;
	constexpr int MEDIUM_MAX_CALL = 4;
}

std::pair<PlayerAction, int> EasyStrategy::decideAction(
	const BotDecisionContext& context
) const
{
	switch (context.stage)
	{
	case GameStage::PreFlop:
	{
		StartingHandStrength handStrength =
			evaluateStartingHand(context.privateCards);

		switch (handStrength)
		{
		case StartingHandStrength::VeryGood:
			if (context.playerChips >= context.callAmount + RAISE_AMOUNT)
				return { PlayerAction::Raise, RAISE_AMOUNT };

			return context.callAmount > 0
				? std::make_pair(PlayerAction::Call, 0)
				: std::make_pair(PlayerAction::Check, 0);

		case StartingHandStrength::Good:
			return context.callAmount > 0
				? std::make_pair(PlayerAction::Call, 0)
				: std::make_pair(PlayerAction::Check, 0);

		case StartingHandStrength::Medium:
			if (context.callAmount == 0)
				return { PlayerAction::Check, 0 };

			return context.callAmount <= MEDIUM_MAX_CALL
				? std::make_pair(PlayerAction::Call, 0)
				: std::make_pair(PlayerAction::Fold, 0);

		case StartingHandStrength::Weak:
			return context.callAmount > 0
				? std::make_pair(PlayerAction::Fold, 0)
				: std::make_pair(PlayerAction::Check, 0);
		}

		break;
	}

	case GameStage::Flop:
	case GameStage::Turn:
	case GameStage::River:
	{
		HandResult currentHand =
			HandEvaluator::evaluateCurrentHand(
				context.privateCards, 
				context.communityCards);

		switch (currentHand.rank)
		{
		case HandRank::RoyalFlush:
		case HandRank::StraightFlush:
		case HandRank::FourOfAKind:
		case HandRank::FullHouse:
		case HandRank::Flush:
		case HandRank::Straight:
			if (context.callAmount == 0)
				return { PlayerAction::Bet, RAISE_AMOUNT };

			if (context.playerChips >= context.callAmount + RAISE_AMOUNT)
				return { PlayerAction::Raise, RAISE_AMOUNT };

			return { PlayerAction::Call, 0 };

		case HandRank::ThreeOfAKind:
		case HandRank::TwoPair:
			return context.callAmount > 0
				? std::make_pair(PlayerAction::Call, 0)
				: std::make_pair(PlayerAction::Check, 0);
			
		case HandRank::OnePair:
		case HandRank::HighCard:
			return context.callAmount > 0
				? std::make_pair(PlayerAction::Fold, 0)
				: std::make_pair(PlayerAction::Check, 0);
		}
		break;
	}
	case GameStage::Showdown:
		break;
	}

	return { PlayerAction::Check, 0 };
}

StartingHandStrength EasyStrategy::evaluateStartingHand(
	const std::array<Card, 2>& privateCards
) const
{
	int firstRank = static_cast<int>(privateCards[0].getRank());
	int secondRank = static_cast<int>(privateCards[1].getRank());

	int highRank = std::max(firstRank, secondRank);
	int lowRank = std::min(firstRank, secondRank);

	bool isPair = (firstRank == secondRank);
	bool suited = isSuited(privateCards);

	if (isPair)
	{
		if (highRank >= static_cast<int>(CardRank::Jack))
			return StartingHandStrength::VeryGood;

		if (highRank >= static_cast<int>(CardRank::Seven))
			return StartingHandStrength::Good;

		return StartingHandStrength::Medium;
	}

	if (highRank == static_cast<int>(CardRank::Ace))
	{
		if (lowRank >= static_cast<int>(CardRank::Jack))
			return StartingHandStrength::Good;

		if (lowRank == static_cast<int>(CardRank::Ten))
			return suited
			? StartingHandStrength::Good
			: StartingHandStrength::Medium;
	}

	if (highRank == static_cast<int>(CardRank::King))
	{
		if (lowRank == static_cast<int>(CardRank::Queen) ||
			lowRank == static_cast<int>(CardRank::Jack))
			return suited
			? StartingHandStrength::Good
			: StartingHandStrength::Medium;
	}

	if (highRank == static_cast<int>(CardRank::Queen) &&
		lowRank == static_cast<int>(CardRank::Jack))
	{
		return suited
			? StartingHandStrength::Good
			: StartingHandStrength::Medium;
	}

	return StartingHandStrength::Weak;
}

bool EasyStrategy::isSuited(
	const std::array<Card, 2>& privateCards
) const
{
	return privateCards[0].getSuit() ==
		privateCards[1].getSuit();
}