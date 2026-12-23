/**
 * @file KlondikeController.cpp
 * @brief Implementation of the MVC Controller and move execution logic.
 *
 * @copyright Copyright (c) 2026. All rights reserved.
 *            This project is released under the MIT License.
 */

#include "games/klondike/KlondikeController.h"
#include <array>                          // for array
#include <vector>                         // for vector
#include "core/Card.h"                    // for Card
#include "games/klondike/KlondikeRules.h" // for KlondikeRules
#include "core/Pile.h"                    // for Pile
#include <stdexcept>
#include "core/IGameController.h" // for GameMove, PileGroup
#include <utility>
#include <algorithm> // for std::max
#include <optional>  // for optional, nullopt, nullopt_t

namespace core
{
    void KlondikeController::addScore(int delta)
    {
        score_ = std::max(0, score_ + delta);
    }

    void KlondikeController::startGame()
    {
        board_ = KlondikeBoard();
        score_ = 0;
        moveCount_ = 0;
        history_.clear();
        redoStack_.clear();
    }

    void KlondikeController::resetGame()
    {
        board_ = KlondikeBoard();
        score_ = 0;
        moveCount_ = 0;
        history_.clear();
        redoStack_.clear();
    }

    void KlondikeController::setBoard(const KlondikeBoard &board)
    {
        board_ = board;
        score_ = 0;
        moveCount_ = 0;
        history_.clear();
        redoStack_.clear();
    }

    bool KlondikeController::undo()
    {
        if (history_.empty())
            return false;

        redoStack_.push_back(GameState{board_, score_, moveCount_});

        board_ = history_.back().board;
        score_ = history_.back().score;
        moveCount_ = history_.back().moveCount;
        history_.pop_back();
        return true;
    }

    bool KlondikeController::redo()
    {
        if (redoStack_.empty())
            return false;

        history_.push_back(GameState{board_, score_, moveCount_});

        board_ = redoStack_.back().board;
        score_ = redoStack_.back().score;
        moveCount_ = redoStack_.back().moveCount;
        redoStack_.pop_back();
        return true;
    }

    bool KlondikeController::isGameWon() const
    {
        // // --- TEMPORARY DEV HACK To TEST WIN STATE ---
        // // Win the game the moment the first Foundation has at least 1 card on it
        // if (board_.getFoundations()[0].size() >= 1) {
        //     return true;
        // }
        // return false;
        for (int i = 0; i < 4; ++i)
        {
            if (board_.getFoundations()[i].size() != 13)
            {
                return false;
            }
        }
        return true;
    }

    bool KlondikeController::draw()
    {
        Pile &stock = board_.getStock();
        Pile &waste = board_.getWaste();
        GameState snapshot{board_, score_, moveCount_};

        if (!stock.isEmpty())
        {
            for (int i = 0; i < drawCount_ && !stock.isEmpty(); ++i)
            {
                Card drawn = stock.removeCard();
                drawn.flip(); // Face up in the waste pile
                waste.addCard(drawn);
            }

            ++moveCount_;
            history_.push_back(std::move(snapshot));
            redoStack_.clear();
            return true;
        }
        else if (!waste.isEmpty())
        {

            while (!waste.isEmpty())
            {
                // Recycle waste back into stock
                Card recycled = waste.removeCard();
                recycled.flip(); // Face down in the stock
                stock.addCard(recycled);
            }
            // Classic Klondike: -100 in Draw-1, -20 in Draw-3
            addScore(drawCount_ == 3 ? -20 : -100);
            ++moveCount_;
            history_.push_back(std::move(snapshot));
            redoStack_.clear();
            return true;
        }
        return false; // Both are empty
    }

    bool KlondikeController::hasPileGroup(PileGroup group) const
    {
        return group == PileGroup::Tableau ||
               group == PileGroup::Foundation ||
               group == PileGroup::Stock ||
               group == PileGroup::Waste;
    }

    int KlondikeController::getPileCount(PileGroup group) const
    {
        switch (group)
        {
        case PileGroup::Tableau:
            return 7;
        case PileGroup::Foundation:
            return 4;
        case PileGroup::Stock:
            return 1;
        case PileGroup::Waste:
            return 1;
        default:
            return 0;
        }
    }

