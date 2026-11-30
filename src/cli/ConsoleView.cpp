/**
 * @file ConsoleView.cpp
 * @brief Implementation of the text-based CLI for Klondike Solitaire.
 *
 * @copyright Copyright (c) 2026. All rights reserved.
 *            This project is released under the MIT License.
 */

#include "ConsoleView.h"
#include <iostream>               // for basic_ostream, operator<<, basic_ist...
#include <sstream>                // for basic_stringstream
#include <vector>                 // for vector
#include "core/Card.h"            // for Card, Rank, Suit
#include "core/IGameController.h" // for IGameController, PileGroup, GameMove
#include "core/Pile.h"            // for Pile

namespace cli
{

    ConsoleView::ConsoleView(core::IGameController &controller) : controller_(controller) {}

    std::string ConsoleView::formatCard(const core::Card &card) const
    {
        if (!card.isFaceUp())
        {
            return "[???]";
        }

        std::string rankStr;
        switch (card.getRank())
        {
        case core::Rank::Ace:
            rankStr = "A";
            break;
        case core::Rank::Jack:
            rankStr = "J";
            break;
        case core::Rank::Queen:
            rankStr = "Q";
            break;
        case core::Rank::King:
            rankStr = "K";
            break;
        default:
            rankStr = std::to_string(static_cast<int>(card.getRank()));
            break;
        }

        std::string suitStr;
        std::string colorCode = "\033[0m"; // Default (Black)
        switch (card.getSuit())
        {
        case core::Suit::Hearts:
            suitStr = "\u2665";
            colorCode = "\033[31m";
            break; // Red
        case core::Suit::Diamonds:
            suitStr = "\u2666";
            colorCode = "\033[31m";
            break; // Red
        case core::Suit::Clubs:
            suitStr = "\u2663";
            break;
        case core::Suit::Spades:
            suitStr = "\u2660";
            break;
        }

        return colorCode + "[" + rankStr + suitStr + "]\033[0m";
    }

    void ConsoleView::renderBoard() const
    {
        std::cout << "\n========================================\n";

        // Draw Stock and Waste (Index 0 because there is only one of each)
        const core::Pile &stock = controller_.getPile(core::PileGroup::Stock, 0);
        std::cout << "Stock: " << (stock.isEmpty() ? "[   ]" : "[XXX]")
                  << " (" << stock.size() << ")   ";

        const core::Pile &waste = controller_.getPile(core::PileGroup::Waste, 0);
        std::cout << "Waste: ";
        if (waste.isEmpty())
        {
            std::cout << "[   ]";
        }
        else
        {
            std::cout << formatCard(waste.getTopCard());
        }
        std::cout << "\n\n";

        // Draw Foundations
        std::cout << "Foundations:\n";
        int foundationCount = controller_.getPileCount(core::PileGroup::Foundation);
        for (int i = 0; i < foundationCount; ++i)
        {
            const core::Pile &foundation = controller_.getPile(core::PileGroup::Foundation, i);
            std::cout << "F" << i << ": ";
            if (foundation.isEmpty())
                std::cout << "[   ]";
            else
                std::cout << formatCard(foundation.getTopCard());
            std::cout << "  ";
        }
        std::cout << "\n\n";

        // Draw Tableaus (Horizontal layout for CLI simplicity)
        std::cout << "Tableaus:\n";
        int tableauCount = controller_.getPileCount(core::PileGroup::Tableau);
        for (int i = 0; i < tableauCount; ++i)
        {
            const core::Pile &tableau = controller_.getPile(core::PileGroup::Tableau, i);
            std::cout << "T" << i << ": ";
            if (tableau.isEmpty())
            {
                std::cout << "[   ]";
            }
            else
            {
                // Read-only copy of the cards to print them in order
                auto cards = tableau.getCards();
                for (const auto &card : cards)
                {
                    std::cout << formatCard(card) << " ";
                }
            }
            std::cout << "\n";
        }
        std::cout << "========================================\n";
    }

    void ConsoleView::printMenu() const
    {
        std::cout << "Commands:\n"
                  << "  d  --------------- Draw from Stock to Waste\n"
                  << "  w t <T>  --------- Move Waste to Tableau (e.g., w t 0)\n"
                  << "  w f <F>  --------- Move Waste to Foundation (e.g, w f 0)\n"
                  << "  t f <T> <F>  ----- Move Tableau to Foundation (e.g., t f 0 1)\n"
                  << "  t t <S> <D> <N>  - Move <N> cards from Tableau <S> to <D> (e.g., t t 0 1 3)\n"
                  << "  r  --------------- Restart with a new game\n"
                  << "  u  --------------- Undo last move in the game\n"
                  << "  q  --------------- Quit\n";
    }

    void ConsoleView::processCommand(const std::string &command)
    {
        std::stringstream ss(command);
        std::string action;

        ss >> action;

        bool success = false;

        if (action == "d")
        {
            success = controller_.draw();
        }
        else if (action == "w")
        {
            std::string destType;
            int dest;
            if (ss >> destType >> dest)
            {
                if (destType == "t")
                    success = controller_.attemptMove(core::GameMove(core::PileGroup::Waste, 0, core::PileGroup::Tableau, dest));
                else if (destType == "f")
                    success = controller_.attemptMove(core::GameMove(core::PileGroup::Waste, 0, core::PileGroup::Foundation, dest));
            }
        }
        else if (action == "t")
        {
            std::string destType;
            if (ss >> destType)
            {
                if (destType == "f")
                {
                    int src, dest;
                    if (ss >> src >> dest)
                        success = controller_.attemptMove(core::GameMove(core::PileGroup::Tableau, src, core::PileGroup::Foundation, dest));
                }
                else if (destType == "t")
                {
                    int src, dest, count;
                    if (ss >> src >> dest >> count)
                        success = controller_.attemptMove(core::GameMove(core::PileGroup::Tableau, src, core::PileGroup::Tableau, dest, count));
                }
            }
        }

        if (!success && !action.empty())
        {
            std::cout << "\033[31mInvalid move or command.\033[0m\n";
        }
    }

    void ConsoleView::run()
    {
        std::string command;

        while (true)
        {
            renderBoard();

            // Check for win immediately after rendering the board
            if (controller_.isGameWon())
            {
                std::cout << "\n\033[32mCongratulations mate! You finished the game!\033[0m\n";
                std::cout << "Wanna play another one? (y/n): ";

                std::string choice;
                std::getline(std::cin, choice);

                if (choice == "y" || choice == "Y")
                {
                    controller_.startGame(); // Resets the deck, shuffles, and redeals
                    continue;                // Skips the rest of the loop and starts fresh
                }
                else
                {
                    break; // Exits the game loop
                }
            }

            // Only print the menu and ask for a command if the game is NOT won
            printMenu();
            std::cout << "\n> ";
            std::getline(std::cin, command);

            if (command == "q" || command == "quit")
            {
                std::cout << "Thanks for playing!\n";
                break;
            }

            if (command == "r" || command == "restart")
            {
                controller_.startGame();
                continue; // Instantly loops back to the top to render the new board
            }

            if (command == "u" || command == "undo")
            {
                if (!controller_.undo())
                {
                    std::cout << "Nothing to undo.\n";
                }
            }

            processCommand(command);
        }
    }
} // namespace cli