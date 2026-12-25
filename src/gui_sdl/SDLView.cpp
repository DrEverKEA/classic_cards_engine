/**
 * @file SDLView.cpp
 * @brief Implements the SDL2-based graphical rendering and event loop for the game.
 *
 * @copyright Copyright (c) 2026. All rights reserved.
 *            This project is released under the MIT License.
 */

#include <algorithm> // for min
#include "SDLView.h"
#include <SDL2/SDL.h>           // for SDL_Quit, SDL_Init, SDL_INIT_VIDEO
#include <SDL2/SDL_blendmode.h> // for SDL_BlendMode
#include <SDL2/SDL_error.h>     // for SDL_GetError
#include <SDL2/SDL_events.h>    // for SDL_EventType, SDL_PollEvent, SDL_...
#include <SDL2/SDL_image.h>     // for IMG_Quit, IMG_GetError, IMG_Init
#include <SDL2/SDL_keycode.h>   // for SDL_KeyCode
#include <SDL2/SDL_mouse.h>     // for SDL_BUTTON_LEFT
#include <SDL2/SDL_rect.h>      // for SDL_Rect
#include <SDL2/SDL_render.h>    // for SDL_RenderCopy, SDL_SetRenderDrawC...
#include <SDL2/SDL_video.h>     // for SDL_DestroyWindow, SDL_SetWindowTitle
#include <SDL2/SDL_pixels.h>    // for SDL_Color
#include <SDL2/SDL_surface.h>   // for SDL_FreeSurface, SDL_Surface
#include <SDL2/SDL_ttf.h>       // for TTF_Quit, TTF_CloseFont, TTF_GetError
#include <SDL2/SDL_timer.h>     // for SDL_GetTicks
#include <SDL2/SDL_stdinc.h>    // for Uint32
#include <SDL2/SDL_filesystem.h>
#include <stddef.h>               // for size_t
#include <iostream>               // for basic_ostream, operator<<, cerr, cout
#include <stdexcept>              // for runtime_error
#include <vector>                 // for vector
#include "core/Card.h"            // for Card, Suit
#include "core/IGameController.h" // for PileGroup, IGameController, GameMove
#include "core/Pile.h"            // for Pile
#include <string>

namespace
{
    // Sprite Sheet Configuration
    constexpr int SPRITE_SIZE = 64;
    constexpr int EMPTY_SLOT_COL = 13;
    constexpr int EMPTY_SLOT_ROW = 0;
    constexpr int CARD_BACK_COL = 13;
    constexpr int CARD_BACK_ROW = 1;

    // Render Layout Configuration
    constexpr int LOGICAL_WIDTH = 1024;
    constexpr int LOGICAL_HEIGHT = 768;
    constexpr int MARGIN_X = 40;
    constexpr int MAX_CARD_WIDTH = 96;
    constexpr int MAX_COL_SPACING = 34;
    constexpr int MIN_COL_SPACING = 12;
    constexpr int START_Y = 50;
    constexpr int TABLEAU_Y = 180;
    constexpr int Y_OFFSET_FACEDOWN = 28;
    constexpr int Y_OFFSET_FACEUP = 38;
    constexpr int BASE_WASTE_FAN_OFFSET = 25;
} // anonymous namespace

namespace sdl
{