    const Pile &KlondikeController::getPile(PileGroup group, int index) const
    {
        switch (group)
        {
        case PileGroup::Tableau:
            return board_.getTableaus()[index];
        case PileGroup::Foundation:
            return board_.getFoundations()[index];
        case PileGroup::Stock:
            return board_.getStock();
        case PileGroup::Waste:
            return board_.getWaste();
        default:
            throw std::out_of_range("Invalid PileGroup requested!");
        }
    }

    bool KlondikeController::canAutoComplete() const
    {
        if (isGameWon())
            return false;

        if (!board_.getStock().isEmpty() || !board_.getWaste().isEmpty())
            return false;

        for (int i = 0; i < 7; ++i)
        {
            for (const Card &card : board_.getTableaus()[i].getCards())
            {
                if (!card.isFaceUp())
                    return false;
            }
        }

        return true;
    }

    bool KlondikeController::autoCompleteStep()
    {
        if (!canAutoComplete())
            return false;

        for (int t = 0; t < 7; ++t)
        {
            const Pile &tableau = board_.getTableaus()[t];
            if (tableau.isEmpty())
                continue;

            for (int f = 0; f < 4; ++f)
            {
                GameMove move(PileGroup::Tableau, t, PileGroup::Foundation, f, 1);
                if (attemptMove(move))
                {
                    return true; // Moved one card; return so the View can render the frame
                }
            }
        }

        return false;
    }

