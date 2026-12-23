/**
 * @file test_controller.cpp
 * @brief Unit tests for the KlondikeController facade.
 *
 * @copyright Copyright (c) 2026. All rights reserved.
 *            This project is released under the MIT License.
 */

#include <string>                              // for basic_string
#include "../src/core/Card.h"                  // for Card, Rank, Suit
#include "core/IGameController.h"              // for PileGroup, GameMove
#include "core/Pile.h"                         // for Pile
#include "games/klondike/KlondikeBoard.h"      // for KlondikeBoard
#include "games/klondike/KlondikeController.h" // for KlondikeController
#include "games/klondike/KlondikeRules.h"      // for KlondikeRules
#include "gtest/gtest.h"                       // for AssertionResult, Message
#include <stddef.h>                            // for size_t
#include <array>                                // for array
#include <optional>                             // for optional

using namespace core;

TEST(KlondikeControllerTest, DrawAndRecycleMechanics)
{
    KlondikeController controller;

    // Grab read-only references to the specific piles directly from the controller
    const core::Pile &stock = controller.getPile(core::PileGroup::Stock, 0);
    const core::Pile &waste = controller.getPile(core::PileGroup::Waste, 0);

    // Initial state: Stock has 24, Waste is empty
    EXPECT_EQ(stock.size(), 24);
    EXPECT_TRUE(waste.isEmpty());

    // Draw one card
    bool drawSuccess = controller.draw();

    EXPECT_TRUE(drawSuccess);
    EXPECT_EQ(stock.size(), 23);
    EXPECT_EQ(waste.size(), 1);

    // Drawn cards must be face-up
    EXPECT_TRUE(waste.getTopCard().isFaceUp());

    // Draw the remaining 23 cards
    for (int i = 0; i < 23; ++i)
    {
        controller.draw();
    }
    EXPECT_TRUE(stock.isEmpty());
    EXPECT_EQ(waste.size(), 24);

    // Recycle: Drawing from an empty stock should move the waste back to the stock
    bool recycleSuccess = controller.draw();
    EXPECT_TRUE(recycleSuccess);
    EXPECT_EQ(stock.size(), 24);
    EXPECT_TRUE(waste.isEmpty());
}

TEST(KlondikeControllerTest, SafelyRejectEmptyMoves)
{
    KlondikeController controller;

    // Waste is initially empty, so moving from it must fail gracefully
    // Waste to Tableau 0
    EXPECT_FALSE(controller.attemptMove(core::GameMove(core::PileGroup::Waste, 0, core::PileGroup::Tableau, 0)));

    // Waste to Foundation 0
    EXPECT_FALSE(controller.attemptMove(core::GameMove(core::PileGroup::Waste, 0, core::PileGroup::Foundation, 0)));
}

TEST(KlondikeControllerTest, BoundsChecking)
{
    KlondikeController controller;

    // Attempting to move to tableaus/foundations outside the array bounds should safely return false,
    // not crash the engine with an out_of_bounds exception.
    // Waste to out-of-bounds Tableau (99)
    EXPECT_FALSE(controller.attemptMove(core::GameMove(core::PileGroup::Waste, 0, core::PileGroup::Tableau, 99)));

    // Waste to out-of-bounds Foundation (99)
    EXPECT_FALSE(controller.attemptMove(core::GameMove(core::PileGroup::Waste, 0, core::PileGroup::Foundation, 99)));

    // Out-of-bounds Tableau (99) to Tableau (0)
    EXPECT_FALSE(controller.attemptMove(core::GameMove(core::PileGroup::Tableau, 99, core::PileGroup::Tableau, 0, 1)));
}

TEST(KlondikeControllerTest, MoveKingToEmptyTableau)
{
    Pile emptyTableau;
    Card kingSpades(Rank::King, Suit::Spades, true);
    Card queenHearts(Rank::Queen, Suit::Hearts, true);

    // An empty tableau must accept a King
    EXPECT_TRUE(KlondikeRules::canMoveToTableau(kingSpades, emptyTableau));

    // An empty tableau must reject any non-King card
    EXPECT_FALSE(KlondikeRules::canMoveToTableau(queenHearts, emptyTableau));
}

TEST(KlondikeControllerTest, TableauAlternatingColorAndDescendingRank)
{
    Pile tableau;
    tableau.addCard(Card(Rank::Nine, Suit::Clubs, true)); // Top card is 9 of Clubs (Black)

    Card eightHearts(Rank::Eight, Suit::Hearts, true); // 8 of Hearts (Red): rank 8 on 9, alternating color
    Card eightSpades(Rank::Eight, Suit::Spades, true); // 8 of Spades (Black): same color
    Card sevenHearts(Rank::Seven, Suit::Hearts, true); // 7 of Hearts (Red): non-sequential rank

    // Legal move: 8 Red on 9 Black
    EXPECT_TRUE(KlondikeRules::canMoveToTableau(eightHearts, tableau));

    // Reject same color
    EXPECT_FALSE(KlondikeRules::canMoveToTableau(eightSpades, tableau));

    // Reject non-consecutive rank
    EXPECT_FALSE(KlondikeRules::canMoveToTableau(sevenHearts, tableau));
}