    SDLView::SDLView(core::IGameController &controller)
        : controller_(controller), window_(nullptr), renderer_(nullptr), spriteSheet_(nullptr), isRunning_(false), dragGroup_(core::PileGroup::Tableau)
    {
        // Initialize the SDL2 video subsystem: SDL_INIT_VIDEO allows us to create windows and draw graphics.
        if (SDL_Init(SDL_INIT_VIDEO) < 0)
        {
            std::cerr << "SDL could not initialize! SDL_Error: " << SDL_GetError() << "\n";
            throw std::runtime_error("Failed to initialize SDL!");
        }

        // Initialize SDL_image for PNG loading
        int imgFlags = IMG_INIT_PNG;

        if (!(IMG_Init(imgFlags) & imgFlags))
        {
            std::cerr << "SDL_image could not initialize! IMG_Error: " << IMG_GetError() << "\n";
            SDL_Quit();
            throw std::runtime_error("Failed to initialize SDL_image!");
        }

        if (TTF_Init() == -1)
        {
            std::cerr << "SDL_ttf could not initialize! TTF_Error: " << TTF_GetError() << "\n";
            IMG_Quit();
            SDL_Quit();
            throw std::runtime_error("Failed to initialize SDL_ttf!");
        }

        // Create the SDL_Window: Center the window on the screen and set a resolution of 1024x768.
        window_ = SDL_CreateWindow(
            controller_.getGameTitle().c_str(),
            SDL_WINDOWPOS_CENTERED,
            SDL_WINDOWPOS_CENTERED,
            1024,
            768,
            SDL_WINDOW_SHOWN | SDL_WINDOW_RESIZABLE);

        if (!window_)
        {
            std::cerr << "Window could not be created! SDL_Error: " << SDL_GetError() << "\n";
            TTF_Quit();
            IMG_Quit();
            SDL_Quit();
            throw std::runtime_error("Failed to create SDL Window!");
        }

        // Create the SDL_Renderer attached to the window for GPU drawing.
        // SDL_RENDERER_ACCELERATED tells SDL to use the hardware GPU for drawing.
        // SDL_RENDERER_PRESENTVSYNC syncs the framerate to the monitor's refresh rate (e.g., 60 FPS).
        renderer_ = SDL_CreateRenderer(
            window_,
            -1,
            SDL_RENDERER_ACCELERATED | SDL_RENDERER_PRESENTVSYNC);

        if (!renderer_)
        {
            std::cerr << "Renderer could not be created! SDL_Error: " << SDL_GetError() << "\n";
            SDL_DestroyWindow(window_);
            TTF_Quit();
            IMG_Quit();
            SDL_Quit();
            throw std::runtime_error("Failed to create SDL Renderer!");
        }

        // Automatically scale the viewport if the window is resized
        SDL_RenderSetLogicalSize(renderer_, 1024, 768);

        // Resolve asset paths relative to the executable's directory
        char *rawBasePath = SDL_GetBasePath();
        std::string basePath = rawBasePath ? rawBasePath : "";
        SDL_free(rawBasePath);

        spriteSheet_ = IMG_LoadTexture(renderer_, (basePath + "assets/cardsLarge_tilemap_packed.png").c_str());
        if (!spriteSheet_)
        {
            std::cerr << "Failed to load sprite sheet! IMG_Error: " << IMG_GetError() << "\n";
        }

        font_ = TTF_OpenFont((basePath + "assets/fonts/font.ttf").c_str(), 42);
        if (!font_)
        {
            std::cerr << "Failed to load font! TTF_Error: " << TTF_GetError() << "\n";
        }
        gameStartTime_ = SDL_GetTicks();
    }

    SDLView::~SDLView()
    {
        if (font_)
        {
            TTF_CloseFont(font_);
            font_ = nullptr;
        }

        if (spriteSheet_)
        {
            SDL_DestroyTexture(spriteSheet_);
            spriteSheet_ = nullptr;
        }

        // Memory management in C requires strictly destroying resources
        // in the reverse order they were created.
        if (renderer_)
        {
            SDL_DestroyRenderer(renderer_);
            renderer_ = nullptr;
        }

        if (window_)
        {
            SDL_DestroyWindow(window_);
            window_ = nullptr;
        }

        TTF_Quit();
        IMG_Quit();
        SDL_Quit(); // Cleanly shut down the entire SDL framework.
    }

    void SDLView::run()
    {
        isRunning_ = true;
        Uint32 lastAutoMoveTime = 0;

        // The core Game Loop: Process input, then draw the frame.
        while (isRunning_)
        {
            processEvents();

            if (controller_.canAutoComplete())
            {
                Uint32 now = SDL_GetTicks();
                if (now - lastAutoMoveTime >= 100)
                {
                    controller_.autoCompleteStep();
                    lastAutoMoveTime = now;
                }
            }

            render();

            // VSYNC is enabled in the renderer, so SDL_Delay is no longer strictly necessary to cap the framerate
        }
    }

