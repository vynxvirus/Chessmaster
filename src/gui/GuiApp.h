#ifndef CHESSMASTER_GUI_APP_H
#define CHESSMASTER_GUI_APP_H

#include "ChessSession.h"

#include <SFML/Graphics.hpp>

#include <optional>
#include <string>
#include <vector>

namespace gui {

class GuiApp {
public:
    GuiApp();
    bool init();
    int run();

private:
    enum class Screen { Menu, Game };
    enum class Modal { None, Promotion, DrawOffer, GameOver };
    enum class ActiveInput { None, Player1, Player2 };

    // Single source of truth for clickable rectangles (prevents hitbox drift)
    struct MenuLayout {
        sf::FloatRect navPlay, navExit;
        sf::FloatRect card;
        sf::FloatRect modeHvh, modeHvc;
        sf::FloatRect inputP1, inputP2;
        sf::FloatRect sideCards[3];
        sf::FloatRect timeCards[4];
        sf::FloatRect startBtn;
    };

    struct GameLayout {
        sf::FloatRect topNewGame, topMenu;
        sf::FloatRect topPlayerBar, botPlayerBar;
        sf::FloatRect boardRect;
        sf::FloatRect hudCard;
        sf::FloatRect historyBox;
        sf::FloatRect btnUndo, btnDraw, btnResign, btnFlip, btnNewGame;
    };

    struct PromoLayout {
        sf::FloatRect card;
        sf::FloatRect pieceCards[4];
    };

    struct DrawLayout {
        sf::FloatRect card;
        sf::FloatRect btnAccept, btnDecline;
    };

    struct GameOverLayout {
        sf::FloatRect card;
        sf::FloatRect btnPlayAgain, btnMainMenu;
    };

    MenuLayout menuLayout() const;
    GameLayout gameLayout() const;
    PromoLayout promoLayout() const;
    DrawLayout drawLayout() const;
    GameOverLayout gameOverLayout() const;

    // Coordinate conversion for board orientation & resizing
    sf::Vector2f mouseToCanvas(sf::Vector2i pixelPos) const;
    void updateView(unsigned winWidth, unsigned winHeight);
    sf::Vector2f squareTopLeft(int row, int col) const;
    std::optional<std::pair<int, int>> pointToSquare(sf::Vector2f p) const;

    // Event handlers
    void handleEvents();
    void handleKeyPressed(const sf::Event::KeyPressed& key);
    void handleTextEntered(const sf::Event::TextEntered& text);
    void handleMousePressed(sf::Vector2f p, sf::Mouse::Button button);
    void handleMouseReleased(sf::Vector2f p, sf::Mouse::Button button);
    void handleScroll(sf::Vector2f p, float delta);

    void handleMenuClick(sf::Vector2f p);
    void handleGameClick(sf::Vector2f p);
    void handleBoardPress(sf::Vector2f p);
    void tryMoveOrSelect(int row, int col);
    void confirmPromotion(char pieceUpper);
    void startMatchFromConfig();
    void syncModalFromOutcome();

    // Rendering
    void render();
    void drawText(const std::string& str, sf::Vector2f pos, unsigned size,
                  sf::Color color, bool centered = false, bool bold = false);
    void drawButton(const sf::FloatRect& rect, const std::string& label,
                    sf::Color fill, sf::Color outline, sf::Color textColor,
                    unsigned fontSize = 15, bool bold = true, float radius = 8.f);

    void drawMenuScreen();
    void drawBackgroundBoardSilhouette(sf::Vector2f center);
    void drawGameScreen();
    void drawPlayerBar(const sf::FloatRect& rect, bool isWhite, bool isActive);
    void drawBoard();
    void drawHudPanel();
    void drawPromotionModal();
    void drawDrawOfferModal();
    void drawGameOverModal();

    sf::RenderWindow window_;
    sf::View view_;
    sf::Font font_;

    Screen screen_ = Screen::Menu;
    Modal modal_ = Modal::None;
    ActiveInput activeInput_ = ActiveInput::None;

    GameConfig config_;
    ChessSession session_;

    bool flipped_ = false;
    sf::Vector2f mousePos_{0.f, 0.f};

    std::optional<std::pair<int, int>> selected_;
    std::vector<Move> legalMoves_;

    // Drag-and-drop state
    bool dragging_ = false;
    std::optional<std::pair<int, int>> dragOrigin_;
    char dragPiece_ = '.';

    // Promotion modal state
    std::optional<Move> pendingPromotion_;
    char promoHoverChoice_ = 'Q';

    // Move history scroll state (in rows)
    float historyScroll_ = 0.f;
    std::size_t lastHistoryCount_ = 0;

    // Subtle toast / status banner timer
    std::string statusToast_;
    float toastTimer_ = 0.f;

    sf::Clock frameClock_;
};

} // namespace gui

#endif // CHESSMASTER_GUI_APP_H