TEST(KlondikeControllerTest, FoundationSuitAndOrderIntegrity)
{
    Pile emptyFoundation;
    Card aceHearts(Rank::Ace, Suit::Hearts, true);
    Card twoHearts(Rank::Two, Suit::Hearts, true);

    // An empty foundation must accept an Ace
    EXPECT_TRUE(KlondikeRules::canMoveToFoundation(aceHearts, emptyFoundation));

    // An empty foundation must reject non-Ace cards
    EXPECT_FALSE(KlondikeRules::canMoveToFoundation(twoHearts, emptyFoundation));

    // Build the foundation with the Ace of Hearts
    emptyFoundation.addCard(aceHearts);

    Card twoSpades(Rank::Two, Suit::Spades, true);     // Same rank (2), wrong suit (Spades)
    Card threeHearts(Rank::Three, Suit::Hearts, true); // Same suit (Hearts), skipped rank (3)

    // Legal: 2 of Hearts on Ace of Hearts
    EXPECT_TRUE(KlondikeRules::canMoveToFoundation(twoHearts, emptyFoundation));

    // Reject incorrect suit
    EXPECT_FALSE(KlondikeRules::canMoveToFoundation(twoSpades, emptyFoundation));

    // Reject skipped rank
    EXPECT_FALSE(KlondikeRules::canMoveToFoundation(threeHearts, emptyFoundation));
}

TEST(KlondikeControllerTest, WinConditionTrigger)
{
    KlondikeController controller;

    // A freshly dealt game must not be won
    EXPECT_FALSE(controller.isGameWon());
}

TEST(KlondikeControllerTest, DrawAndUndoRestoresState)
{
    core::KlondikeController controller;
    controller.startGame();

    size_t initialStock = controller.getPile(core::PileGroup::Stock, 0).size();
    EXPECT_TRUE(controller.draw());
    EXPECT_EQ(controller.getPile(core::PileGroup::Stock, 0).size(), initialStock - 1);
    EXPECT_EQ(controller.getPile(core::PileGroup::Waste, 0).size(), 1u);

    EXPECT_TRUE(controller.undo());
    EXPECT_EQ(controller.getPile(core::PileGroup::Stock, 0).size(), initialStock);
    EXPECT_TRUE(controller.getPile(core::PileGroup::Waste, 0).isEmpty());
}

TEST(KlondikeControllerTest, CannotAutoCompleteAtGameStart)
{
    core::KlondikeController controller;
    controller.startGame();

    EXPECT_FALSE(controller.canAutoComplete());
    EXPECT_FALSE(controller.autoCompleteStep());
}

TEST(KlondikeControllerTest, FoundationToTableauRejectsEmptyFoundation)
{
    core::KlondikeController controller;
    controller.startGame();

    core::GameMove move(core::PileGroup::Foundation, 0, core::PileGroup::Tableau, 0, 1);
    EXPECT_FALSE(controller.attemptMove(move));
}

TEST(KlondikeControllerTest, AutoCompleteSolvesAlmostWonBoard)
{
    core::KlondikeController controller;
    controller.loadDebugAlmostWonState();

    EXPECT_FALSE(controller.isGameWon());
    EXPECT_TRUE(controller.canAutoComplete());

    int steps = 0;
    while (controller.autoCompleteStep())
    {
        ++steps;
        ASSERT_LE(steps, 52); // Guard against infinite loops
    }

    EXPECT_EQ(steps, 12); // 4 suits * (J, Q, K)
    EXPECT_TRUE(controller.isGameWon());
    EXPECT_FALSE(controller.canAutoComplete());
}

TEST(KlondikeControllerTest, ScoreUpdatesAndRestoresOnUndo)
{
    core::KlondikeController controller;
    controller.loadDebugAlmostWonState();

    EXPECT_EQ(controller.getScore(), 0);

    // One Tableau -> Foundation auto-complete step should award +10
    EXPECT_TRUE(controller.autoCompleteStep());
    EXPECT_EQ(controller.getScore(), 10);

    // Undoing must revert the score back to 0
    EXPECT_TRUE(controller.undo());
    EXPECT_EQ(controller.getScore(), 0);
}

TEST(KlondikeControllerTest, AutoCompleteAwardsFullEndgameScore)
{
    core::KlondikeController controller;
    controller.loadDebugAlmostWonState();

    while (controller.autoCompleteStep())
    {
    }

    // 12 face cards moved from Tableau to Foundation = 12 * 10 = 120
    EXPECT_EQ(controller.getScore(), 120);
}

TEST(KlondikeControllerTest, MoveCountIncrementsAndRestoresOnUndo)
{
    core::KlondikeController controller;
    controller.startGame();

    EXPECT_EQ(controller.getMoveCount(), 0);

    EXPECT_TRUE(controller.draw());
    EXPECT_EQ(controller.getMoveCount(), 1);

    EXPECT_TRUE(controller.undo());
    EXPECT_EQ(controller.getMoveCount(), 0);
}