    void SDLView::processEvents()
    {
        // struct that SDL fills with information about what the user just did (moved the mouse, pressed a key, minimized the window).
        SDL_Event event;

        while (SDL_PollEvent(&event))
        {
            // Check what kind of event happened
            switch (event.type)
            {
            case SDL_QUIT:
                // This triggers when the user clicks the OS window's 'X' button
                isRunning_ = false;
                break;

            case SDL_KEYDOWN:
                // Catch the 'R' key for Reset
                if (event.key.keysym.sym == SDLK_r)
                {
                    controller_.resetGame();
                    clearDrag();
                    activeHint_.reset();
                    gameStartTime_ = SDL_GetTicks();
                    finalElapsedSeconds_ = 0;
                    timerStopped_ = false;
                    std::cout << "Game Reset!\n";
                }
                else if (event.key.keysym.sym == SDLK_z)
                {
                    if (controller_.undo())
                    {
                        clearDrag();
                        activeHint_.reset();
                        std::cout << "Move Undone!\n";
                    }
                }
                else if (event.key.keysym.sym == SDLK_y)
                {
                    if (controller_.redo())
                    {
                        clearDrag();
                        activeHint_.reset();
                        std::cout << "Move Redone!\n";
                    }
                }
                else if (event.key.keysym.sym == SDLK_d && controller_.supportsDrawMode())
                {
                    int nextMode = (controller_.getDrawCount() == 1) ? 3 : 1;
                    controller_.setDrawCount(nextMode);
                    clearDrag();
                    activeHint_.reset();
                    gameStartTime_ = SDL_GetTicks();
                    finalElapsedSeconds_ = 0;
                    timerStopped_ = false;
                    std::cout << "Switched to Draw-" << nextMode << " mode!\n";
                }
                else if (event.key.keysym.sym == SDLK_h)
                {
                    activeHint_ = controller_.getHint();
                    if (activeHint_.has_value())
                    {
                        hintStartTime_ = SDL_GetTicks();
                        std::cout << "Hint displayed!\n";
                    }
                    else
                    {
                        std::cout << "No valid moves available!\n";
                    }
                }
#ifndef NDEBUG
                else if (event.key.keysym.sym == SDLK_F9)
                {
                    controller_.loadDebugAlmostWonState();
                    clearDrag();
                    activeHint_.reset();
                    gameStartTime_ = SDL_GetTicks();
                    finalElapsedSeconds_ = 0;
                    timerStopped_ = false;
                    std::cout << "[DEBUG] Loaded almost-won board for Auto-Complete testing.\n";
                }
#endif
                break;

            case SDL_MOUSEBUTTONDOWN:
                // Only register Left Clicks
                if (event.button.button == SDL_BUTTON_LEFT)
                {
                    // event.button.x and .y are already perfectly scaled to 1024x768!
                    handleMouseDown(event.button.x, event.button.y, event.button.clicks);
                }
                break;

            case SDL_MOUSEBUTTONUP:
                if (event.button.button == SDL_BUTTON_LEFT)
                {
                    handleMouseUp(event.button.x, event.button.y);
                }
                break;

            case SDL_MOUSEMOTION:
                handleMouseMotion(event.motion.x, event.motion.y);
                break;

            default:
                break;
            }
        }
    }

