/**
 * @file SDLView.h
 * @brief Defines the Graphical User Interface (GUI) view using SDL2 for card games conforming to IGameController.
 *
 * @copyright Copyright (c) 2026. All rights reserved.
 *            This project is released under the MIT License.
 */

#pragma once

#include <SDL2/SDL_pixels.h> // for SDL_Color
#include <SDL2/SDL_rect.h>   // for SDL_Rect
#include <SDL2/SDL_render.h> // for SDL_Renderer, SDL_Texture
#include <SDL2/SDL_stdinc.h> // for Uint32
#include <SDL2/SDL_ttf.h>    // for TTF_Font
#include <SDL2/SDL_video.h>  // for SDL_Window
#include <string>            // for string
#include <optional>
#include "core/IGameController.h"

namespace core
{
    class Card;
    class Pile;
} // namespace core

namespace sdl
{

    // Manages the hardware-accelerated 2D rendering window and user input events.
    // Acts as the View in the MVC architecture: queries IGameController for the
    // current game state and translates mouse/keyboard input into controller actions.
    class SDLView
    {
    public:
        // Constructs the SDL GUI View, initializes SDL subsystems, and loads assets.
        explicit SDLView(core::IGameController &controller);

        // Cleans up SDL window, renderer, font, and texture resources safely.
        ~SDLView();

        // Starts the main graphical game loop (event polling, auto-complete ticks, rendering).
        void run();

    private:
        // --- Dynamic Layout Snapshot ---
        struct BoardLayout
        {
            int columns = 7;            ///< Max horizontal columns across top and tableau rows
            int startX = 74;            ///< Leftmost column X coordinate (centered in logical viewport)
            int gapX = 130;             ///< Horizontal distance between consecutive column origins
            int cardWidth = 96;         ///< Rendered card width in logical pixels
            int cardHeight = 96;        ///< Rendered card height in logical pixels (1:1 aspect ratio)
            int wasteFanOffset = 25;    ///< Horizontal fan step for Draw-3 Waste cards (scales with cardWidth)
            int stockCol = 0;           ///< Column index for Stock (-1 if absent)
            int wasteCol = 1;           ///< Column index for Waste (-1 if absent)
            int foundationStartCol = 3; ///< First right-aligned column index for Foundations
        };

        // --- Core & SDL Resources ---
        core::IGameController &controller_; ///< Interface used to query state and execute game actions
        SDL_Window *window_;                ///< Pointer to the OS-level application window
        SDL_Renderer *renderer_;            ///< Pointer to the GPU hardware-accelerated renderer
        SDL_Texture *spriteSheet_;          ///< GPU texture holding the card sprite sheet
        TTF_Font *font_ = nullptr;          ///< Loaded TrueType font for HUD and victory text
        bool isRunning_;                    ///< Flag controlling the main game loop

        // --- Game Timer State ---
        Uint32 gameStartTime_ = 0;       ///< SDL tick timestamp when the current game started
        Uint32 finalElapsedSeconds_ = 0; ///< Frozen elapsed time (in seconds) captured on victory
        bool timerStopped_ = false;      ///< Prevents the timer from advancing after a win

        // --- Input & Drag-and-Drop State ---
        // Data packet for a resolved screen click
        struct ClickTarget
        {
            bool valid = false;
            core::PileGroup group;
            int pileIndex = 0;
            int cardIndex = -1;
        };

        bool isDragging_ = false;   ///< True while the player is actively dragging one or more cards
        core::PileGroup dragGroup_; ///< Source pile group of the currently dragged card(s)
        int dragPileIndex_ = 0;     ///< Source pile index of the currently dragged card(s)
        int dragCardIndex_ = -1;    ///< Starting card index within the source pile being dragged

        // Mouse tracking & grab offsets (prevents top-left corner snapping)
        int mouseX_ = 0;      ///< Current logical mouse X coordinate
        int mouseY_ = 0;      ///< Current logical mouse Y coordinate
        int dragOffsetX_ = 0; ///< Horizontal offset between cursor and grabbed card's top-left corner
        int dragOffsetY_ = 0; ///< Vertical offset between cursor and grabbed card's top-left corner

        // --- Hint System State ---
        static constexpr Uint32 HINT_DURATION_MS = 2000; // How long a visual hint highlight stays on screen
        std::optional<core::GameMove> activeHint_;       // Currently displayed hint move, if any
        Uint32 hintStartTime_ = 0;                       // SDL tick timestamp when the current hint was triggered

        // --- Core Loop & Event Handlers ---
        void processEvents();                           // Polls SDL events and dispatches keyboard/mouse input
        void handleMouseDown(int x, int y, int clicks); // Resolves clicks, double-clicks, and initiates card drags
        void handleMouseUp(int x, int y);               // Resolves drop targets and attempts moves on release
        void handleMouseMotion(int x, int y);           // Updates tracked cursor coordinates during drags
        void clearDrag();                               // Resets all active drag-and-drop state safely

        // --- Rendering Helpers ---
        void render();                                                                       // Draws the table, piles, HUD, hint, and win overlay
        void renderDraggedCards(const BoardLayout &layout);                                  // Draws the currently dragged card(s) on top of all piles
        void renderHint(const BoardLayout &layout);                                          // Draws highlight borders for the active hint
        void drawThickRect(const SDL_Rect &rect, SDL_Color color, int thickness);            // Draws a multi-pixel outline rectangle
        void renderText(const std::string &text, int centerX, int centerY, SDL_Color color); // Renders centered text at the given logical coordinates

        // --- Layout & Hit-Testing Helpers ---
        BoardLayout computeLayout() const;                                                           // Computes centered column geometry for the active game
        SDL_Rect getPileBaseRect(const BoardLayout &layout, core::PileGroup group, int index) const; // Single source of truth for pile origin rects
        SDL_Rect getCardSpriteRect(const core::Card &card) const;                                    // Maps a Card to its source rectangle on the sprite sheet
        SDL_Rect getWasteTopCardRect(const BoardLayout &layout) const;                               // Computes the screen rect of the top playable Waste card
        ClickTarget getClickTarget(int x, int y) const;                                              // Hit-tests logical screen coordinates against all active piles
        int getCardY(const core::Pile &tableau, int cardIndex) const;                                // Computes the vertical screen position of a card in a Tableau column
    };
} // namespace sdl