TEST(KlondikeControllerTest, RedoRestoresUndoneState)
{
    core::KlondikeController controller;
    controller.loadDebugAlmostWonState();

    EXPECT_FALSE(controller.redo()); // Nothing to redo initially

    EXPECT_TRUE(controller.autoCompleteStep());
    EXPECT_EQ(controller.getScore(), 10);
    EXPECT_EQ(controller.getMoveCount(), 1);

    EXPECT_TRUE(controller.undo());
    EXPECT_EQ(controller.getScore(), 0);
    EXPECT_EQ(controller.getMoveCount(), 0);

    EXPECT_TRUE(controller.redo());
    EXPECT_EQ(controller.getScore(), 10);
    EXPECT_EQ(controller.getMoveCount(), 1);
}

TEST(KlondikeControllerTest, NewMoveClearsRedoStack)
{
    core::KlondikeController controller;
    controller.startGame();

    EXPECT_TRUE(controller.draw());
    EXPECT_TRUE(controller.undo());

    // Making a new move after undo must invalidate the redo stack
    EXPECT_TRUE(controller.draw());
    EXPECT_FALSE(controller.redo());
}

TEST(KlondikeControllerTest, Draw3DrawsThreeCardsAndUndoesAtomically)
{
    core::KlondikeController controller;
    controller.setDrawCount(3);

    EXPECT_EQ(controller.getDrawCount(), 3);
    size_t initialStock = controller.getPile(core::PileGroup::Stock, 0).size();

    EXPECT_TRUE(controller.draw());
    EXPECT_EQ(controller.getPile(core::PileGroup::Stock, 0).size(), initialStock - 3);
    EXPECT_EQ(controller.getPile(core::PileGroup::Waste, 0).size(), 3);
    EXPECT_EQ(controller.getMoveCount(), 1);

    // Atomic undo must return all 3 cards to the Stock in one step
    EXPECT_TRUE(controller.undo());
    EXPECT_EQ(controller.getPile(core::PileGroup::Stock, 0).size(), initialStock);
    EXPECT_EQ(controller.getPile(core::PileGroup::Waste, 0).size(), 0);
    EXPECT_EQ(controller.getMoveCount(), 0);
}

TEST(KlondikeControllerTest, Draw3HandlesPartialStockGracefully)
{
    core::KlondikeController controller;
    controller.setDrawCount(3);

    // Default Klondike stock has 24 cards (divisible by 3).
    // Verify we can draw all 8 times cleanly without crashing, then recycle.
    for (int i = 0; i < 8; ++i)
    {
        EXPECT_TRUE(controller.draw());
    }
    EXPECT_EQ(controller.getPile(core::PileGroup::Stock, 0).size(), 0);
    EXPECT_EQ(controller.getPile(core::PileGroup::Waste, 0).size(), 24);
}

TEST(KlondikeControllerTest, Draw3WithFewerThanThreeCardsInStockDrawsRemaining)
{
    core::KlondikeBoard board;
    while (!board.getStock().isEmpty())
    {
        board.getStock().removeCard();
    }
    board.getStock().addCard(core::Card(core::Rank::Ace, core::Suit::Spades, false));
    board.getStock().addCard(core::Card(core::Rank::Two, core::Suit::Hearts, false));

    core::KlondikeController controller;
    controller.setDrawCount(3);
    controller.setBoard(board);

    EXPECT_TRUE(controller.draw());
    EXPECT_EQ(controller.getPile(core::PileGroup::Stock, 0).size(), 0);
    EXPECT_EQ(controller.getPile(core::PileGroup::Waste, 0).size(), 2);
    EXPECT_EQ(controller.getMoveCount(), 1);

    // Atomic undo must restore both cards back to Stock
    EXPECT_TRUE(controller.undo());
    EXPECT_EQ(controller.getPile(core::PileGroup::Stock, 0).size(), 2);
    EXPECT_EQ(controller.getPile(core::PileGroup::Waste, 0).size(), 0);
    EXPECT_EQ(controller.getMoveCount(), 0);
}

TEST(KlondikeControllerTest, HintPrioritizesFoundationOverTableau)
{
    core::KlondikeController controller;
    controller.loadDebugAlmostWonState();

    auto hint = controller.getHint();
    ASSERT_TRUE(hint.has_value());
    EXPECT_EQ(hint->destGroup, core::PileGroup::Foundation);
}

TEST(KlondikeControllerTest, HintIgnoresPointlessKingToEmptyColumnLoop)
{
    core::KlondikeBoard board;
    // Empty all piles so only a single face-up King sits at index 0 of Tableau 0
    while (!board.getStock().isEmpty())
        board.getStock().removeCard();
    for (int i = 0; i < 7; ++i)
    {
        while (!board.getTableaus()[i].isEmpty())
            board.getTableaus()[i].removeCard();
    }
    board.getTableaus()[0].addCard(core::Card(core::Rank::King, core::Suit::Spades, true));

    core::KlondikeController controller;
    controller.setBoard(board);

    // Moving King from Tableau 0 (index 0) to empty Tableau 1 is a useless loop
    EXPECT_FALSE(controller.getHint().has_value());
}