    void SDLView::render()
    {
        // Clear the entire absolute window with BLACK (creates clean dead zones)
        SDL_SetRenderDrawColor(renderer_, 0, 0, 0, 255);

        // Clear the entire screen with the current paint color
        SDL_RenderClear(renderer_);

        // Draw the Green Felt only over the 1024x768 logical game area
        SDL_SetRenderDrawColor(renderer_, 35, 120, 65, 255);
        SDL_Rect feltRect = {0, 0, LOGICAL_WIDTH, LOGICAL_HEIGHT};
        SDL_RenderFillRect(renderer_, &feltRect);
        const BoardLayout layout = computeLayout();

        // The blank card outline on the sprite sheet for empty piles (Row 0, Col 13)
        SDL_Rect emptySrc = {EMPTY_SLOT_COL * SPRITE_SIZE, EMPTY_SLOT_ROW * SPRITE_SIZE, SPRITE_SIZE, SPRITE_SIZE};

        // --- Draw Stock ---
        if (layout.stockCol >= 0)
        {
            SDL_Rect stockDest = getPileBaseRect(layout, core::PileGroup::Stock, 0);
            const auto &stock = controller_.getPile(core::PileGroup::Stock, 0);

            if (stock.isEmpty())
            {
                SDL_RenderCopy(renderer_, spriteSheet_, &emptySrc, &stockDest);
            }
            else
            {
                for (const auto &card : stock.getCards())
                {
                    SDL_Rect src = getCardSpriteRect(card);
                    SDL_RenderCopy(renderer_, spriteSheet_, &src, &stockDest);
                }
            }
        }

        // --- Draw Waste ---
        if (layout.wasteCol >= 0)
        {
            SDL_Rect wasteBaseDest = getPileBaseRect(layout, core::PileGroup::Waste, 0);
            const auto &waste = controller_.getPile(core::PileGroup::Waste, 0);
            const auto &wasteCards = waste.getCards();
            size_t wasteDrawCount = wasteCards.size();

            if (isDragging_ && dragGroup_ == core::PileGroup::Waste && wasteDrawCount > 0)
            {
                wasteDrawCount--; // Hide top card while dragging
            }

            if (wasteDrawCount == 0)
            {
                SDL_RenderCopy(renderer_, spriteSheet_, &emptySrc, &wasteBaseDest);
            }
            else
            {
                size_t maxVisible = (controller_.getDrawCount() == 3) ? 3 : 1;
                size_t visibleCount = std::min(wasteDrawCount, maxVisible);
                size_t startIdx = wasteDrawCount - visibleCount;

                for (size_t i = 0; i < visibleCount; ++i)
                {
                    SDL_Rect dst = {
                        wasteBaseDest.x + static_cast<int>(i) * layout.wasteFanOffset,
                        wasteBaseDest.y,
                        layout.cardWidth,
                        layout.cardHeight};
                    SDL_Rect src = getCardSpriteRect(wasteCards[startIdx + i]);
                    SDL_RenderCopy(renderer_, spriteSheet_, &src, &dst);
                }
            }
        }

        // --- Draw Foundations ---
        if (controller_.hasPileGroup(core::PileGroup::Foundation))
        {
            const int foundationCount = controller_.getPileCount(core::PileGroup::Foundation);
            for (int i = 0; i < foundationCount; ++i)
            {
                SDL_Rect foundationDest = getPileBaseRect(layout, core::PileGroup::Foundation, i);
                const auto &foundation = controller_.getPile(core::PileGroup::Foundation, i);
                const auto &foundationCards = foundation.getCards();
                size_t foundationDrawCount = foundationCards.size();

                if (isDragging_ && dragGroup_ == core::PileGroup::Foundation && dragPileIndex_ == i && foundationDrawCount > 0)
                {
                    foundationDrawCount--; // Hide top card while dragging
                }

                if (foundationDrawCount == 0)
                {
                    SDL_RenderCopy(renderer_, spriteSheet_, &emptySrc, &foundationDest);
                }
                else
                {
                    SDL_Rect src = getCardSpriteRect(foundationCards[foundationDrawCount - 1]);
                    SDL_RenderCopy(renderer_, spriteSheet_, &src, &foundationDest);
                }
            }
        }

        // --- Draw Tableaus ---
        if (controller_.hasPileGroup(core::PileGroup::Tableau))
        {
            const int tableauCount = controller_.getPileCount(core::PileGroup::Tableau);
            for (int i = 0; i < tableauCount; ++i)
            {
                SDL_Rect tabBase = getPileBaseRect(layout, core::PileGroup::Tableau, i);
                const auto &tableau = controller_.getPile(core::PileGroup::Tableau, i);
                const auto &cards = tableau.getCards();

                for (size_t c = 0; c < cards.size(); ++c)
                {
                    if (isDragging_ && dragGroup_ == core::PileGroup::Tableau &&
                        dragPileIndex_ == i && c >= static_cast<size_t>(dragCardIndex_))
                    {
                        continue;
                    }

                    int cardY = getCardY(tableau, static_cast<int>(c));
                    SDL_Rect destRect = {tabBase.x, cardY, layout.cardWidth, layout.cardHeight};
                    SDL_Rect srcRect = getCardSpriteRect(cards[c]);
                    SDL_RenderCopy(renderer_, spriteSheet_, &srcRect, &destRect);
                }
            }
        }

        renderHint(layout);
        renderDraggedCards(layout);

        // --- HUD: Timer, Score & Moves ---
        if (controller_.isGameWon() && !timerStopped_)
        {
            finalElapsedSeconds_ = (SDL_GetTicks() - gameStartTime_) / 1000;
            timerStopped_ = true;
        }

        Uint32 elapsedSeconds = timerStopped_
                                    ? finalElapsedSeconds_
                                    : (SDL_GetTicks() - gameStartTime_) / 1000;
        Uint32 minutes = elapsedSeconds / 60;
        Uint32 seconds = elapsedSeconds % 60;

        std::string timeStr = (minutes < 10 ? "0" : "") + std::to_string(minutes) + ":" +
                              (seconds < 10 ? "0" : "") + std::to_string(seconds);

        if (font_)
        {
            std::string modeLabel = controller_.getModeLabel();
            std::string hudText = (modeLabel.empty() ? "" : modeLabel + "    ") +
                                  "Score: " + std::to_string(controller_.getScore()) +
                                  "    Moves: " + std::to_string(controller_.getMoveCount()) +
                                  "    Time: " + timeStr;

            SDL_Color white = {255, 255, 255, 255};
            SDL_Surface *surface = TTF_RenderText_Blended(font_, hudText.c_str(), white);
            if (surface)
            {
                SDL_Texture *texture = SDL_CreateTextureFromSurface(renderer_, surface);
                if (texture)
                {
                    SDL_Rect dstRect = {20, 710, surface->w / 2, surface->h / 2};
                    SDL_RenderCopy(renderer_, texture, nullptr, &dstRect);
                    SDL_DestroyTexture(texture);
                }
                SDL_FreeSurface(surface);
            }
        }

        // --- WIN SCREEN OVERLAY & TEXT ---
        if (controller_.isGameWon())
        {
            SDL_SetRenderDrawBlendMode(renderer_, SDL_BLENDMODE_BLEND);
            SDL_SetRenderDrawColor(renderer_, 255, 215, 0, 150);
            SDL_RenderFillRect(renderer_, nullptr);

            SDL_Color black = {0, 0, 0, 255};
            renderText("YOU WON, MATE!", 512, 340, black);
            renderText("Hit R to reset the Game", 512, 405, black);

            SDL_SetWindowTitle(window_, (controller_.getGameTitle() + " - YOU WON, MATE! - Hit R to reset").c_str());
        }
        else
        {
            SDL_SetWindowTitle(window_, controller_.getGameTitle().c_str());
        }

        // Swap the backbuffer to the front
        // SDL uses double-buffering to prevent screen tearing. All the drawing is done on a hidden background screen, and then 'Presented' to the user all at once.
        SDL_RenderPresent(renderer_);
    }