    bool KlondikeController::attemptMove(const GameMove &move)
    {
        GameState snapshot{board_, score_, moveCount_};

        // Waste -> Tableau
        if (move.sourceGroup == PileGroup::Waste && move.destGroup == PileGroup::Tableau)
        {
            if (board_.getWaste().isEmpty())
                return false;
            if (move.destIndex < 0 || move.destIndex >= 7)
                return false;

            const Card &topCard = board_.getWaste().getTopCard();
            if (KlondikeRules::canMoveToTableau(topCard, board_.getTableaus()[move.destIndex]))
            {
                board_.getTableaus()[move.destIndex].addCard(board_.getWaste().removeCard());
                addScore(5);
                ++moveCount_;
                history_.push_back(std::move(snapshot));
                redoStack_.clear();
                return true;
            }
        }

        // Waste -> Foundation
        if (move.sourceGroup == PileGroup::Waste && move.destGroup == PileGroup::Foundation)
        {
            if (board_.getWaste().isEmpty())
                return false;
            if (move.destIndex < 0 || move.destIndex >= 4)
                return false;

            const Card &topCard = board_.getWaste().getTopCard();
            if (KlondikeRules::canMoveToFoundation(topCard, board_.getFoundations()[move.destIndex]))
            {
                board_.getFoundations()[move.destIndex].addCard(board_.getWaste().removeCard());
                addScore(10);
                ++moveCount_;
                history_.push_back(std::move(snapshot));
                redoStack_.clear();
                return true;
            }
        }

        // Tableau -> Foundation
        if (move.sourceGroup == PileGroup::Tableau && move.destGroup == PileGroup::Foundation)
        {
            if (move.sourceIndex < 0 || move.sourceIndex >= 7)
                return false;
            if (move.destIndex < 0 || move.destIndex >= 4)
                return false;

            Pile &sourcePile = board_.getTableaus()[move.sourceIndex];
            if (sourcePile.isEmpty())
                return false;

            const Card &topCard = sourcePile.getTopCard();
            if (KlondikeRules::canMoveToFoundation(topCard, board_.getFoundations()[move.destIndex]))
            {
                board_.getFoundations()[move.destIndex].addCard(sourcePile.removeCard());
                // Auto-flip newly exposed card
                if (!sourcePile.isEmpty() && !sourcePile.getTopCard().isFaceUp())
                {
                    Card flipped = sourcePile.removeCard();
                    flipped.flip();
                    sourcePile.addCard(flipped);
                    addScore(5);
                }
                addScore(10);
                ++moveCount_;
                history_.push_back(std::move(snapshot));
                redoStack_.clear();
                return true;
            }
        }

        // Tableau -> Tableau (Multi-card)
        if (move.sourceGroup == PileGroup::Tableau && move.destGroup == PileGroup::Tableau)
        {
            if (move.sourceIndex < 0 || move.sourceIndex >= 7)
                return false;
            if (move.destIndex < 0 || move.destIndex >= 7)
                return false;
            if (move.sourceIndex == move.destIndex)
                return false;

            Pile &sourcePile = board_.getTableaus()[move.sourceIndex];
            Pile &destPile = board_.getTableaus()[move.destIndex];

            if (sourcePile.size() < move.cardCount)
                return false;

            // Reading is fine because getCards() returns a const reference
            const Card &baseMovingCard = sourcePile.getCards()[sourcePile.size() - move.cardCount];
            if (!baseMovingCard.isFaceUp())
                return false;

            if (KlondikeRules::canMoveToTableau(baseMovingCard, destPile))
            {
                std::vector<Card> movingCards = sourcePile.removeCards(move.cardCount);

                for (const Card &c : movingCards)
                {
                    destPile.addCard(c);
                }

                if (!sourcePile.isEmpty() && !sourcePile.getTopCard().isFaceUp())
                {
                    Card flipped = sourcePile.removeCard();
                    flipped.flip();
                    sourcePile.addCard(flipped);
                }
                addScore(5);
                ++moveCount_;
                history_.push_back(std::move(snapshot));
                redoStack_.clear();
                return true;
            }
        }

        // Foundation -> Tableau
        if (move.sourceGroup == PileGroup::Foundation && move.destGroup == PileGroup::Tableau)
        {
            if (move.sourceIndex < 0 || move.sourceIndex >= 4)
                return false;
            if (move.destIndex < 0 || move.destIndex >= 7)
                return false;

            Pile &sourcePile = board_.getFoundations()[move.sourceIndex];
            if (sourcePile.isEmpty())
                return false;

            const Card &topCard = sourcePile.getTopCard();
            if (KlondikeRules::canMoveToTableau(topCard, board_.getTableaus()[move.destIndex]))
            {
                board_.getTableaus()[move.destIndex].addCard(sourcePile.removeCard());
                addScore(-15);
                ++moveCount_;
                history_.push_back(std::move(snapshot));
                redoStack_.clear();
                return true;
            }
        }

        return false;
    }

    void KlondikeController::setDrawCount(int count)
    {
        int validCount = (count == 3) ? 3 : 1;
        if (drawCount_ != validCount)
        {
            drawCount_ = validCount;
            resetGame();
        }
    }

