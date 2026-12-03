#include <gtest/gtest.h>
#include <stdexcept>
#include <vector>

#include "Models/Deck.h"

namespace
{
    std::vector<Card> drawDistinctCards(Deck& deck, int count)
    {
        std::vector<Card> cards;
        for (int i = 0; i < count; ++i)
        {
            Card card = deck.drawCard();
            for (const Card& previous : cards)
                EXPECT_NE(card, previous) << "carte trasa de doua ori la extragerea " << i;
            cards.push_back(card);
        }
        return cards;
    }
}

TEST(DeckTest, ShuffledDeckHas52UniqueCardsAndThrowsWhenEmpty)
{
    Deck deck;
    deck.shuffle();

    drawDistinctCards(deck, 52);

    EXPECT_THROW(deck.drawCard(), std::out_of_range);
}

TEST(DeckTest, ResetRestoresFullDeckAfterDrawingCards)
{
    Deck deck;
    deck.shuffle();
    drawDistinctCards(deck, 10);

    deck.reset();
    deck.shuffle();

    drawDistinctCards(deck, 52);
    EXPECT_THROW(deck.drawCard(), std::out_of_range);
}