    SDL_Rect SDLView::getCardSpriteRect(const core::Card &card) const
    {
        // If the card is face down, always return the blue card back
        if (!card.isFaceUp())
        {
            return {CARD_BACK_COL * SPRITE_SIZE, CARD_BACK_ROW * SPRITE_SIZE, SPRITE_SIZE, SPRITE_SIZE};
        }

        // Map the Suit to the correct row on the sprite sheet
        int row = 0;
        switch (card.getSuit())
        {
        case core::Suit::Hearts:
            row = 0;
            break;
        case core::Suit::Diamonds:
            row = 1;
            break;
        case core::Suit::Clubs:
            row = 2;
            break;
        case core::Suit::Spades:
            row = 3;
            break;
        }

        // 3. Map the Rank to the correct column (0 to 12)
        int col = static_cast<int>(card.getRank()) - 1;

        // Return the calculated 64x64 source rectangle
        return {col * SPRITE_SIZE, row * SPRITE_SIZE, SPRITE_SIZE, SPRITE_SIZE};
    }

    SDLView::ClickTarget SDLView::getClickTarget(int x, int y) const
    {
        ClickTarget target;
        const BoardLayout layout = computeLayout();

        // Check Stock
        if (layout.stockCol >= 0)
        {
            SDL_Rect stockRect = getPileBaseRect(layout, core::PileGroup::Stock, 0);
            if (x >= stockRect.x && x <= stockRect.x + stockRect.w &&
                y >= stockRect.y && y <= stockRect.y + stockRect.h)
            {
                target.valid = true;
                target.group = core::PileGroup::Stock;
                return target;
            }
        }

        // Check Waste
        if (layout.wasteCol >= 0)
        {
            SDL_Rect wasteRect = getWasteTopCardRect(layout);
            if (x >= wasteRect.x && x <= wasteRect.x + wasteRect.w &&
                y >= wasteRect.y && y <= wasteRect.y + wasteRect.h)
            {
                target.valid = true;
                target.group = core::PileGroup::Waste;
                return target;
            }
        }

        // Check Foundations
        if (controller_.hasPileGroup(core::PileGroup::Foundation))
        {
            const int foundationCount = controller_.getPileCount(core::PileGroup::Foundation);
            for (int i = 0; i < foundationCount; ++i)
            {
                SDL_Rect foundRect = getPileBaseRect(layout, core::PileGroup::Foundation, i);
                // Add generous padding to the bottom/sides of the hitbox
                if (x >= foundRect.x - 10 && x <= foundRect.x + foundRect.w + 10 &&
                    y >= foundRect.y - 10 && y <= foundRect.y + foundRect.h + 50)
                {
                    target.valid = true;
                    target.group = core::PileGroup::Foundation;
                    target.pileIndex = i;
                    return target;
                }
            }
        }

        // Check Tableaus
        if (controller_.hasPileGroup(core::PileGroup::Tableau))
        {
            const int tableauCount = controller_.getPileCount(core::PileGroup::Tableau);
            for (int i = 0; i < tableauCount; ++i)
            {
                SDL_Rect tabBase = getPileBaseRect(layout, core::PileGroup::Tableau, i);
                if (x >= tabBase.x && x <= tabBase.x + tabBase.w)
                {
                    const auto &tableau = controller_.getPile(core::PileGroup::Tableau, i);
                    int clickedCardIdx = -1;

                    if (!tableau.isEmpty())
                    {
                        const auto &cards = tableau.getCards();
                        for (int c = static_cast<int>(cards.size()) - 1; c >= 0; --c)
                        {
                            int cardY = getCardY(tableau, c);
                            if (y >= cardY && y <= cardY + layout.cardHeight)
                            {
                                clickedCardIdx = c;
                                break;
                            }
                        }
                    }

                    if (clickedCardIdx == -1 && y >= TABLEAU_Y)
                    {
                        clickedCardIdx = tableau.isEmpty() ? -1 : static_cast<int>(tableau.getCards().size() - 1);
                    }

                    if (clickedCardIdx != -1 || tableau.isEmpty())
                    {
                        target.valid = true;
                        target.group = core::PileGroup::Tableau;
                        target.pileIndex = i;
                        target.cardIndex = clickedCardIdx;
                        return target;
                    }
                }
            }
        }

        return target;
    }

