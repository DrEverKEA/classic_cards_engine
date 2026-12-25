/**
 * @file IGameController.h
 * @brief Defines the abstract interface for all Solitaire game variants.
 *
 * @copyright Copyright (c) 2026. All rights reserved.
 *            This project is released under the MIT License.
 */

#pragma once

#include "core/Pile.h"
#include <optional>
#include <string>

namespace core
{
    /**
     * @enum PileGroup
     * @brief Categorizes piles across different Solitaire variations.
     *
     * Not all games use all groups. For example, FreeCell uses FreeCells but no Stock/Waste.
     * The View queries the controller to see which groups are active.
     */
    // strongly typed, scoped enumeration.
    enum class PileGroup
    {
        Tableau,
        Foundation,
        Stock,
        Waste,
        FreeCell
    };

    /**
     * @struct GameMove
     * @brief Standardized data packet for requesting a card move.
     */
    struct GameMove
    {
        PileGroup sourceGroup;
        int sourceIndex;
        PileGroup destGroup;
        int destIndex;
        int cardCount; // Default to 1, useful later for moving multiple cards (Spider/FreeCell)

        GameMove(PileGroup srcGrp, int srcIdx, PileGroup dstGrp, int dstIdx, int count = 1) : sourceGroup(srcGrp), sourceIndex(srcIdx), destGroup(dstGrp), destIndex(dstIdx), cardCount(count) {}
    };

    /**
     * @class IGameController
     * @brief The pure virtual base class defining the Game Engine API.
     */
    class IGameController
    {
    public:
        // Virtual destructor ensures proper cleanup of derived classes
        virtual ~IGameController() = default;

        // --------------------------------------------------------------------
        // Lifecycle Management
        // --------------------------------------------------------------------
        virtual void startGame() = 0;       // Shuffles and deals a new game.
        virtual void resetGame() = 0;       // Restarts the current game with the exact same initial shuffle.
        virtual bool isGameWon() const = 0; // Checks if the victory condition has been met.

        // --------------------------------------------------------------------
        // Action Routing
        // --------------------------------------------------------------------
        virtual bool attemptMove(const GameMove &move) = 0;   // Attempts to execute a move requested by the View.
        virtual bool draw() = 0;                              // Specialized action for games with a drawable stock.
        virtual bool undo() = 0;                              // Reverts the game state to the previous snapshot.
        virtual bool redo() { return false; }                 // Reapplies the most recently undone game state.
        virtual bool autoCompleteStep() { return false; }     // Executes a single automated move toward completing the game.
        virtual void setDrawCount(int count) { (void)count; } // Configures how many cards are drawn from the stock per action (e.g., 1 or 3).

        // --------------------------------------------------------------------
        // State Interrogation (Read-Only)
        // --------------------------------------------------------------------
        virtual bool hasPileGroup(PileGroup group) const = 0;                    // Checks if the specific game utilizes a particular pile group.
        virtual int getPileCount(PileGroup group) const = 0;                     // Retrieves the number of piles within a specific group.
        virtual const Pile &getPile(PileGroup group, int index) const = 0;       // Fetches a read-only reference to a specific pile for rendering.
        virtual bool canAutoComplete() const { return false; }                   // Checks if all remaining cards can be automatically moved to foundations.
        virtual int getScore() const { return 0; }                               // Retrieves the player's current score.
        virtual int getMoveCount() const { return 0; }                           // Retrieves the total number of valid moves made in the current game.
        virtual int getDrawCount() const { return 1; }                           // Retrieves the active stock draw count (defaults to Draw-1).
        virtual std::optional<GameMove> getHint() const { return std::nullopt; } // Computes the highest-priority legal move, if one exists.
        virtual std::string getGameTitle() const { return "Classic Cards"; }     // Display title used by the View (e.g., OS window title).
        virtual bool supportsDrawMode() const { return false; }                  // True if the game supports toggling stock draw counts (e.g., Draw-1 / Draw-3).
        virtual std::string getModeLabel() const { return ""; }                  // Optional HUD mode prefix (empty string omits the prefix).

#ifndef NDEBUG
        // --------------------------------------------------------------------
        // Debug Utilities
        // --------------------------------------------------------------------
        virtual void loadDebugAlmostWonState() {} // Loads a deterministic almost-won board for rapid Auto-Complete QA (Debug builds only).
#endif
    };
} // namespace core