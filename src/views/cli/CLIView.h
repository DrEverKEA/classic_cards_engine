/**
 * @file CLIView.h
 * @brief Defines the Command Line Interface (CLI) view for card games conforming to IGameController.
 *
 * @copyright Copyright (c) 2026. All rights reserved.
 *            This project is released under the MIT License.
 */

#pragma once

#include <string> // for string

namespace core
{
    class Card;
    class IGameController;
} // namespace core

namespace cli
{

    // Text-based terminal View in the MVC architecture.
    // Queries IGameController dynamically for active pile groups, metadata, and moves,
    // rendering the board with ANSI color codes and dispatching text commands.
    class CLIView
    {
    public:
        // Constructs the CLI view attached to a game controller.
        explicit CLIView(core::IGameController &controller);

        // Starts the main text-based game loop.
        void run();

    private:
        core::IGameController &controller_;
        bool autoCompleteDeclined_ = false; // Avoids re-prompting if the player declines auto-complete

        void renderBoard() const;
        std::string formatCard(const core::Card &card) const;
        void printMenu() const;
        void printCompactMenu() const;
        void runAutoComplete();
        void showHint() const;

        void processCommand(const std::string &command);
    };
} // namespace cli