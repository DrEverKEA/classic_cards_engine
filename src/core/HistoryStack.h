/**
 * @file HistoryStack.h
 * @brief Generic Memento-based Undo/Redo history stack with timeline branching.
 *
 * @copyright Copyright (c) 2026. All rights reserved.
 *            This project is released under the MIT License.
 */

#pragma once

#include <cstddef>  // for size_t
#include <optional> // for optional, nullopt
#include <utility>  // for move
#include <vector>   // for vector

namespace core
{
    // Stores previous and undone state snapshots for atomic undo/redo transitions.
    // Pushing a new snapshot clears the redo stack (timeline branching).
    template <typename TState>
    class HistoryStack
    {
    public:
        // Records a pre-move snapshot and invalidates any redo history.
        void push(TState state)
        {
            undoStack_.push_back(std::move(state));
            redoStack_.clear();
        }

        // Moves currentState onto the redo stack and returns the previous snapshot, if any.
        std::optional<TState> undo(TState currentState)
        {
            if (undoStack_.empty())
                return std::nullopt;

            redoStack_.push_back(std::move(currentState));
            TState previous = std::move(undoStack_.back());
            undoStack_.pop_back();
            return previous;
        }

        // Moves currentState onto the undo stack and returns the next undone snapshot, if any.
        std::optional<TState> redo(TState currentState)
        {
            if (redoStack_.empty())
                return std::nullopt;

            undoStack_.push_back(std::move(currentState));
            TState next = std::move(redoStack_.back());
            redoStack_.pop_back();
            return next;
        }

        // Clears both undo and redo timelines (call on game reset / board injection).
        void clear() noexcept
        {
            undoStack_.clear();
            redoStack_.clear();
        }

        bool canUndo() const noexcept { return !undoStack_.empty(); }
        bool canRedo() const noexcept { return !redoStack_.empty(); }
        std::size_t undoSize() const noexcept { return undoStack_.size(); }
        std::size_t redoSize() const noexcept { return redoStack_.size(); }

    private:
        std::vector<TState> undoStack_;
        std::vector<TState> redoStack_;
    };
} // namespace core