    void SDLView::clearDrag()
    {
        isDragging_ = false;
        dragPileIndex_ = 0;
        dragCardIndex_ = -1;
    }

    void SDLView::handleMouseMotion(int x, int y)
    {
        if (isDragging_)
        {
            mouseX_ = x;
            mouseY_ = y;
        }
    }

    void SDLView::handleMouseDown(int x, int y, int clicks)
    {

        // Freeze inputs if the engine says we won!
        if (controller_.isGameWon())
            return;

        activeHint_.reset();

        ClickTarget target = getClickTarget(x, y);

        // If they clicked the green felt, cancel any active selection
        if (!target.valid)
        {
            return;
        }

        // --- IMMEDIATE ACTION: DRAW FROM STOCK ---
        // The Stock pile doesn't need a two-click destination. Clicking it draws a card.
        if (target.group == core::PileGroup::Stock)
        {
            controller_.draw();
            return;
        }

        // --- Validate source pile ---
        const auto &targetPile = controller_.getPile(target.group, target.pileIndex);
        if (targetPile.isEmpty())
            return;

        // Prevent dragging face-down cards in the Tableau
        if (target.cardIndex != -1 && !targetPile.getCards()[target.cardIndex].isFaceUp())
            return;

        // Double-Click: Auto-move top card to any valid Foundation
        if (clicks == 2 &&
            controller_.hasPileGroup(core::PileGroup::Foundation) &&
            (target.group == core::PileGroup::Waste || target.group == core::PileGroup::Tableau))
        {
            bool isTopCard = (target.group == core::PileGroup::Waste) ||
                             (target.cardIndex == static_cast<int>(targetPile.getCards().size()) - 1);

            if (isTopCard)
            {
                const int foundationCount = controller_.getPileCount(core::PileGroup::Foundation);
                for (int f = 0; f < foundationCount; ++f)
                {
                    core::GameMove autoMove(target.group, target.pileIndex, core::PileGroup::Foundation, f, 1);
                    if (controller_.attemptMove(autoMove))
                    {
                        return;
                    }
                }
            }
        }

        // Lock in the selection
        isDragging_ = true;
        dragGroup_ = target.group;
        dragPileIndex_ = target.pileIndex;
        dragCardIndex_ = target.cardIndex;
        mouseX_ = x;
        mouseY_ = y;

        // Calculate grab offset so the card stays pinned where the cursor clicked it
        const BoardLayout layout = computeLayout();
        SDL_Rect baseRect = (dragGroup_ == core::PileGroup::Waste)
                                ? getWasteTopCardRect(layout)
                                : getPileBaseRect(layout, dragGroup_, dragPileIndex_);
        int cardBaseX = baseRect.x;
        int cardBaseY = (dragGroup_ == core::PileGroup::Tableau)
                            ? getCardY(targetPile, dragCardIndex_)
                            : baseRect.y;

        dragOffsetX_ = x - cardBaseX;
        dragOffsetY_ = y - cardBaseY;
    }

    void SDLView::handleMouseUp(int x, int y)
    {
        if (!isDragging_)
            return;

        ClickTarget target = getClickTarget(x, y);

        // Attempt move if dropped on a valid destination different from the source
        if (target.valid && !(dragGroup_ == target.group && dragPileIndex_ == target.pileIndex))
        {
            int cardCount = 1;
            if (dragGroup_ == core::PileGroup::Tableau && dragCardIndex_ != -1)
            {
                const auto &srcPile = controller_.getPile(dragGroup_, dragPileIndex_);
                cardCount = static_cast<int>(srcPile.getCards().size()) - dragCardIndex_;
            }

            core::GameMove move(dragGroup_, dragPileIndex_, target.group, target.pileIndex, cardCount);
            controller_.attemptMove(move);
        }

        // Always clear drag (invalid moves automatically snap back on next frame)
        clearDrag();
    }