    std::optional<GameMove> KlondikeController::getHint() const
    {
        if (isGameWon())
            return std::nullopt;

        const auto &waste = board_.getWaste();
        const auto &tableaus = board_.getTableaus();
        const auto &foundations = board_.getFoundations();

        // --- TIER 1: Move to Foundation (Tableau or Waste) ---
        for (int t = 0; t < 7; ++t)
        {
            const auto &tab = tableaus[t];
            if (tab.isEmpty())
                continue;
            const Card &topCard = tab.getTopCard();
            for (int f = 0; f < 4; ++f)
            {
                if (KlondikeRules::canMoveToFoundation(topCard, foundations[f]))
                {
                    return GameMove(PileGroup::Tableau, t, PileGroup::Foundation, f, 1);
                }
            }
        }

        if (!waste.isEmpty())
        {
            const Card &topCard = waste.getTopCard();
            for (int f = 0; f < 4; ++f)
            {
                if (KlondikeRules::canMoveToFoundation(topCard, foundations[f]))
                {
                    return GameMove(PileGroup::Waste, 0, PileGroup::Foundation, f, 1);
                }
            }
        }

        // --- TIER 2: Tableau -> Tableau that reveals a face-down card ---
        for (int src = 0; src < 7; ++src)
        {
            const auto &cards = tableaus[src].getCards();
            if (cards.empty())
                continue;

            // Find the lowest (first) face-up card in this column
            int firstFaceUpIdx = -1;
            for (int i = 0; i < static_cast<int>(cards.size()); ++i)
            {
                if (cards[i].isFaceUp())
                {
                    firstFaceUpIdx = i;
                    break;
                }
            }

            // Only Tier 2 if there is actually a face-down card underneath to reveal
            if (firstFaceUpIdx <= 0)
                continue;

            const Card &movingCard = cards[firstFaceUpIdx];
            int count = static_cast<int>(cards.size()) - firstFaceUpIdx;

            for (int dst = 0; dst < 7; ++dst)
            {
                if (src == dst)
                    continue;
                if (KlondikeRules::canMoveToTableau(movingCard, tableaus[dst]))
                {
                    return GameMove(PileGroup::Tableau, src, PileGroup::Tableau, dst, count);
                }
            }
        }

        // --- TIER 3: Waste -> Tableau ---
        if (!waste.isEmpty())
        {
            const Card &topCard = waste.getTopCard();
            for (int dst = 0; dst < 7; ++dst)
            {
                if (KlondikeRules::canMoveToTableau(topCard, tableaus[dst]))
                {
                    return GameMove(PileGroup::Waste, 0, PileGroup::Tableau, dst, 1);
                }
            }
        }

        // --- TIER 4: Meaningful Tableau -> Tableau (frees a column, no King-to-empty loop) ---
        for (int src = 0; src < 7; ++src)
        {
            const auto &cards = tableaus[src].getCards();
            if (cards.empty() || !cards[0].isFaceUp())
                continue;

            const Card &baseCard = cards[0];
            int count = static_cast<int>(cards.size());

            for (int dst = 0; dst < 7; ++dst)
            {
                if (src == dst)
                    continue;
                const auto &dstTab = tableaus[dst];

                // Anti-loop guard: never move a King from an empty base to another empty column
                if (baseCard.getRank() == Rank::King && dstTab.isEmpty())
                    continue;

                if (KlondikeRules::canMoveToTableau(baseCard, dstTab))
                {
                    return GameMove(PileGroup::Tableau, src, PileGroup::Tableau, dst, count);
                }
            }
        }

        // --- TIER 5: Stock Draw / Recycle Fallback ---
        if (!board_.getStock().isEmpty() || !waste.isEmpty())
        {
            return GameMove(PileGroup::Stock, 0, PileGroup::Waste, 0, 1);
        }

        return std::nullopt;
    }

#ifndef NDEBUG
    void KlondikeController::loadDebugAlmostWonState()
    {
        KlondikeBoard debugBoard;

        // Clear all piles from the default deal
        while (!debugBoard.getStock().isEmpty())
            debugBoard.getStock().removeCard();
        while (!debugBoard.getWaste().isEmpty())
            debugBoard.getWaste().removeCard();

        for (int i = 0; i < 4; ++i)
            while (!debugBoard.getFoundations()[i].isEmpty())
                debugBoard.getFoundations()[i].removeCard();
        for (int i = 0; i < 7; ++i)
            while (!debugBoard.getTableaus()[i].isEmpty())
                debugBoard.getTableaus()[i].removeCard();

        const Suit suits[4] = {Suit::Hearts, Suit::Diamonds, Suit::Clubs, Suit::Spades};

        for (int s = 0; s < 4; ++s)
        {
            // Place Ace (1) through 10 on each Foundation
            for (int r = 1; r <= 10; ++r)
            {
                Card c(static_cast<Rank>(r), suits[s]);
                if (!c.isFaceUp())
                    c.flip();
                debugBoard.getFoundations()[s].addCard(c);
            }

            // Place K, Q, J face-up on Tableau columns 0..3 (so J is on top and moves first)
            for (int r = 13; r >= 11; --r)
            {
                Card c(static_cast<Rank>(r), suits[s]);
                if (!c.isFaceUp())
                    c.flip();
                debugBoard.getTableaus()[s].addCard(c);
            }
        }

        setBoard(debugBoard);
    }
#endif
} // namespace core