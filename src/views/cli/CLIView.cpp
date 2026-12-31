/**
 * @file CLIView.cpp
 * @brief Implementation of the text-based CLI View for card games conforming to IGameController.
 *
 * @copyright Copyright (c) 2026. All rights reserved.
 *            This project is released under the MIT License.
 */

#include "CLIView.h"
#include <algorithm>              // for min
#include <chrono>                 // for milliseconds
#include <cstddef>                // for size_t
#include <iostream>               // for cout, cin, flush
#include <optional>               // for optional
#include <sstream>                // for stringstream
#include <string>                 // for string, getline, to_string
#include <thread>                 // for sleep_for
#include <vector>                 // for vector
#include "core/Card.h"            // for Card, Rank, Suit
#include "core/IGameController.h" // for IGameController, PileGroup, GameMove
#include "core/Pile.h"            // for Pile

namespace
{
    std::string formatPileRef(core::PileGroup group, int index)
    {
        switch (group)
        {
        case core::PileGroup::Stock:
            return "Stock";
        case core::PileGroup::Waste:
            return "Waste";
        case core::PileGroup::Foundation:
            return "F" + std::to_string(index);
        case core::PileGroup::Tableau:
            return "T" + std::to_string(index);
        default:
            return "Pile(" + std::to_string(index) + ")";
        }
    }
} // anonymous namespace

namespace cli
{

    CLIView::CLIView(core::IGameController &controller) : controller_(controller) {}

    std::string CLIView::formatCard(const core::Card &card) const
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

