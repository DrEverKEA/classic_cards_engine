/**
 * @file KlondikeController.h
 * @brief Defines the Controller facade for the Klondike game.
 *
 * @copyright Copyright (c) 2026. All rights reserved.
 *            This project is released under the MIT License.
 */

#pragma once

#include "../../core/IGameController.h"   // for IGameController
#include "games/klondike/KlondikeBoard.h" // for KlondikeBoard
#include "core/HistoryStack.h"
#include <string>

namespace core
{

    // The primary API for interacting with a game of Klondike Solitaire.
    // Acts as the Controller in the MVC architecture. It translates external
    // user intents into physical moves on the KlondikeBoard, validating all actions
    // against the KlondikeRules before execution.
    class KlondikeController : public core::IGameController
    {
    public:
        KlondikeController() = default;

        // --------------------------------------------------------------------
        // Lifecycle Management
        // --------------------------------------------------------------------
        void startGame() override;       // Shuffles and deals a new game.
        void resetGame() override;       // Restarts the current game with the exact same initial shuffle.
        bool isGameWon() const override; // Checks if the victory condition has been met.

        // --------------------------------------------------------------------
        // Action Routing
        // --------------------------------------------------------------------
        bool attemptMove(const GameMove &move) override; // Attempts to execute a move requested by the View.
        bool draw() override;                            // Specialized action for games with a drawable stock.
        bool undo() override;                            // Reverts the board, score, and move count to the previous state.
        bool redo() override;                            // Reapplies the most recently undone game state.
        bool autoCompleteStep() override;                // Executes a single automated move toward completing the game.
        void setDrawCount(int count) override;           // Configures how many cards are drawn from the stock per action (e.g., 1 or 3).

        // --------------------------------------------------------------------
        // State Interrogation (Read-Only)
        // --------------------------------------------------------------------
        bool hasPileGroup(PileGroup group) const override;              // Checks if the specific game utilizes a particular pile group.
        int getPileCount(PileGroup group) const override;               // Retrieves the number of piles within a specific group.
        const Pile &getPile(PileGroup group, int index) const override; // Fetches a read-only reference to a specific pile for rendering.
        bool canAutoComplete() const override;                          // Checks if all remaining cards can be automatically moved to foundations.
        int getScore() const override { return score_; }                // Retrieves the player's current score.
        int getMoveCount() const override { return moveCount_; }        // Retrieves the total number of valid moves made in the current game.
        int getDrawCount() const override { return drawCount_; }        // Retrieves the active stock draw count (defaults to Draw-1).
        std::optional<GameMove> getHint() const override;               // Computes the highest-priority legal move for the current board.
        std::string getGameTitle() const override { return "Klondike Solitaire"; }
        bool supportsDrawMode() const override { return true; }
        std::string getModeLabel() const override { return "Mode: Draw-" + std::to_string(drawCount_); }

        // --------------------------------------------------------------------
        // State Injection & Debug Utilities
        // --------------------------------------------------------------------
        void setBoard(const KlondikeBoard &board); // Injects a specific board state and resets score, moves, and history (for testing).
#ifndef NDEBUG
        void loadDebugAlmostWonState() override; // Loads a deterministic almost-won board for rapid Auto-Complete QA (Debug builds only).
#endif

    private:
        // The controller owns and manipulates the physical board
        struct GameState
        {
            KlondikeBoard board;
            int score;
            int moveCount;
        };

        void addScore(int delta);

        KlondikeBoard board_;
        int score_ = 0;
        int moveCount_ = 0;
        HistoryStack<GameState> history_; // Manages atomic undo/redo snapshots and timeline branching
        int drawCount_ = 1;               // 1 for Draw-1, 3 for Draw-3
    };

} // namespace core