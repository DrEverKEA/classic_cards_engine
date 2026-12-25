#include "core/HistoryStack.h"
#include <optional>      // for optional
#include <string>        // for basic_string
#include "gtest/gtest.h" // for AssertionResult, Message, TestPartResult

TEST(HistoryStackTest, UndoRedoAndTimelineBranching)
{
    core::HistoryStack<int> history;

    EXPECT_FALSE(history.canUndo());
    EXPECT_FALSE(history.canRedo());
    EXPECT_FALSE(history.undo(0).has_value());
    EXPECT_FALSE(history.redo(0).has_value());

    // 0 -> 1 -> 2
    history.push(0);
    history.push(1);
    EXPECT_EQ(history.undoSize(), 2u);

    auto u1 = history.undo(2);
    ASSERT_TRUE(u1.has_value());
    EXPECT_EQ(*u1, 1);
    EXPECT_TRUE(history.canRedo());

    auto r1 = history.redo(1);
    ASSERT_TRUE(r1.has_value());
    EXPECT_EQ(*r1, 2);
    EXPECT_FALSE(history.canRedo());

    // Branch timeline: undo to 1, then push new move (1 -> 99)
    ASSERT_EQ(*history.undo(2), 1);
    history.push(1); // clears redo stack
    EXPECT_FALSE(history.canRedo());
    EXPECT_FALSE(history.redo(99).has_value());

    history.clear();
    EXPECT_FALSE(history.canUndo());
    EXPECT_FALSE(history.canRedo());
}