    void CLIView::renderBoard() const
    {
        std::cout << "\n==================================================\n";
        std::cout << " " << controller_.getGameTitle();

        const std::string modeLabel = controller_.getModeLabel();
        if (!modeLabel.empty())
        {
            std::cout << "  |  " << modeLabel;
        }

        std::cout << "\n Score: " << controller_.getScore()
                  << "  |  Moves: " << controller_.getMoveCount() << "\n";
        std::cout << "--------------------------------------------------\n";

        // --- Stock & Waste (only if present in active game) ---
        const bool hasStock = controller_.hasPileGroup(core::PileGroup::Stock) &&
                              controller_.getPileCount(core::PileGroup::Stock) > 0;
        const bool hasWaste = controller_.hasPileGroup(core::PileGroup::Waste) &&
                              controller_.getPileCount(core::PileGroup::Waste) > 0;

        if (hasStock || hasWaste)
        {
            if (hasStock)
            {
                const core::Pile &stock = controller_.getPile(core::PileGroup::Stock, 0);
                std::cout << "Stock: " << (stock.isEmpty() ? "[   ]" : "[XXX]")
                          << " (" << stock.size() << ")   ";
            }

            if (hasWaste)
            {
                const core::Pile &waste = controller_.getPile(core::PileGroup::Waste, 0);
                const auto &wasteCards = waste.getCards();
                std::cout << "Waste: ";
                if (wasteCards.empty())
                {
                    std::cout << "[   ]";
                }
                else
                {
                    const std::size_t maxVisible = (controller_.getDrawCount() == 3) ? 3u : 1u;
                    const std::size_t visibleCount = std::min(wasteCards.size(), maxVisible);
                    const std::size_t startIdx = wasteCards.size() - visibleCount;

                    for (std::size_t i = 0; i < visibleCount; ++i)
                    {
                        std::cout << formatCard(wasteCards[startIdx + i]);
                        if (i + 1 < visibleCount)
                            std::cout << " ";
                    }
                    if (visibleCount > 1)
                        std::cout << " <- top";
                }
            }
            std::cout << "\n\n";
        }

        // --- Foundations ---
        if (controller_.hasPileGroup(core::PileGroup::Foundation))
        {
            std::cout << "Foundations:\n";
            const int foundationCount = controller_.getPileCount(core::PileGroup::Foundation);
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
        }

        // --- Tableaus ---
        if (controller_.hasPileGroup(core::PileGroup::Tableau))
        {
            std::cout << "Tableaus:\n";
            const int tableauCount = controller_.getPileCount(core::PileGroup::Tableau);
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
                    const auto &cards = tableau.getCards();
                    for (const auto &card : cards)
                    {
                        std::cout << formatCard(card) << " ";
                    }
                }
                std::cout << "\n";
            }
        }
        std::cout << "==================================================\n";
    }

    void CLIView::printMenu() const
    {
        const bool hasStock = controller_.hasPileGroup(core::PileGroup::Stock);
        const bool hasWaste = controller_.hasPileGroup(core::PileGroup::Waste);
        const bool hasFoundation = controller_.hasPileGroup(core::PileGroup::Foundation);
        const bool hasTableau = controller_.hasPileGroup(core::PileGroup::Tableau);

        std::cout << "Commands:\n";
        if (hasStock)
            std::cout << "  d  ---------------- Draw from Stock to Waste\n";
        if (hasWaste && hasTableau)
            std::cout << "  w t <T>  ---------- Move Waste to Tableau (e.g., w t 0)\n";
        if (hasWaste && hasFoundation)
            std::cout << "  w f <F>  ---------- Move Waste to Foundation (e.g., w f 0)\n";
        if (hasTableau && hasFoundation)
            std::cout << "  t f <T> <F>  ------ Move Tableau to Foundation (e.g., t f 0 1)\n";
        if (hasTableau)
            std::cout << "  t t <S> <D> [N]  -- Move [N] cards (default 1) Tableau <S> -> <D>\n";
        if (hasFoundation && hasTableau)
            std::cout << "  f t <F> <T>  ------ Move Foundation to Tableau (e.g., f t 0 2)\n";

        std::cout << "  h  ---------------- Show a hint\n"
                  << "  u / z  ------------ Undo last move\n"
                  << "  y  ---------------- Redo last undone move\n";

        if (controller_.supportsDrawMode())
            std::cout << "  m  ---------------- Toggle Draw-1 / Draw-3 mode (resets game)\n";
        if (controller_.canAutoComplete())
            std::cout << "  a  ---------------- Run Auto-Complete\n";

        std::cout << "  r  ---------------- Restart with a new game\n"
                  << "  q  ---------------- Quit\n";
    }

    void CLIView::printCompactMenu() const
    {
        const bool hasStock = controller_.hasPileGroup(core::PileGroup::Stock);
        const bool hasWaste = controller_.hasPileGroup(core::PileGroup::Waste);
        const bool hasFoundation = controller_.hasPileGroup(core::PileGroup::Foundation);
        const bool hasTableau = controller_.hasPileGroup(core::PileGroup::Tableau);

        std::cout << "Moves:   ";
        bool first = true;
        auto appendMove = [&](const char *label)
        {
            if (!first)
                std::cout << " | ";
            std::cout << label;
            first = false;
        };

        if (hasStock)
            appendMove("d");
        if (hasWaste && (hasTableau || hasFoundation))
            appendMove("w t/f");
        if (hasTableau)
            appendMove(hasFoundation ? "t t/f" : "t t");
        if (hasFoundation && hasTableau)
            appendMove("f t");

        std::cout << "\nActions: [h]int [u]ndo [y]redo";
        if (controller_.supportsDrawMode())
            std::cout << " [m]ode";
        if (controller_.canAutoComplete())
            std::cout << " [a]uto";
        std::cout << " [r]eset [?]help [q]uit\n";
    }

    void CLIView::showHint() const
    {
        const std::optional<core::GameMove> hint = controller_.getHint();
        if (!hint.has_value())
        {
            std::cout << "\033[33mHint: No valid moves available.\033[0m\n";
            return;
        }

        if (hint->sourceGroup == core::PileGroup::Stock)
        {
            std::cout << "\033[33mHint: Draw from Stock (command: d)\033[0m\n";
            return;
        }

        std::cout << "\033[33mHint: Move " << hint->cardCount << " card"
                  << (hint->cardCount == 1 ? "" : "s") << " from "
                  << formatPileRef(hint->sourceGroup, hint->sourceIndex) << " -> "
                  << formatPileRef(hint->destGroup, hint->destIndex) << "\033[0m\n";
    }

    void CLIView::runAutoComplete()
    {
        std::cout << "\033[36mAuto-completing...\033[0m\n"
                  << std::flush;
        while (controller_.canAutoComplete() && controller_.autoCompleteStep())
        {
            if (!controller_.isGameWon())
            {
                renderBoard();
                std::cout << std::flush;
                std::this_thread::sleep_for(std::chrono::milliseconds(120));
            }
        }
    }

    void CLIView::processCommand(const std::string &command)
    {
        std::stringstream ss(command);
        std::string action;
        ss >> action;

        if (action.empty())
            return;

        bool success = false;

        if (action == "d" && controller_.hasPileGroup(core::PileGroup::Stock))
        {
            success = controller_.draw();
        }
        else if (action == "w" && controller_.hasPileGroup(core::PileGroup::Waste))
        {
            std::string destType;
            int dest = -1;
            if (ss >> destType >> dest)
            {
                if (destType == "t" && controller_.hasPileGroup(core::PileGroup::Tableau))
                    success = controller_.attemptMove(core::GameMove(core::PileGroup::Waste, 0, core::PileGroup::Tableau, dest));
                else if (destType == "f" && controller_.hasPileGroup(core::PileGroup::Foundation))
                    success = controller_.attemptMove(core::GameMove(core::PileGroup::Waste, 0, core::PileGroup::Foundation, dest));
            }
        }
        else if (action == "t" && controller_.hasPileGroup(core::PileGroup::Tableau))
        {
            std::string destType;
            if (ss >> destType)
            {
                if (destType == "f" && controller_.hasPileGroup(core::PileGroup::Foundation))
                {
                    int src = -1;
                    int dest = -1;
                    if (ss >> src >> dest)
                        success = controller_.attemptMove(core::GameMove(core::PileGroup::Tableau, src, core::PileGroup::Foundation, dest));
                }
                else if (destType == "t")
                {
                    int src = -1;
                    int dest = -1;
                    if (ss >> src >> dest)
                    {
                        int count = 1;
                        if (!(ss >> count))
                            count = 1;
                        success = controller_.attemptMove(core::GameMove(core::PileGroup::Tableau, src, core::PileGroup::Tableau, dest, count));
                    }
                }
            }
        }
        else if (action == "f" &&
                 controller_.hasPileGroup(core::PileGroup::Foundation) &&
                 controller_.hasPileGroup(core::PileGroup::Tableau))
        {
            std::string destType;
            int src = -1;
            int dest = -1;
            if (ss >> destType >> src >> dest && destType == "t")
            {
                success = controller_.attemptMove(core::GameMove(core::PileGroup::Foundation, src, core::PileGroup::Tableau, dest));
            }
        }

        if (!success)
        {
            std::cout << "\033[31mInvalid move or command.\033[0m\n";
        }
    }

    void CLIView::run()
    {
        std::string command;

        while (true)
        {
            renderBoard();

            // Check for win immediately after rendering the board
            if (controller_.isGameWon())
            {
                std::cout << "\n\033[32mCongratulations mate! You finished " << controller_.getGameTitle()
                          << " in " << controller_.getMoveCount() << " moves (Score: "
                          << controller_.getScore() << ")!\033[0m\n";
                std::cout << "Wanna play another one? (y/n): ";

                std::string choice;
                if (!std::getline(std::cin, choice))
                    break;

                if (choice == "y" || choice == "Y")
                {
                    controller_.resetGame();
                    autoCompleteDeclined_ = false;
                    continue;
                }
                break;
            }

            // Offer Auto-Complete once when all cards are uncovered
            if (controller_.canAutoComplete() && !autoCompleteDeclined_)
            {
                std::cout << "\033[36mAll cards revealed! Run Auto-Complete? (y/n): \033[0m";
                std::string choice;
                if (!std::getline(std::cin, choice))
                    break;

                if (choice == "y" || choice == "Y")
                {
                    runAutoComplete();
                    continue;
                }
                autoCompleteDeclined_ = true;
            }

            printCompactMenu();
            std::cout << "\n> ";
            if (!std::getline(std::cin, command))
                break;

            while (command == "?" || command == "help")
            {
                printMenu();
                std::cout << "\n> ";
                if (!std::getline(std::cin, command))
                    return;
            }

            if (command == "q" || command == "quit")
            {
                std::cout << "Thanks for playing!\n";
                break;
            }

            if (command == "r" || command == "restart")
            {
                controller_.resetGame();
                autoCompleteDeclined_ = false;
                continue;
            }

            if (command == "u" || command == "z" || command == "undo")
            {
                if (!controller_.undo())
                {
                    std::cout << "\033[33mNothing to undo.\033[0m\n";
                }
                continue;
            }

            if (command == "y" || command == "redo")
            {
                if (!controller_.redo())
                {
                    std::cout << "\033[33mNothing to redo.\033[0m\n";
                }
                continue;
            }

            if (command == "h" || command == "hint")
            {
                showHint();
                continue;
            }

            if ((command == "m" || command == "mode") && controller_.supportsDrawMode())
            {
                const int nextMode = (controller_.getDrawCount() == 1) ? 3 : 1;
                controller_.setDrawCount(nextMode);
                autoCompleteDeclined_ = false;
                std::cout << "\033[36mSwitched to Draw-" << nextMode << " mode.\033[0m\n";
                continue;
            }

            if ((command == "a" || command == "auto") && controller_.canAutoComplete())
            {
                runAutoComplete();
                continue;
            }

#ifndef NDEBUG
            if (command == "debug")
            {
                controller_.loadDebugAlmostWonState();
                autoCompleteDeclined_ = false;
                std::cout << "\033[36m[DEBUG] Loaded almost-won board for Auto-Complete testing.\033[0m\n";
                continue;
            }
#endif

            processCommand(command);
        }
    }
} // namespace cli