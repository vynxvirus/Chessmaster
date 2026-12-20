#include "GuiApp.h"
#include "PieceRenderer.h"
#include "Theme.h"

#include <algorithm>
#include <cctype>
#include <cmath>
#include <filesystem>
#include <iostream>
#include <sstream>

namespace gui {
namespace {

bool isWhitePiece(char c) { return c >= 'A' && c <= 'Z'; }

char upperChar(char c) {
    return static_cast<char>(std::toupper(static_cast<unsigned char>(c)));
}

sf::Color blendColor(sf::Color a, sf::Color b) {
    return sf::Color(
        static_cast<std::uint8_t>(std::min(255, int(a.r) + int(b.r))),
        static_cast<std::uint8_t>(std::min(255, int(a.g) + int(b.g))),
        static_cast<std::uint8_t>(std::min(255, int(a.b) + int(b.b))),
        a.a
    );
}

std::string drawDeclineMsg(GameMode mode) {
    return (mode == GameMode::HumanVsComputer)
        ? "Computer declined the draw offer."
        : "Draw offer declined.";
}

} // namespace

GuiApp::GuiApp() = default;

bool GuiApp::init() {
    sf::ContextSettings settings;
    settings.antiAliasingLevel = 4;

    window_.create(sf::VideoMode({1280u, 720u}), "CHESS MASTER", sf::Style::Default,
                   sf::State::Windowed, settings);
    window_.setMinimumSize(sf::Vector2u{960u, 540u});
    window_.setFramerateLimit(60);

    updateView(window_.getSize().x, window_.getSize().y);

    const char* fontCandidates[] = {
        "assets/fonts/font.ttf",
        "C:/Windows/Fonts/segoeui.ttf",
        "C:/Windows/Fonts/arial.ttf",
        "C:/Windows/Fonts/calibri.ttf"
    };
    bool loaded = false;
    for (const char* path : fontCandidates) {
        if (!std::filesystem::exists(path)) continue;
        if (font_.openFromFile(path)) {
            loaded = true;
            break;
        }
    }
    if (!loaded) {
        std::cerr << "Error: Could not load a TTF font (tried Segoe UI, Arial, Calibri).\n";
        return false;
    }

    frameClock_.restart();
    return true;
}

int GuiApp::run() {
    while (window_.isOpen()) {
        double dt = frameClock_.restart().asSeconds();
        if (dt > 0.1) dt = 0.1; // Prevent huge clock jumps if window is dragged

        handleEvents();

        if (toastTimer_ > 0.f) {
            toastTimer_ -= static_cast<float>(dt);
            if (toastTimer_ <= 0.f) statusToast_.clear();
        }

        if (screen_ == Screen::Game && modal_ == Modal::None) {
            session_.update(dt);
            syncModalFromOutcome();

            // Auto-scroll move history to latest move when a new move arrives
            if (session_.history().size() != lastHistoryCount_) {
                lastHistoryCount_ = session_.history().size();
                if (selected_ && !session_.isHumanTurn()) {
                    selected_.reset();
                    legalMoves_.clear();
                }
                const int fullMoves = static_cast<int>((lastHistoryCount_ + 1) / 2);
                const float visibleRows = 10.f;
                historyScroll_ = std::max(0.f, static_cast<float>(fullMoves) - visibleRows);
            }
        }

        render();
    }
    return 0;
}

// -----------------------------------------------------------------------------
// Layout Definitions (Single Source of Truth)
// -----------------------------------------------------------------------------

GuiApp::MenuLayout GuiApp::menuLayout() const {
    MenuLayout l;
    l.navPlay  = theme::makeRect(16.f, 128.f, 238.f, 46.f);
    l.navExit  = theme::makeRect(16.f, 650.f, 238.f, 44.f);
    l.card     = theme::makeRect(465.f, 78.f, 620.f, 564.f);

    l.modeHvh  = theme::makeRect(505.f, 190.f, 265.f, 44.f);
    l.modeHvc  = theme::makeRect(780.f, 190.f, 265.f, 44.f);

    l.inputP1  = theme::makeRect(505.f, 282.f, 265.f, 44.f);
    l.inputP2  = theme::makeRect(780.f, 282.f, 265.f, 44.f);

    l.sideCards[0] = theme::makeRect(505.f, 374.f, 173.f, 76.f);
    l.sideCards[1] = theme::makeRect(688.f, 374.f, 174.f, 76.f);
    l.sideCards[2] = theme::makeRect(872.f, 374.f, 173.f, 76.f);

    const float tw = 127.5f;
    const float gap = 10.f;
    for (int i = 0; i < 4; ++i) {
        l.timeCards[i] = theme::makeRect(505.f + i * (tw + gap), 498.f, tw, 56.f);
    }

    l.startBtn = theme::makeRect(505.f, 574.f, 540.f, 48.f);
    return l;
}

GuiApp::GameLayout GuiApp::gameLayout() const {
    GameLayout l;
    l.topNewGame   = theme::makeRect(1018.f, 12.f, 118.f, 34.f);
    l.topMenu      = theme::makeRect(1146.f, 12.f, 118.f, 34.f);

    l.topPlayerBar = theme::makeRect(168.f, 70.f, 512.f, 48.f);
    l.boardRect    = theme::makeRect(168.f, 128.f, 512.f, 512.f);
    l.botPlayerBar = theme::makeRect(168.f, 650.f, 512.f, 48.f);

    l.hudCard      = theme::makeRect(722.f, 70.f, 390.f, 628.f);
    l.historyBox   = theme::makeRect(740.f, 196.f, 354.f, 308.f);

    l.btnUndo      = theme::makeRect(740.f, 524.f, 171.f, 42.f);
    l.btnDraw      = theme::makeRect(923.f, 524.f, 171.f, 42.f);
    l.btnResign    = theme::makeRect(740.f, 576.f, 171.f, 42.f);
    l.btnFlip      = theme::makeRect(923.f, 576.f, 171.f, 42.f);
    l.btnNewGame   = theme::makeRect(740.f, 632.f, 354.f, 46.f);
    return l;
}

GuiApp::PromoLayout GuiApp::promoLayout() const {
    PromoLayout l;
    l.card = theme::makeRect(410.f, 224.f, 460.f, 272.f);
    for (int i = 0; i < 4; ++i) {
        l.pieceCards[i] = theme::makeRect(430.f + i * 108.f, 326.f, 96.f, 118.f);
    }
    return l;
}

GuiApp::DrawLayout GuiApp::drawLayout() const {
    DrawLayout l;
    l.card       = theme::makeRect(440.f, 250.f, 400.f, 220.f);
    l.btnAccept  = theme::makeRect(472.f, 394.f, 160.f, 46.f);
    l.btnDecline = theme::makeRect(648.f, 394.f, 160.f, 46.f);
    return l;
}

GuiApp::GameOverLayout GuiApp::gameOverLayout() const {
    GameOverLayout l;
    l.card         = theme::makeRect(420.f, 194.f, 440.f, 332.f);
    l.btnPlayAgain = theme::makeRect(456.f, 448.f, 176.f, 46.f);
    l.btnMainMenu  = theme::makeRect(648.f, 448.f, 176.f, 46.f);
    return l;
}

// -----------------------------------------------------------------------------
// Coordinate & View Scaling
// -----------------------------------------------------------------------------

void GuiApp::updateView(unsigned winWidth, unsigned winHeight) {
    if (winWidth == 0 || winHeight == 0) return;
    const float targetAspect = theme::kWindowWidth / theme::kWindowHeight;
    const float windowAspect = static_cast<float>(winWidth) / static_cast<float>(winHeight);

    sf::FloatRect viewport({0.f, 0.f}, {1.f, 1.f});
    if (windowAspect > targetAspect) {
        const float w = targetAspect / windowAspect;
        viewport.position.x = (1.f - w) * 0.5f;
        viewport.size.x = w;
    } else if (windowAspect < targetAspect) {
        const float h = windowAspect / targetAspect;
        viewport.position.y = (1.f - h) * 0.5f;
        viewport.size.y = h;
    }

    view_.setSize({theme::kWindowWidth, theme::kWindowHeight});
    view_.setCenter({theme::kWindowWidth * 0.5f, theme::kWindowHeight * 0.5f});
    view_.setViewport(viewport);
    window_.setView(view_);
}

sf::Vector2f GuiApp::mouseToCanvas(sf::Vector2i pixelPos) const {
    return window_.mapPixelToCoords(pixelPos, view_);
}

sf::Vector2f GuiApp::squareTopLeft(int row, int col) const {
    const auto g = gameLayout();
    const float sq = g.boardRect.size.x / 8.f;
    const int drawRow = flipped_ ? (7 - row) : row;
    const int drawCol = flipped_ ? (7 - col) : col;
    return {g.boardRect.position.x + drawCol * sq,
            g.boardRect.position.y + drawRow * sq};
}

std::optional<std::pair<int, int>> GuiApp::pointToSquare(sf::Vector2f p) const {
    const auto g = gameLayout();
    if (!theme::contains(g.boardRect, p)) return std::nullopt;
    const float sq = g.boardRect.size.x / 8.f;
    int drawCol = static_cast<int>((p.x - g.boardRect.position.x) / sq);
    int drawRow = static_cast<int>((p.y - g.boardRect.position.y) / sq);
    if (drawCol < 0 || drawCol > 7 || drawRow < 0 || drawRow > 7) return std::nullopt;
    int row = flipped_ ? (7 - drawRow) : drawRow;
    int col = flipped_ ? (7 - drawCol) : drawCol;
    return std::make_pair(row, col);
}

// -----------------------------------------------------------------------------
// Events
// -----------------------------------------------------------------------------

void GuiApp::handleEvents() {
    while (const std::optional<sf::Event> event = window_.pollEvent()) {
        if (event->is<sf::Event::Closed>()) {
            window_.close();
            continue;
        }
        if (const auto* resized = event->getIf<sf::Event::Resized>()) {
            updateView(resized->size.x, resized->size.y);
            continue;
        }
        if (const auto* moved = event->getIf<sf::Event::MouseMoved>()) {
            mousePos_ = mouseToCanvas(moved->position);
            continue;
        }
        if (const auto* key = event->getIf<sf::Event::KeyPressed>()) {
            handleKeyPressed(*key);
            continue;
        }
        if (const auto* text = event->getIf<sf::Event::TextEntered>()) {
            handleTextEntered(*text);
            continue;
        }
        if (const auto* press = event->getIf<sf::Event::MouseButtonPressed>()) {
            mousePos_ = mouseToCanvas(press->position);
            handleMousePressed(mousePos_, press->button);
            continue;
        }
        if (const auto* release = event->getIf<sf::Event::MouseButtonReleased>()) {
            mousePos_ = mouseToCanvas(release->position);
            handleMouseReleased(mousePos_, release->button);
            continue;
        }
        if (const auto* wheel = event->getIf<sf::Event::MouseWheelScrolled>()) {
            mousePos_ = mouseToCanvas(wheel->position);
            handleScroll(mousePos_, wheel->delta);
            continue;
        }
    }
}

void GuiApp::handleKeyPressed(const sf::Event::KeyPressed& key) {
    if (modal_ == Modal::Promotion) {
        if (key.code == sf::Keyboard::Key::Q) { confirmPromotion('Q'); return; }
        if (key.code == sf::Keyboard::Key::R) { confirmPromotion('R'); return; }
        if (key.code == sf::Keyboard::Key::B) { confirmPromotion('B'); return; }
        if (key.code == sf::Keyboard::Key::N) { confirmPromotion('N'); return; }
        if (key.code == sf::Keyboard::Key::Escape) {
            modal_ = Modal::None;
            pendingPromotion_.reset();
        }
        return;
    }

    if (modal_ == Modal::DrawOffer) {
        if (key.code == sf::Keyboard::Key::Escape) modal_ = Modal::None;
        return;
    }

    if (screen_ == Screen::Menu) {
        if (key.code == sf::Keyboard::Key::Enter) {
            if (activeInput_ != ActiveInput::None) {
                activeInput_ = ActiveInput::None;
            } else {
                startMatchFromConfig();
            }
        } else if (key.code == sf::Keyboard::Key::Escape) {
            activeInput_ = ActiveInput::None;
        }
        return;
    }

    if (screen_ == Screen::Game && modal_ == Modal::None) {
        if (key.code == sf::Keyboard::Key::Escape) {
            selected_.reset();
            legalMoves_.clear();
            dragging_ = false;
            dragOrigin_.reset();
        } else if (key.code == sf::Keyboard::Key::F) {
            flipped_ = !flipped_;
        }
    }
}

void GuiApp::handleTextEntered(const sf::Event::TextEntered& text) {
    if (screen_ != Screen::Menu || activeInput_ == ActiveInput::None) return;
    std::string& target = (activeInput_ == ActiveInput::Player1)
        ? config_.player1Name : config_.player2Name;

    const char32_t code = text.unicode;
    if (code == 8) { // Backspace
        if (!target.empty()) target.pop_back();
    } else if (code >= 32 && code < 127) {
        if (target.size() < 16) {
            target.push_back(static_cast<char>(code));
        }
    }
}

void GuiApp::handleMousePressed(sf::Vector2f p, sf::Mouse::Button button) {
    if (button != sf::Mouse::Button::Left) return;

    if (modal_ == Modal::Promotion) {
        const auto pl = promoLayout();
        const char choices[4] = {'Q', 'R', 'B', 'N'};
        for (int i = 0; i < 4; ++i) {
            if (theme::contains(pl.pieceCards[i], p)) {
                confirmPromotion(choices[i]);
                return;
            }
        }
        return;
    }

    if (modal_ == Modal::DrawOffer) {
        const auto dl = drawLayout();
        if (theme::contains(dl.btnAccept, p)) {
            session_.acceptDraw();
            modal_ = Modal::GameOver;
        } else if (theme::contains(dl.btnDecline, p)) {
            modal_ = Modal::None;
            statusToast_ = drawDeclineMsg(config_.mode);
            toastTimer_ = 2.5f;
        }
        return;
    }

    if (modal_ == Modal::GameOver) {
        const auto gol = gameOverLayout();
        if (theme::contains(gol.btnPlayAgain, p)) {
            startMatchFromConfig();
        } else if (theme::contains(gol.btnMainMenu, p)) {
            modal_ = Modal::None;
            screen_ = Screen::Menu;
        }
        return;
    }

    if (screen_ == Screen::Menu) {
        handleMenuClick(p);
    } else {
        handleGameClick(p);
    }
}

void GuiApp::handleMouseReleased(sf::Vector2f p, sf::Mouse::Button button) {
    if (button != sf::Mouse::Button::Left || !dragging_) return;

    const auto origin = dragOrigin_;
    dragging_ = false;
    dragOrigin_.reset();
    dragPiece_ = '.';

    if (screen_ != Screen::Game || modal_ != Modal::None || !origin) return;

    auto dest = pointToSquare(p);
    if (!dest) return;
    if (dest->first == origin->first && dest->second == origin->second) {
        // Released on same square -> keep selected for click-to-move
        return;
    }

    selected_ = origin;
    legalMoves_ = session_.legalMovesFrom(origin->first, origin->second);
    tryMoveOrSelect(dest->first, dest->second);
}

void GuiApp::handleScroll(sf::Vector2f p, float delta) {
    if (screen_ != Screen::Game) return;
    const auto g = gameLayout();
    if (!theme::contains(g.historyBox, p)) return;

    const int fullMoves = static_cast<int>((session_.history().size() + 1) / 2);
    const float maxScroll = std::max(0.f, static_cast<float>(fullMoves) - 10.f);
    historyScroll_ -= delta * 1.5f;
    historyScroll_ = std::clamp(historyScroll_, 0.f, maxScroll);
}

void GuiApp::handleMenuClick(sf::Vector2f p) {
    const auto m = menuLayout();
    activeInput_ = ActiveInput::None;

    if (theme::contains(m.navExit, p)) {
        window_.close();
        return;
    }
    if (theme::contains(m.modeHvh, p)) {
        config_.mode = GameMode::HumanVsHuman;
        return;
    }
    if (theme::contains(m.modeHvc, p)) {
        config_.mode = GameMode::HumanVsComputer;
        return;
    }
    if (theme::contains(m.inputP1, p)) {
        activeInput_ = ActiveInput::Player1;
        return;
    }
    if (config_.mode == GameMode::HumanVsHuman && theme::contains(m.inputP2, p)) {
        activeInput_ = ActiveInput::Player2;
        return;
    }

    const SideChoice sides[3] = {SideChoice::White, SideChoice::Random, SideChoice::Black};
    for (int i = 0; i < 3; ++i) {
        if (theme::contains(m.sideCards[i], p)) {
            config_.sideChoice = sides[i];
            return;
        }
    }

    const TimePreset presets[4] = {
        TimePreset::Bullet, TimePreset::Blitz, TimePreset::Rapid, TimePreset::Untimed
    };
    for (int i = 0; i < 4; ++i) {
        if (theme::contains(m.timeCards[i], p)) {
            config_.timePreset = presets[i];
            return;
        }
    }

    if (theme::contains(m.startBtn, p)) {
        startMatchFromConfig();
    }
}

void GuiApp::handleGameClick(sf::Vector2f p) {
    const auto g = gameLayout();

    if (theme::contains(g.topMenu, p)) {
        screen_ = Screen::Menu;
        modal_ = Modal::None;
        selected_.reset();
        legalMoves_.clear();
        return;
    }
    if (theme::contains(g.topNewGame, p) || theme::contains(g.btnNewGame, p)) {
        startMatchFromConfig();
        return;
    }
    if (theme::contains(g.btnFlip, p)) {
        flipped_ = !flipped_;
        return;
    }
    if (theme::contains(g.btnUndo, p)) {
        if (session_.undoLastMove()) {
            selected_.reset();
            legalMoves_.clear();
            lastHistoryCount_ = session_.history().size();
            statusToast_ = "Move undone.";
            toastTimer_ = 1.6f;
        }
        return;
    }
    if (theme::contains(g.btnResign, p)) {
        if (!session_.isGameOver()) {
            session_.resignCurrentPlayer();
            modal_ = Modal::GameOver;
        }
        return;
    }
    if (theme::contains(g.btnDraw, p)) {
        if (!session_.isGameOver()) {
            if (config_.mode == GameMode::HumanVsComputer) {
                // Computer declines when materially ahead, accepts otherwise if >= 20 plies
                int bal = session_.materialBalanceWhite();
                bool aiWhite = (session_.whitePlayer().getName() == "Computer");
                int aiAdv = aiWhite ? bal : -bal;
                if (aiAdv <= 0 && session_.history().size() >= 20) {
                    session_.acceptDraw();
                    modal_ = Modal::GameOver;
                } else {
                    statusToast_ = drawDeclineMsg(config_.mode);
                    toastTimer_ = 2.5f;
                }
            } else {
                modal_ = Modal::DrawOffer;
            }
        }
        return;
    }

    handleBoardPress(p);
}

void GuiApp::handleBoardPress(sf::Vector2f p) {
    if (session_.isGameOver() || !session_.isHumanTurn()) return;
    auto sq = pointToSquare(p);
    if (!sq) {
        selected_.reset();
        legalMoves_.clear();
        return;
    }

    char piece = session_.state().sq[sq->first][sq->second];
    bool friendly = (piece != '.' && isWhitePiece(piece) == session_.isWhiteToMove());

    if (selected_) {
        // Check if clicking a legal destination first
        for (const Move& m : legalMoves_) {
            if (m.toRow == sq->first && m.toCol == sq->second) {
                tryMoveOrSelect(sq->first, sq->second);
                return;
            }
        }
    }

    if (friendly) {
        selected_ = sq;
        legalMoves_ = session_.legalMovesFrom(sq->first, sq->second);
        dragging_ = true;
        dragOrigin_ = sq;
        dragPiece_ = piece;
    } else {
        selected_.reset();
        legalMoves_.clear();
    }
}

void GuiApp::tryMoveOrSelect(int row, int col) {
    if (!selected_) return;
    for (const Move& m : legalMoves_) {
        if (m.toRow == row && m.toCol == col) {
            if (session_.requiresPromotion(m)) {
                pendingPromotion_ = m;
                promoHoverChoice_ = 'Q';
                modal_ = Modal::Promotion;
                selected_.reset();
                legalMoves_.clear();
            } else {
                session_.tryApplyHumanMove(m, 0);
                selected_.reset();
                legalMoves_.clear();
                syncModalFromOutcome();
            }
            return;
        }
    }

    char clicked = session_.state().sq[row][col];
    if (clicked != '.' && isWhitePiece(clicked) == session_.isWhiteToMove()) {
        selected_ = std::make_pair(row, col);
        legalMoves_ = session_.legalMovesFrom(row, col);
    } else {
        selected_.reset();
        legalMoves_.clear();
    }
}

void GuiApp::confirmPromotion(char pieceUpper) {
    if (!pendingPromotion_) {
        modal_ = Modal::None;
        return;
    }
    session_.tryApplyHumanMove(*pendingPromotion_, pieceUpper);
    pendingPromotion_.reset();
    modal_ = Modal::None;
    syncModalFromOutcome();
}

void GuiApp::startMatchFromConfig() {
    session_.startNewGame(config_);
    flipped_ = session_.flippedDefault();
    screen_ = Screen::Game;
    modal_ = Modal::None;
    activeInput_ = ActiveInput::None;
    selected_.reset();
    legalMoves_.clear();
    dragging_ = false;
    dragOrigin_.reset();
    pendingPromotion_.reset();
    historyScroll_ = 0.f;
    lastHistoryCount_ = 0;
    statusToast_.clear();
    toastTimer_ = 0.f;
}

void GuiApp::syncModalFromOutcome() {
    if (session_.isGameOver() && modal_ == Modal::None) {
        modal_ = Modal::GameOver;
    }
}

// -----------------------------------------------------------------------------
// Rendering Helpers
// -----------------------------------------------------------------------------

void GuiApp::drawText(const std::string& str, sf::Vector2f pos, unsigned size,
                      sf::Color color, bool centered, bool bold) {
    sf::Text text(font_);
    text.setString(str);
    text.setCharacterSize(size);
    text.setFillColor(color);
    if (bold) text.setStyle(sf::Text::Bold);
    if (centered) {
        sf::FloatRect b = text.getLocalBounds();
        text.setOrigin({b.position.x + b.size.x * 0.5f,
                        b.position.y + b.size.y * 0.5f});
    }
    text.setPosition(pos);
    window_.draw(text);
}

void GuiApp::drawButton(const sf::FloatRect& rect, const std::string& label,
                        sf::Color fill, sf::Color outline, sf::Color textColor,
                        unsigned fontSize, bool bold, float radius) {
    const bool hovered = (modal_ == Modal::None) && theme::contains(rect, mousePos_);
    sf::Color finalFill = hovered ? blendColor(fill, sf::Color(16, 16, 16, 0)) : fill;
    theme::drawRoundedRect(window_, rect, radius, finalFill, outline, 1.5f);
    drawText(label,
             {rect.position.x + rect.size.x * 0.5f,
              rect.position.y + rect.size.y * 0.5f},
             fontSize, textColor, true, bold);
}

void GuiApp::render() {
    window_.clear(theme::kAppBg);

    if (screen_ == Screen::Menu) {
        drawMenuScreen();
    } else {
        drawGameScreen();
    }

    if (modal_ == Modal::Promotion) {
        drawPromotionModal();
    } else if (modal_ == Modal::DrawOffer) {
        drawDrawOfferModal();
    } else if (modal_ == Modal::GameOver) {
        drawGameOverModal();
    }

    window_.display();
}

// -----------------------------------------------------------------------------
// Screen 1 — Main Menu & New Game Setup
// -----------------------------------------------------------------------------

void GuiApp::drawBackgroundBoardSilhouette(sf::Vector2f center) {
    const float sq = 76.f;
    const float boardSize = sq * 8.f;
    sf::Transform t;
    t.translate(center);
    t.rotate(sf::degrees(-12.f));
    t.translate({-boardSize * 0.5f, -boardSize * 0.5f});

    sf::RenderStates states(t);
    sf::RectangleShape border({boardSize + 18.f, boardSize + 18.f});
    border.setPosition({-9.f, -9.f});
    border.setFillColor(sf::Color(255, 255, 255, 5));
    border.setOutlineColor(sf::Color(255, 255, 255, 10));
    border.setOutlineThickness(2.f);
    window_.draw(border, states);

    for (int r = 0; r < 8; ++r) {
        for (int c = 0; c < 8; ++c) {
            if ((r + c) % 2 == 0) continue;
            sf::RectangleShape cell({sq, sq});
            cell.setPosition({c * sq, r * sq});
            cell.setFillColor(sf::Color(255, 255, 255, 7));
            window_.draw(cell, states);
        }
    }
}

void GuiApp::drawMenuScreen() {
    const auto m = menuLayout();

    // Subtle decorative board behind the setup card
    drawBackgroundBoardSilhouette({775.f, 360.f});

    // Left Sidebar
    sf::RectangleShape sidebar({270.f, theme::kWindowHeight});
    sidebar.setFillColor(theme::kSidebarBg);
    window_.draw(sidebar);

    sf::RectangleShape divLine({1.f, theme::kWindowHeight});
    divLine.setPosition({270.f, 0.f});
    divLine.setFillColor(theme::kBorder);
    window_.draw(divLine);

    // Brand Logo
    PieceRenderer::drawCrownIcon(window_, {48.f, 54.f}, 34.f, theme::kGold);
    drawText("CHESS", {78.f, 29.f}, 24, theme::kGold, false, true);
    drawText("MASTER", {78.f, 54.f}, 20, theme::kTextPrimary, false, true);

    // Active Play nav button
    theme::drawRoundedRect(window_, m.navPlay, 8.f, theme::kGoldSoftBg,
                           sf::Color(212, 163, 89, 100), 1.f);
    PieceRenderer::drawPiece(window_, 'P', {44.f, m.navPlay.position.y + 23.f}, 22.f, false);
    drawText("Play", {68.f, m.navPlay.position.y + 13.f}, 17, theme::kGold, false, true);

    // Info note on sidebar
    drawText("Classic OOP Chess", {28.f, 206.f}, 13, theme::kTextDim);
    drawText("SFML 3 Desktop UI", {28.f, 226.f}, 13, theme::kTextDim);

    // Exit button
    const bool exitHover = theme::contains(m.navExit, mousePos_);
    theme::drawRoundedRect(window_, m.navExit, 8.f,
                           exitHover ? theme::kDangerBg : sf::Color::Transparent,
                           exitHover ? theme::kCheckRed : theme::kBorder, 1.f);
    drawText("Exit",
             {m.navExit.position.x + m.navExit.size.x * 0.5f,
              m.navExit.position.y + m.navExit.size.y * 0.5f},
             16, exitHover ? theme::kCheckRed : theme::kTextMuted, true, true);

    // Setup Card
    theme::drawRoundedRect(window_, m.card, 14.f, theme::kCardBg, theme::kBorder, 1.5f);
    drawText("New Game Setup", {505.f, 102.f}, 26, theme::kTextPrimary, false, true);
    drawText("Choose your mode, players, side, and time control.",
             {505.f, 136.f}, 13, theme::kTextMuted);

    // GAME MODE
    drawText("GAME MODE", {505.f, 168.f}, 12, theme::kTextMuted, false, true);
    const bool isHvh = (config_.mode == GameMode::HumanVsHuman);
    drawButton(m.modeHvh, "Human vs Human",
               isHvh ? theme::kGoldSoftBg : theme::kPanelBg,
               isHvh ? theme::kGold : theme::kBorder,
               isHvh ? theme::kGoldBright : theme::kTextPrimary, 15, isHvh);
    drawButton(m.modeHvc, "Human vs Computer",
               !isHvh ? theme::kGoldSoftBg : theme::kPanelBg,
               !isHvh ? theme::kGold : theme::kBorder,
               !isHvh ? theme::kGoldBright : theme::kTextPrimary, 15, !isHvh);

    // PLAYERS
    drawText("PLAYERS", {505.f, 258.f}, 12, theme::kTextMuted, false, true);
    auto drawNameInput = [&](const sf::FloatRect& rect, const std::string& value,
                             bool focused, bool disabled, bool whiteDot) {
        sf::Color fill = disabled ? theme::kDisabledBg : theme::kPanelBg;
        sf::Color outline = focused ? theme::kGold : theme::kBorder;
        theme::drawRoundedRect(window_, rect, 8.f, fill, outline, focused ? 2.f : 1.2f);

        sf::CircleShape dot(6.f, 16);
        dot.setOrigin({6.f, 6.f});
        dot.setPosition({rect.position.x + 20.f, rect.position.y + rect.size.y * 0.5f});
        dot.setFillColor(whiteDot ? theme::kWhitePieceFill : theme::kBlackPieceFill);
        dot.setOutlineColor(whiteDot ? sf::Color(110, 110, 110) : sf::Color(190, 190, 190));
        dot.setOutlineThickness(1.2f);
        window_.draw(dot);

        std::string display = value;
        if (focused) display.push_back('|');
        drawText(display, {rect.position.x + 36.f, rect.position.y + 13.f},
                 15, disabled ? theme::kTextDim : theme::kTextPrimary);
    };

    drawNameInput(m.inputP1, config_.player1Name,
                  activeInput_ == ActiveInput::Player1, false, true);
    drawNameInput(m.inputP2, isHvh ? config_.player2Name : "Computer (AI)",
                  activeInput_ == ActiveInput::Player2 && isHvh, !isHvh, false);

    // PLAY AS
    drawText("PLAY AS  (Player 1)", {505.f, 350.f}, 12, theme::kTextMuted, false, true);
    const char* sideLabels[3] = {"White", "Random", "Black"};
    const SideChoice sideVals[3] = {SideChoice::White, SideChoice::Random, SideChoice::Black};
    for (int i = 0; i < 3; ++i) {
        bool selected = (config_.sideChoice == sideVals[i]);
        bool hovered = theme::contains(m.sideCards[i], mousePos_);
        sf::Color fill = selected ? theme::kGoldSoftBg : (hovered ? theme::kPanelHover : theme::kPanelBg);
        sf::Color outline = selected ? theme::kGold : theme::kBorder;
        theme::drawRoundedRect(window_, m.sideCards[i], 8.f, fill, outline, selected ? 2.f : 1.2f);

        sf::Vector2f cx(m.sideCards[i].position.x + m.sideCards[i].size.x * 0.5f,
                        m.sideCards[i].position.y + 28.f);
        if (i == 0) {
            PieceRenderer::drawPiece(window_, 'K', cx, 32.f, false);
        } else if (i == 2) {
            PieceRenderer::drawPiece(window_, 'k', cx, 32.f, false);
        } else {
            PieceRenderer::drawPiece(window_, 'K', {cx.x - 12.f, cx.y}, 26.f, false);
            PieceRenderer::drawPiece(window_, 'k', {cx.x + 12.f, cx.y}, 26.f, false);
        }
        drawText(sideLabels[i], {cx.x, m.sideCards[i].position.y + 58.f},
                 13, selected ? theme::kGoldBright : theme::kTextPrimary, true, selected);
    }

    // TIME CONTROL
    drawText("TIME CONTROL", {505.f, 474.f}, 12, theme::kTextMuted, false, true);
    const TimePreset presets[4] = {
        TimePreset::Bullet, TimePreset::Blitz, TimePreset::Rapid, TimePreset::Untimed
    };
    for (int i = 0; i < 4; ++i) {
        const TimeControlConfig tc = ChessSession::timeConfig(presets[i]);
        bool selected = (config_.timePreset == presets[i]);
        bool hovered = theme::contains(m.timeCards[i], mousePos_);
        sf::Color fill = selected ? theme::kGoldSoftBg : (hovered ? theme::kPanelHover : theme::kPanelBg);
        sf::Color outline = selected ? theme::kGold : theme::kBorder;
        theme::drawRoundedRect(window_, m.timeCards[i], 8.f, fill, outline, selected ? 2.f : 1.2f);

        float cx = m.timeCards[i].position.x + m.timeCards[i].size.x * 0.5f;
        drawText(tc.label, {cx, m.timeCards[i].position.y + 19.f},
                 14, selected ? theme::kGoldBright : theme::kTextPrimary, true, true);
        drawText(tc.subLabel, {cx, m.timeCards[i].position.y + 39.f},
                 12, selected ? theme::kGold : theme::kTextMuted, true);
    }

    // START GAME CTA
    bool startHover = theme::contains(m.startBtn, mousePos_);
    theme::drawRoundedRect(window_, m.startBtn, 9.f,
                           startHover ? theme::kGoldBright : theme::kGold);
    drawText("START GAME",
             {m.startBtn.position.x + m.startBtn.size.x * 0.5f,
              m.startBtn.position.y + m.startBtn.size.y * 0.5f},
             17, theme::kTextOnGold, true, true);
}

// -----------------------------------------------------------------------------
// Screen 2 — Main Gameplay Screen & In-Game HUD
// -----------------------------------------------------------------------------

void GuiApp::drawGameScreen() {
    const auto g = gameLayout();

    // Top App Bar
    sf::RectangleShape topBar({theme::kWindowWidth, 56.f});
    topBar.setFillColor(theme::kTopBarBg);
    window_.draw(topBar);
    sf::RectangleShape topBorder({theme::kWindowWidth, 1.f});
    topBorder.setPosition({0.f, 56.f});
    topBorder.setFillColor(theme::kBorder);
    window_.draw(topBorder);

    PieceRenderer::drawCrownIcon(window_, {34.f, 28.f}, 24.f, theme::kGold);
    drawText("CHESS MASTER", {56.f, 16.f}, 19, theme::kGold, false, true);

    std::string modeBadge = (config_.mode == GameMode::HumanVsHuman)
        ? "Human vs Human" : "Human vs Computer";
    drawText(modeBadge + "  |  " + session_.timeInfo().label +
             (session_.timeInfo().untimed ? "" : " " + session_.timeInfo().subLabel),
             {242.f, 20.f}, 13, theme::kTextMuted);

    drawButton(g.topNewGame, "New Game", theme::kPanelBg, theme::kBorder, theme::kTextPrimary, 13, true, 7.f);
    drawButton(g.topMenu, "Main Menu", theme::kPanelBg, theme::kBorder, theme::kTextPrimary, 13, true, 7.f);

    // Player bars
    const bool topIsWhite = flipped_;
    const bool botIsWhite = !flipped_;
    drawPlayerBar(g.topPlayerBar, topIsWhite,
                  !session_.isGameOver() && (session_.isWhiteToMove() == topIsWhite));
    drawPlayerBar(g.botPlayerBar, botIsWhite,
                  !session_.isGameOver() && (session_.isWhiteToMove() == botIsWhite));

    drawBoard();
    drawHudPanel();

    // Toast notification banner if active
    if (!statusToast_.empty()) {
        sf::FloatRect toast = theme::makeRect(g.boardRect.position.x + 116.f,
                                              g.boardRect.position.y + 12.f, 280.f, 34.f);
        theme::drawRoundedRect(window_, toast, 8.f, sf::Color(20, 23, 28, 225), theme::kGold, 1.2f);
        drawText(statusToast_,
                 {toast.position.x + toast.size.x * 0.5f, toast.position.y + 17.f},
                 13, theme::kTextPrimary, true, true);
    }
}

void GuiApp::drawPlayerBar(const sf::FloatRect& rect, bool isWhite, bool isActive) {
    theme::drawRoundedRect(window_, rect, 9.f, theme::kCardBg,
                           isActive ? theme::kGold : theme::kBorder,
                           isActive ? 1.8f : 1.f);

    // Avatar badge
    const float avCx = rect.position.x + 26.f;
    const float avCy = rect.position.y + rect.size.y * 0.5f;
    sf::CircleShape av(15.f, 20);
    av.setOrigin({15.f, 15.f});
    av.setPosition({avCx, avCy});
    av.setFillColor(isWhite ? theme::kWhitePieceFill : theme::kPanelBg);
    av.setOutlineColor(isActive ? theme::kGold : theme::kBorderLight);
    av.setOutlineThickness(1.5f);
    window_.draw(av);
    PieceRenderer::drawPiece(window_, isWhite ? 'K' : 'k', {avCx, avCy}, 20.f, false);

    // Name & color label
    const auto& player = isWhite ? session_.whitePlayer() : session_.blackPlayer();
    drawText(player.getName() + (isWhite ? " (White)" : " (Black)"),
             {rect.position.x + 50.f, rect.position.y + 7.f},
             14, theme::kTextPrimary, false, true);

    // Captured piece icons row
    auto captured = isWhite ? session_.capturedByWhite() : session_.capturedByBlack();
    float px = rect.position.x + 58.f;
    const float py = rect.position.y + 33.f;
    const std::size_t maxShown = 14;
    for (std::size_t i = 0; i < captured.size() && i < maxShown; ++i) {
        PieceRenderer::drawPiece(window_, captured[i], {px, py}, 15.f, false);
        px += 13.f;
    }

    // Material advantage pill
    const int bal = session_.materialBalanceWhite();
    const int myAdv = isWhite ? bal : -bal;
    if (myAdv > 0) {
        std::string advText = "+" + std::to_string(myAdv);
        sf::FloatRect badge = theme::makeRect(px + 6.f, rect.position.y + 25.f, 28.f, 16.f);
        theme::drawRoundedRect(window_, badge, 5.f, theme::kGoldSoftBg, theme::kGold, 1.f);
        drawText(advText, {badge.position.x + 14.f, badge.position.y + 8.f},
                 10, theme::kGoldBright, true, true);
    }

    // Digital Clock
    const double secs = isWhite ? session_.whiteTime() : session_.blackTime();
    const bool lowTime = !session_.timeInfo().untimed && secs < 30.0 && secs > 0.0;
    sf::FloatRect clockRect = theme::makeRect(rect.position.x + rect.size.x - 102.f,
                                              rect.position.y + 8.f, 92.f, 32.f);
    sf::Color clkFill = isActive ? (lowTime ? theme::kDangerBg : theme::kGoldSoftBg) : theme::kCardBgAlt;
    sf::Color clkOut = isActive ? (lowTime ? theme::kCheckRed : theme::kGold) : theme::kBorder;
    sf::Color clkText = isActive ? (lowTime ? theme::kCheckRed : theme::kGoldBright) : theme::kTextMuted;
    theme::drawRoundedRect(window_, clockRect, 6.f, clkFill, clkOut, 1.f);

    drawText(ChessSession::formatClock(secs, session_.timeInfo().untimed),
             {clockRect.position.x + clockRect.size.x * 0.5f,
              clockRect.position.y + clockRect.size.y * 0.5f},
             session_.timeInfo().untimed ? 13 : 16, clkText, true, true);
}

void GuiApp::drawBoard() {
    const auto g = gameLayout();
    const float sq = g.boardRect.size.x / 8.f;

    // Subtle board frame
    sf::FloatRect frame = theme::makeRect(g.boardRect.position.x - 5.f,
                                          g.boardRect.position.y - 5.f,
                                          g.boardRect.size.x + 10.f,
                                          g.boardRect.size.y + 10.f);
    theme::drawRoundedRect(window_, frame, 6.f, sf::Color(52, 42, 34), theme::kBorderLight, 1.5f);

    // Draw 8x8 squares
    for (int r = 0; r < 8; ++r) {
        for (int c = 0; c < 8; ++c) {
            sf::Vector2f tl = squareTopLeft(r, c);
            sf::RectangleShape cell({sq, sq});
            cell.setPosition(tl);
            cell.setFillColor(((r + c) % 2 == 0) ? theme::kLightSquare : theme::kDarkSquare);
            window_.draw(cell);
        }
    }

    // Highlight last move
    if (session_.lastMove()) {
        const Move& lm = *session_.lastMove();
        for (auto sqPos : {std::make_pair(lm.fromRow, lm.fromCol),
                           std::make_pair(lm.toRow, lm.toCol)}) {
            sf::RectangleShape tint({sq, sq});
            tint.setPosition(squareTopLeft(sqPos.first, sqPos.second));
            tint.setFillColor(theme::kLastMoveTint);
            window_.draw(tint);
        }
    }

    // Highlight selected square
    if (selected_) {
        sf::RectangleShape sel({sq, sq});
        sel.setPosition(squareTopLeft(selected_->first, selected_->second));
        sel.setFillColor(theme::kSelectedTint);
        sel.setOutlineColor(theme::kGoldBright);
        sel.setOutlineThickness(-3.f);
        window_.draw(sel);
    }

    // Highlight king in check with red radial glow
    std::optional<std::pair<int, int>> checkedKing;
    if (session_.whiteInCheck()) checkedKing = session_.findKing(true);
    else if (session_.blackInCheck()) checkedKing = session_.findKing(false);

    if (checkedKing) {
        sf::Vector2f tl = squareTopLeft(checkedKing->first, checkedKing->second);
        sf::RectangleShape redSq({sq, sq});
        redSq.setPosition(tl);
        redSq.setFillColor(theme::kCheckGlow);
        window_.draw(redSq);

        sf::CircleShape glow(sq * 0.44f, 24);
        glow.setOrigin({glow.getRadius(), glow.getRadius()});
        glow.setPosition({tl.x + sq * 0.5f, tl.y + sq * 0.5f});
        glow.setFillColor(sf::Color(224, 79, 95, 115));
        window_.draw(glow);
    }

    // Draw algebraic coordinates along bottom rank and left file
    for (int i = 0; i < 8; ++i) {
        const bool lightFile = (7 + i) % 2 == 0;
        const char fileChar = static_cast<char>('a' + (flipped_ ? (7 - i) : i));
        const char rankChar = static_cast<char>('8' - (flipped_ ? (7 - i) : i));

        drawText(std::string(1, fileChar),
                 {g.boardRect.position.x + i * sq + sq - 11.f,
                  g.boardRect.position.y + g.boardRect.size.y - 16.f},
                 11, lightFile ? theme::kDarkSquare : theme::kLightSquare, false, true);

        const bool lightRank = (i + 0) % 2 == 0;
        drawText(std::string(1, rankChar),
                 {g.boardRect.position.x + 4.f,
                  g.boardRect.position.y + i * sq + 2.f},
                 11, lightRank ? theme::kDarkSquare : theme::kLightSquare, false, true);
    }

    // Draw pieces (skipping dragged piece so it renders on top)
    for (int r = 0; r < 8; ++r) {
        for (int c = 0; c < 8; ++c) {
            if (dragging_ && dragOrigin_ && dragOrigin_->first == r && dragOrigin_->second == c)
                continue;
            char p = session_.state().sq[r][c];
            if (p == '.') continue;
            sf::Vector2f tl = squareTopLeft(r, c);
            PieceRenderer::drawPiece(window_, p, {tl.x + sq * 0.5f, tl.y + sq * 0.5f}, sq * 0.9f);
        }
    }

    // Draw legal destination dots & capture rings on top
    if (selected_) {
        for (const Move& m : legalMoves_) {
            sf::Vector2f tl = squareTopLeft(m.toRow, m.toCol);
            sf::Vector2f center(tl.x + sq * 0.5f, tl.y + sq * 0.5f);
            char target = session_.state().sq[m.toRow][m.toCol];
            char moving = session_.state().sq[m.fromRow][m.fromCol];
            bool isCapture = (target != '.') ||
                             (upperChar(moving) == 'P' && m.fromCol != m.toCol && target == '.');
            if (isCapture) {
                sf::CircleShape ring(sq * 0.42f, 28);
                ring.setOrigin({ring.getRadius(), ring.getRadius()});
                ring.setPosition(center);
                ring.setFillColor(sf::Color::Transparent);
                ring.setOutlineColor(theme::kCaptureRing);
                ring.setOutlineThickness(4.5f);
                window_.draw(ring);
            } else {
                sf::CircleShape dot(sq * 0.145f, 20);
                dot.setOrigin({dot.getRadius(), dot.getRadius()});
                dot.setPosition(center);
                dot.setFillColor(theme::kLegalDot);
                window_.draw(dot);
            }
        }
    }

    // CHECK pill badge above checked king
    if (checkedKing) {
        sf::Vector2f tl = squareTopLeft(checkedKing->first, checkedKing->second);
        PieceRenderer::drawCheckBadge(window_, font_, {tl.x + sq * 0.5f, tl.y + sq - 4.f});
    }

    // Draw dragged piece following cursor
    if (dragging_ && dragPiece_ != '.') {
        PieceRenderer::drawPiece(window_, dragPiece_, mousePos_, sq * 1.04f, true);
    }
}

void GuiApp::drawHudPanel() {
    const auto g = gameLayout();
    theme::drawRoundedRect(window_, g.hudCard, 12.f, theme::kCardBg, theme::kBorder, 1.5f);

    // Turn Badge Card
    sf::FloatRect turnCard = theme::makeRect(740.f, 88.f, 354.f, 64.f);
    bool inCheck = session_.whiteInCheck() || session_.blackInCheck();
    sf::Color turnFill = inCheck ? theme::kDangerBg : theme::kCardBgAlt;
    sf::Color turnOut = inCheck ? theme::kCheckRed : theme::kGold;
    theme::drawRoundedRect(window_, turnCard, 9.f, turnFill, turnOut, 1.5f);

    sf::CircleShape turnDot(8.f, 20);
    turnDot.setOrigin({8.f, 8.f});
    turnDot.setPosition({768.f, 120.f});
    turnDot.setFillColor(session_.isWhiteToMove() ? theme::kWhitePieceFill : theme::kBlackPieceFill);
    turnDot.setOutlineColor(inCheck ? theme::kCheckRed : theme::kGold);
    turnDot.setOutlineThickness(2.f);
    window_.draw(turnDot);

    std::string turnTitle;
    std::string turnSub;
    if (session_.isGameOver()) {
        turnTitle = session_.outcomeTitle();
        turnSub = session_.outcomeSubtitle();
    } else if (session_.isComputerThinking()) {
        turnTitle = "Computer thinking...";
        turnSub = std::string(session_.isWhiteToMove() ? "White" : "Black") + " to move";
    } else {
        turnTitle = std::string(session_.isWhiteToMove() ? "White" : "Black") + " to Move";
        turnSub = inCheck ? "King is in CHECK!" :
                  (session_.isWhiteToMove() ? session_.whitePlayer().getName()
                                            : session_.blackPlayer().getName());
    }
    drawText(turnTitle, {790.f, 100.f}, 18,
             inCheck && !session_.isGameOver() ? theme::kCheckRed : theme::kTextPrimary, false, true);
    drawText(turnSub, {790.f, 126.f}, 12,
             inCheck && !session_.isGameOver() ? theme::kCheckRed : theme::kGold);

    // Move History Header
    drawText("Move History", {740.f, 168.f}, 15, theme::kTextPrimary, false, true);
    int moveCount = static_cast<int>((session_.history().size() + 1) / 2);
    drawText(std::to_string(moveCount) + (moveCount == 1 ? " move" : " moves"),
             {1040.f, 170.f}, 12, theme::kTextMuted);

    // Scrollable History Box
    theme::drawRoundedRect(window_, g.historyBox, 9.f, theme::kCardBgAlt, theme::kBorder, 1.f);

    const auto& hist = session_.history();
    if (hist.empty()) {
        drawText("No moves yet.\nClick or drag a piece to start.",
                 {g.historyBox.position.x + g.historyBox.size.x * 0.5f,
                  g.historyBox.position.y + g.historyBox.size.y * 0.5f},
                 13, theme::kTextDim, true);
    } else {
        const float rowH = 28.f;
        const int totalRows = static_cast<int>((hist.size() + 1) / 2);
        const int firstRow = std::clamp(static_cast<int>(historyScroll_), 0, std::max(0, totalRows - 1));
        const int visibleRows = 10;

        for (int i = 0; i < visibleRows; ++i) {
            int rowIdx = firstRow + i;
            if (rowIdx >= totalRows) break;
            float y = g.historyBox.position.y + 12.f + i * rowH;

            if (rowIdx % 2 == 1) {
                sf::RectangleShape stripe({g.historyBox.size.x - 16.f, rowH});
                stripe.setPosition({g.historyBox.position.x + 8.f, y - 3.f});
                stripe.setFillColor(sf::Color(255, 255, 255, 9));
                window_.draw(stripe);
            }

            drawText(std::to_string(rowIdx + 1) + ".",
                     {g.historyBox.position.x + 18.f, y + 1.f}, 13, theme::kTextDim);

            std::size_t wi = static_cast<std::size_t>(rowIdx * 2);
            std::size_t bi = wi + 1;

            if (wi < hist.size()) {
                bool latest = (wi == hist.size() - 1);
                if (latest) {
                    theme::drawRoundedRect(window_,
                        theme::makeRect(g.historyBox.position.x + 56.f, y - 1.f, 120.f, 22.f),
                        5.f, theme::kGoldSoftBg);
                }
                drawText(hist[wi].san, {g.historyBox.position.x + 64.f, y + 1.f},
                         14, latest ? theme::kGoldBright : theme::kTextPrimary, false, latest);
            }
            if (bi < hist.size()) {
                bool latest = (bi == hist.size() - 1);
                if (latest) {
                    theme::drawRoundedRect(window_,
                        theme::makeRect(g.historyBox.position.x + 196.f, y - 1.f, 120.f, 22.f),
                        5.f, theme::kGoldSoftBg);
                }
                drawText(hist[bi].san, {g.historyBox.position.x + 204.f, y + 1.f},
                         14, latest ? theme::kGoldBright : theme::kTextPrimary, false, latest);
            }
        }

        // Scrollbar indicator if overflowing
        if (totalRows > visibleRows) {
            float trackH = g.historyBox.size.y - 20.f;
            float thumbH = std::max(28.f, trackH * (float(visibleRows) / float(totalRows)));
            float maxScroll = float(totalRows - visibleRows);
            float ratio = (maxScroll > 0.f) ? (historyScroll_ / maxScroll) : 0.f;
            float thumbY = g.historyBox.position.y + 10.f + ratio * (trackH - thumbH);
            theme::drawRoundedRect(window_,
                theme::makeRect(g.historyBox.position.x + g.historyBox.size.x - 10.f, thumbY, 4.f, thumbH),
                2.f, theme::kBorderLight);
        }
    }

    // Action Buttons
    drawButton(g.btnUndo, "Undo", theme::kPanelBg, theme::kBorder,
               hist.empty() ? theme::kTextDim : theme::kTextPrimary, 14);
    drawButton(g.btnDraw, "Offer Draw", theme::kPanelBg, theme::kBorder, theme::kTextPrimary, 14);
    drawButton(g.btnResign, "Resign", theme::kPanelBg, sf::Color(150, 72, 82), theme::kCheckRed, 14);
    drawButton(g.btnFlip, "Flip Board", theme::kPanelBg, theme::kBorder, theme::kTextPrimary, 14);
    drawButton(g.btnNewGame, "New Game", theme::kGoldSoftBg, theme::kGold, theme::kGoldBright, 15);
}

// -----------------------------------------------------------------------------
// Screen 3 — Promotion, Draw Offer & Game Over Modals
// -----------------------------------------------------------------------------

void GuiApp::drawPromotionModal() {
    sf::RectangleShape dim({theme::kWindowWidth, theme::kWindowHeight});
    dim.setFillColor(sf::Color(0, 0, 0, 175));
    window_.draw(dim);

    const auto pl = promoLayout();
    theme::drawRoundedRect(window_, pl.card, 14.f, theme::kCardBg, theme::kGold, 2.5f);

    drawText("Promote Pawn", {640.f, 260.f}, 24, theme::kTextPrimary, true, true);
    drawText("Choose a piece to promote your pawn", {640.f, 294.f}, 14, theme::kTextMuted, true);

    const char choices[4] = {'Q', 'R', 'B', 'N'};
    const char* labels[4] = {"Queen", "Rook", "Bishop", "Knight"};
    const bool white = session_.isWhiteToMove();

    for (int i = 0; i < 4; ++i) {
        const sf::FloatRect& c = pl.pieceCards[i];
        bool hovered = theme::contains(c, mousePos_);
        bool highlighted = hovered || (promoHoverChoice_ == choices[i] && !hovered);
        theme::drawRoundedRect(window_, c, 10.f,
                               hovered ? theme::kGoldSoftBg : theme::kPanelBg,
                               highlighted ? theme::kGold : theme::kBorder,
                               highlighted ? 2.2f : 1.2f);
        char glyph = white ? choices[i] : static_cast<char>(std::tolower(choices[i]));
        PieceRenderer::drawPiece(window_, glyph,
                                 {c.position.x + c.size.x * 0.5f, c.position.y + 48.f},
                                 54.f, false);
        drawText(labels[i],
                 {c.position.x + c.size.x * 0.5f, c.position.y + 96.f},
                 14, highlighted ? theme::kGoldBright : theme::kTextPrimary, true, highlighted);
    }

    drawText("Shortcuts:  Q / R / B / N   |   Esc to cancel",
             {640.f, 470.f}, 12, theme::kTextMuted, true);
}

void GuiApp::drawDrawOfferModal() {
    sf::RectangleShape dim({theme::kWindowWidth, theme::kWindowHeight});
    dim.setFillColor(sf::Color(0, 0, 0, 175));
    window_.draw(dim);

    const auto dl = drawLayout();
    theme::drawRoundedRect(window_, dl.card, 14.f, theme::kCardBg, theme::kGold, 2.5f);

    PieceRenderer::drawHandshakeIcon(window_, {640.f, 294.f}, 36.f, theme::kGold);
    drawText("Draw Offered", {640.f, 336.f}, 24, theme::kTextPrimary, true, true);
    drawText("Does the opponent accept a draw?", {640.f, 366.f}, 14, theme::kTextMuted, true);

    const bool hoverAccept = theme::contains(dl.btnAccept, mousePos_);
    theme::drawRoundedRect(window_, dl.btnAccept, 8.f,
                           hoverAccept ? theme::kGoldBright : theme::kGold);
    drawText("Accept Draw",
             {dl.btnAccept.position.x + dl.btnAccept.size.x * 0.5f,
              dl.btnAccept.position.y + dl.btnAccept.size.y * 0.5f},
             15, theme::kTextOnGold, true, true);

    const bool hoverDecline = theme::contains(dl.btnDecline, mousePos_);
    theme::drawRoundedRect(window_, dl.btnDecline, 8.f,
                           hoverDecline ? theme::kPanelHover : theme::kPanelBg,
                           theme::kBorder, 1.5f);
    drawText("Decline",
             {dl.btnDecline.position.x + dl.btnDecline.size.x * 0.5f,
              dl.btnDecline.position.y + dl.btnDecline.size.y * 0.5f},
             15, theme::kTextPrimary, true, true);
}

void GuiApp::drawGameOverModal() {
    sf::RectangleShape dim({theme::kWindowWidth, theme::kWindowHeight});
    dim.setFillColor(sf::Color(0, 0, 0, 180));
    window_.draw(dim);

    const auto gol = gameOverLayout();
    theme::drawRoundedRect(window_, gol.card, 14.f, theme::kCardBg, theme::kGold, 2.5f);

    if (session_.isDrawOutcome()) {
        PieceRenderer::drawHandshakeIcon(window_, {640.f, 248.f}, 44.f, theme::kGold);
    } else {
        PieceRenderer::drawCrownIcon(window_, {640.f, 248.f}, 46.f, theme::kGold);
    }

    drawText(session_.outcomeTitle(), {640.f, 304.f}, 30, theme::kTextPrimary, true, true);
    drawText(session_.outcomeSubtitle(), {640.f, 344.f}, 17, theme::kGoldBright, true, true);

    // Compact Match Stats Pill
    const int fullMoves = static_cast<int>((session_.history().size() + 1) / 2);
    int bal = session_.materialBalanceWhite();
    int absBal = std::abs(bal);
    std::ostringstream stats;
    stats << fullMoves << " Moves   |   "
          << ChessSession::formatClock(session_.elapsedTime(), false) << " Time   |   "
          << (bal == 0 ? "Even" : ((bal > 0 ? "+" : "-") + std::to_string(absBal) + " Mat"));

    sf::FloatRect pill = theme::makeRect(456.f, 376.f, 368.f, 42.f);
    theme::drawRoundedRect(window_, pill, 8.f, theme::kCardBgAlt, theme::kBorder, 1.f);
    drawText(stats.str(), {640.f, 397.f}, 13, theme::kTextMuted, true, true);

    // Play Again & Main Menu buttons
    const bool hoverAgain = theme::contains(gol.btnPlayAgain, mousePos_);
    theme::drawRoundedRect(window_, gol.btnPlayAgain, 8.f,
                           hoverAgain ? theme::kGoldBright : theme::kGold);
    drawText("Play Again",
             {gol.btnPlayAgain.position.x + gol.btnPlayAgain.size.x * 0.5f,
              gol.btnPlayAgain.position.y + gol.btnPlayAgain.size.y * 0.5f},
             15, theme::kTextOnGold, true, true);

    const bool hoverMenu = theme::contains(gol.btnMainMenu, mousePos_);
    theme::drawRoundedRect(window_, gol.btnMainMenu, 8.f,
                           hoverMenu ? theme::kPanelHover : theme::kPanelBg,
                           theme::kBorderLight, 1.5f);
    drawText("Main Menu",
             {gol.btnMainMenu.position.x + gol.btnMainMenu.size.x * 0.5f,
              gol.btnMainMenu.position.y + gol.btnMainMenu.size.y * 0.5f},
             15, theme::kTextPrimary, true, true);
}

} // namespace gui