    void SDLView::renderDraggedCards(const BoardLayout &layout)
    {
        if (!isDragging_)
            return;

        const auto &pile = controller_.getPile(dragGroup_, dragPileIndex_);
        const auto &cards = pile.getCards();

        if (cards.empty())
            return;

        int startIndex = dragCardIndex_;

        if (dragGroup_ != core::PileGroup::Tableau)
        {
            startIndex = static_cast<int>(cards.size()) - 1;
        }

        int drawX = mouseX_ - dragOffsetX_;
        int drawY = mouseY_ - dragOffsetY_;

        for (size_t c = static_cast<size_t>(startIndex); c < cards.size(); c++)
        {
            SDL_Rect destRect = {drawX, drawY, layout.cardWidth, layout.cardHeight};
            SDL_Rect srcRect = getCardSpriteRect(cards[c]);
            SDL_RenderCopy(renderer_, spriteSheet_, &srcRect, &destRect);

            drawY += Y_OFFSET_FACEUP;
        }
    }

    void SDLView::renderText(const std::string &text, int centerX, int centerY, SDL_Color color)
    {
        if (!font_)
            return;

        SDL_Surface *surface = TTF_RenderText_Blended(font_, text.c_str(), color);
        if (!surface)
            return;

        SDL_Texture *texture = SDL_CreateTextureFromSurface(renderer_, surface);
        SDL_Rect dst = {centerX - surface->w / 2, centerY - surface->h / 2, surface->w, surface->h};

        SDL_RenderCopy(renderer_, texture, nullptr, &dst);

        SDL_DestroyTexture(texture);
        SDL_FreeSurface(surface);
    }

    int SDLView::getCardY(const core::Pile &tableau, int cardIndex) const
    {
        int y = TABLEAU_Y;
        const auto &cards = tableau.getCards();
        // Calculate the Y offset based on the cards *above* the requested index
        for (int i = 0; i < cardIndex; ++i)
        {
            y += (cards[i].isFaceUp() ? Y_OFFSET_FACEUP : Y_OFFSET_FACEDOWN);
        }
        return y;
    }

    SDLView::BoardLayout SDLView::computeLayout() const
    {
        const bool hasStock = controller_.hasPileGroup(core::PileGroup::Stock) &&
                              controller_.getPileCount(core::PileGroup::Stock) > 0;
        const bool hasWaste = controller_.hasPileGroup(core::PileGroup::Waste) &&
                              controller_.getPileCount(core::PileGroup::Waste) > 0;
        const int foundationCount = controller_.hasPileGroup(core::PileGroup::Foundation)
                                        ? controller_.getPileCount(core::PileGroup::Foundation)
                                        : 0;
        const int tableauCount = controller_.hasPileGroup(core::PileGroup::Tableau)
                                     ? controller_.getPileCount(core::PileGroup::Tableau)
                                     : 0;

        const int topLeftCount = (hasStock ? 1 : 0) + (hasWaste ? 1 : 0);
        const int cols = std::max({1, tableauCount, topLeftCount + foundationCount});

        const int availableWidth = LOGICAL_WIDTH - 2 * MARGIN_X;
        int cardW = MAX_CARD_WIDTH;
        int spacing = 0;

        if (cols > 1)
        {
            const int neededAtMaxWidth = cols * MAX_CARD_WIDTH + (cols - 1) * MIN_COL_SPACING;
            if (neededAtMaxWidth <= availableWidth)
            {
                const int extra = availableWidth - cols * MAX_CARD_WIDTH;
                spacing = std::min(MAX_COL_SPACING, extra / (cols - 1));
            }
            else
            {
                cardW = std::max(1, (availableWidth - (cols - 1) * MIN_COL_SPACING) / cols);
                spacing = MIN_COL_SPACING;
            }
        }

        const int gapX = cardW + spacing;
        const int totalWidth = (cols - 1) * gapX + cardW;
        const int startX = (LOGICAL_WIDTH - totalWidth) / 2;

        BoardLayout layout;
        layout.columns = cols;
        layout.startX = startX;
        layout.gapX = gapX;
        layout.cardWidth = cardW;
        layout.cardHeight = cardW; // Preserve 1:1 sprite aspect ratio
        layout.wasteFanOffset = std::max(1, (cardW * BASE_WASTE_FAN_OFFSET) / MAX_CARD_WIDTH);
        layout.stockCol = hasStock ? 0 : -1;
        layout.wasteCol = hasWaste ? (hasStock ? 1 : 0) : -1;
        layout.foundationStartCol = std::max(topLeftCount, cols - foundationCount);
        return layout;
    }

    SDL_Rect SDLView::getPileBaseRect(const BoardLayout &layout, core::PileGroup group, int index) const
    {
        switch (group)
        {
        case core::PileGroup::Stock:
            if (layout.stockCol < 0)
                return {0, 0, 0, 0};
            return {layout.startX + layout.stockCol * layout.gapX, START_Y, layout.cardWidth, layout.cardHeight};

        case core::PileGroup::Waste:
            if (layout.wasteCol < 0)
                return {0, 0, 0, 0};
            return {layout.startX + layout.wasteCol * layout.gapX, START_Y, layout.cardWidth, layout.cardHeight};

        case core::PileGroup::Foundation:
            return {layout.startX + (layout.foundationStartCol + index) * layout.gapX, START_Y, layout.cardWidth, layout.cardHeight};

        case core::PileGroup::Tableau:
            return {layout.startX + index * layout.gapX, TABLEAU_Y, layout.cardWidth, layout.cardHeight};

        default:
            return {0, 0, 0, 0};
        }
    }

    SDL_Rect SDLView::getWasteTopCardRect(const BoardLayout &layout) const
    {
        if (layout.wasteCol < 0)
            return {0, 0, 0, 0};

        SDL_Rect base = getPileBaseRect(layout, core::PileGroup::Waste, 0);
        const auto &waste = controller_.getPile(core::PileGroup::Waste, 0);
        const size_t count = waste.getCards().size();
        const int visibleCount = (controller_.getDrawCount() == 3)
                                     ? static_cast<int>(std::min<size_t>(count, 3))
                                     : (count > 0 ? 1 : 0);

        const int topOffset = (visibleCount > 0) ? (visibleCount - 1) * layout.wasteFanOffset : 0;
        base.x += topOffset;
        return base;
    }

    void SDLView::drawThickRect(const SDL_Rect &rect, SDL_Color color, int thickness)
    {
        SDL_SetRenderDrawColor(renderer_, color.r, color.g, color.b, color.a);
        for (int i = 0; i < thickness; ++i)
        {
            SDL_Rect r = {rect.x - i, rect.y - i, rect.w + 2 * i, rect.h + 2 * i};
            SDL_RenderDrawRect(renderer_, &r);
        }
    }

    void SDLView::renderHint(const BoardLayout &layout)
    {
        if (!activeHint_.has_value())
            return;

        if (SDL_GetTicks() - hintStartTime_ >= HINT_DURATION_MS)
        {
            activeHint_.reset();
            return;
        }

        const auto &hint = *activeHint_;
        SDL_Color srcColor = {255, 230, 0, 255}; // Bright Gold for Source
        SDL_Color dstColor = {0, 220, 255, 255}; // Bright Cyan for Destination

        // Helper lambda to compute the highlight rect for a pile
        auto getRect = [&](core::PileGroup group, int index, int cardCount, bool isSource) -> SDL_Rect
        {
            if (group == core::PileGroup::Stock || group == core::PileGroup::Foundation)
                return getPileBaseRect(layout, group, index);

            if (group == core::PileGroup::Waste)
                return getWasteTopCardRect(layout);

            // Tableau
            SDL_Rect tabBase = getPileBaseRect(layout, core::PileGroup::Tableau, index);
            const auto &tab = controller_.getPile(core::PileGroup::Tableau, index);
            if (tab.isEmpty())
                return tabBase;

            int total = static_cast<int>(tab.getCards().size());
            if (isSource)
            {
                int startIdx = std::max(0, total - cardCount);
                int topY = getCardY(tab, startIdx);
                int bottomY = getCardY(tab, total - 1) + layout.cardHeight;
                return {tabBase.x, topY, layout.cardWidth, bottomY - topY};
            }

            int topY = getCardY(tab, total - 1);
            return {tabBase.x, topY, layout.cardWidth, layout.cardHeight};
        };

        SDL_Rect srcRect = getRect(hint.sourceGroup, hint.sourceIndex, hint.cardCount, true);
        drawThickRect(srcRect, srcColor, 4);

        // For Stock draw fallback, only highlight the Stock pile
        if (hint.sourceGroup != core::PileGroup::Stock)
        {
            SDL_Rect dstRect = getRect(hint.destGroup, hint.destIndex, 1, false);
            drawThickRect(dstRect, dstColor, 4);
        }
    }
} // namespace sdl