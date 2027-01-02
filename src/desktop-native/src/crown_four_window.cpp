#include "crown_four_window.hpp"

#include <QColor>
#include <QFont>
#include <QKeyEvent>
#include <QMouseEvent>
#include <QPainter>
#include <QTimer>

#include <algorithm>
#include <array>
#include <cmath>
#include <iterator>
#include <string_view>

namespace {
using dak::games::crown_four::Move;
using dak::games::crown_four::Side;

constexpr qreal kWidth = 320.0;
constexpr qreal kHeight = 200.0;
constexpr qreal kBoardX = 120.0;
constexpr qreal kBoardY = 56.0;
constexpr qreal kCell = 16.0;
constexpr qreal kBoardExtent = kCell * 5.0;

QColor px(int r, int g, int b, int a = 255) { return QColor(r, g, b, a); }

void blockText(QPainter &painter, const QRectF &rect, const QString &text,
               int size, const QColor &color, Qt::Alignment alignment = Qt::AlignCenter)
{
    QFont font(QStringLiteral("Consolas"));
    font.setStyleHint(QFont::Monospace);
    font.setPixelSize(size);
    font.setBold(true);
    painter.setFont(font);
    painter.setPen(color);
    painter.drawText(rect, alignment, text);
}

void pixelRect(QPainter &painter, qreal x, qreal y, qreal w, qreal h, const QColor &color)
{
    painter.fillRect(QRectF(std::floor(x), std::floor(y), std::floor(w), std::floor(h)), color);
}

} // namespace

CrownFourWindow::CrownFourWindow(QWidget *parent)
    : QDialog(parent), state_(dak::games::crown_four::newGame())
{
    setWindowTitle(QStringLiteral("CROWN//FOUR · Illidia"));
    setMinimumSize(640, 400);
    resize(960, 600);
    setFocusPolicy(Qt::StrongFocus);
    setStyleSheet(QStringLiteral("QDialog{background:#08090d;color:#fff;border:1px solid #ffd400;}"));
    const bool audioReady = audio_.start();
    soundEnabled_ = audioReady;
    audio_.setEnabled(soundEnabled_);
}

CrownFourWindow::~CrownFourWindow()
{
    audio_.stop();
}

QPointF CrownFourWindow::canvasPoint(const QPointF &point) const
{
    const qreal scale = std::max(1.0, std::floor(std::min(
        static_cast<qreal>(width()) / kWidth,
        static_cast<qreal>(height()) / kHeight)));
    const qreal offsetX = (static_cast<qreal>(width()) - kWidth * scale) / 2.0;
    const qreal offsetY = (static_cast<qreal>(height()) - kHeight * scale) / 2.0;
    return {(point.x() - offsetX) / scale, (point.y() - offsetY) / scale};
}

std::uint8_t CrownFourWindow::squareAt(const QPointF &point) const
{
    if (point.x() < kBoardX || point.y() < kBoardY
        || point.x() >= kBoardX + kBoardExtent || point.y() >= kBoardY + kBoardExtent) {
        return dak::games::crown_four::kSquareCount;
    }
    const int column = static_cast<int>((point.x() - kBoardX) / kCell);
    const int row = static_cast<int>((point.y() - kBoardY) / kCell);
    return static_cast<std::uint8_t>(row * 5 + column);
}

void CrownFourWindow::restart()
{
    ++turnGeneration_;
    state_ = dak::games::crown_four::newGame();
    selectedSquare_ = -1;
    cursorSquare_ = 7;
    hintVisible_ = false;
    rulesVisible_ = false;
    opponentThinking_ = false;
    audio_.cue(CrownFourAudio::Cue::Move);
    update();
}

void CrownFourWindow::applyHint()
{
    if (state_.checkmate || state_.failed) return;
    hintVisible_ = true;
    cursorSquare_ = dak::games::crown_four::hintFor(state_.playerMoves).from;
    audio_.cue(CrownFourAudio::Cue::Move);
    update();
}

void CrownFourWindow::handleSquare(std::uint8_t square)
{
    if (rulesVisible_ || opponentThinking_ || state_.checkmate || state_.failed
        || square >= dak::games::crown_four::kSquareCount) return;

    cursorSquare_ = static_cast<int>(square);
    const auto piece = state_.board[square];
    if (selectedSquare_ < 0) {
        if (piece.side == Side::Light) selectedSquare_ = static_cast<int>(square);
        update();
        return;
    }

    const Move move{static_cast<std::uint8_t>(selectedSquare_), square};
    if (dak::games::crown_four::applyPlayerMove(state_, move)) {
        selectedSquare_ = -1;
        hintVisible_ = false;
        if (state_.checkmate) {
            audio_.cue(CrownFourAudio::Cue::Mate);
        } else {
            audio_.cue(dak::games::crown_four::inCheck(state_, Side::Dark)
                ? CrownFourAudio::Cue::Check : CrownFourAudio::Cue::Move);
            opponentThinking_ = true;
            update();
            const std::uint64_t generation = turnGeneration_;
            QTimer::singleShot(420, this, [this, generation] {
                if (generation != turnGeneration_) return;
                opponentThinking_ = false;
                if (!dak::games::crown_four::applyOpponentReply(state_)) {
                    state_.failed = true;
                    audio_.cue(CrownFourAudio::Cue::Error);
                } else if (dak::games::crown_four::inCheck(state_, Side::Dark)) {
                    audio_.cue(CrownFourAudio::Cue::Check);
                } else {
                    audio_.cue(CrownFourAudio::Cue::Move);
                }
                if (!state_.failed && !state_.checkmate) {
                    cursorSquare_ = dak::games::crown_four::hintFor(state_.playerMoves).from;
                }
                update();
            });
        }
    } else {
        if (state_.failed) {
            selectedSquare_ = -1;
            audio_.cue(CrownFourAudio::Cue::Error);
        } else if (piece.side == Side::Light) {
            selectedSquare_ = static_cast<int>(square);
        } else {
            selectedSquare_ = -1;
        }
    }
    update();
}

void CrownFourWindow::mousePressEvent(QMouseEvent *event)
{
    if (event->button() != Qt::LeftButton) {
        QDialog::mousePressEvent(event);
        return;
    }
    const QPointF point = canvasPoint(event->position());

    if (QRectF(6, 181, 68, 15).contains(point)) {
        applyHint();
        event->accept();
        return;
    }
    if (QRectF(80, 181, 56, 15).contains(point)) {
        rulesVisible_ = !rulesVisible_;
        update();
        event->accept();
        return;
    }
    if (QRectF(224, 181, 44, 15).contains(point)) {
        restart();
        event->accept();
        return;
    }
    if (QRectF(274, 181, 40, 15).contains(point)) {
        if (audio_.available()) {
            soundEnabled_ = !soundEnabled_;
            audio_.setEnabled(soundEnabled_);
        }
        event->accept();
        update();
        return;
    }

    const std::uint8_t square = squareAt(point);
    if (square < dak::games::crown_four::kSquareCount) {
        handleSquare(square);
        event->accept();
        return;
    }
    QDialog::mousePressEvent(event);
}

void CrownFourWindow::keyPressEvent(QKeyEvent *event)
{
    if (event->key() == Qt::Key_Escape) {
        close();
        event->accept();
    } else if (event->key() == Qt::Key_R) {
        restart();
        event->accept();
    } else if (event->key() == Qt::Key_H) {
        applyHint();
        event->accept();
    } else if (event->key() == Qt::Key_T) {
        rulesVisible_ = !rulesVisible_;
        update();
        event->accept();
    } else if (event->key() == Qt::Key_S) {
        if (audio_.available()) {
            soundEnabled_ = !soundEnabled_;
            audio_.setEnabled(soundEnabled_);
        }
        update();
        event->accept();
    } else if (event->key() == Qt::Key_Left || event->key() == Qt::Key_Right
               || event->key() == Qt::Key_Up || event->key() == Qt::Key_Down) {
        int row = cursorSquare_ / 5;
        int column = cursorSquare_ % 5;
        if (event->key() == Qt::Key_Left) column = std::max(0, column - 1);
        if (event->key() == Qt::Key_Right) column = std::min(4, column + 1);
        if (event->key() == Qt::Key_Up) row = std::max(0, row - 1);
        if (event->key() == Qt::Key_Down) row = std::min(4, row + 1);
        cursorSquare_ = row * 5 + column;
        update();
        event->accept();
    } else if (event->key() == Qt::Key_Return || event->key() == Qt::Key_Enter
               || event->key() == Qt::Key_Space) {
        handleSquare(static_cast<std::uint8_t>(cursorSquare_));
        event->accept();
    } else {
        QDialog::keyPressEvent(event);
    }
}

void CrownFourWindow::paintEvent(QPaintEvent *event)
{
    Q_UNUSED(event);
    QPainter painter(this);
    painter.setRenderHint(QPainter::Antialiasing, false);
    painter.setRenderHint(QPainter::TextAntialiasing, false);
    painter.setRenderHint(QPainter::SmoothPixmapTransform, false);
    painter.fillRect(rect(), px(8, 9, 13));

    const qreal scale = std::max(1.0, std::floor(std::min(
        static_cast<qreal>(width()) / kWidth,
        static_cast<qreal>(height()) / kHeight)));
    const qreal offsetX = (static_cast<qreal>(width()) - kWidth * scale) / 2.0;
    const qreal offsetY = (static_cast<qreal>(height()) - kHeight * scale) / 2.0;
    painter.translate(offsetX, offsetY);
    painter.scale(scale, scale);
    painter.setClipRect(QRectF(0, 0, kWidth, kHeight));
    drawScene(painter);
    drawCharacter(painter, false);
    drawCharacter(painter, true);
    drawBoard(painter);
    drawOverlay(painter);
}

void CrownFourWindow::drawScene(QPainter &painter) const
{
    const QColor ink = px(8, 9, 13);
    const QColor red = px(166, 37, 52);
    const QColor deepRed = px(81, 22, 33);
    const QColor ivory = px(242, 232, 204);
    const QColor gold = px(255, 212, 0);
    const QColor teal = px(31, 112, 111);
    const QColor indigo = px(38, 36, 63);
    const QColor amber = px(240, 174, 43);

    painter.fillRect(QRectF(0, 0, 320, 200), ink);
    pixelRect(painter, 0, 0, 320, 36, indigo);
    pixelRect(painter, 0, 36, 320, 2, gold);
    pixelRect(painter, 0, 39, 320, 12, deepRed);
    pixelRect(painter, 4, 53, 44, 82, teal);
    pixelRect(painter, 272, 53, 44, 82, deepRed);

    // Small arcade skyline, using only the locked eight-color palette.
    for (int column = 0; column < 8; ++column) {
        const qreal x = 52.0 + static_cast<qreal>(column) * 27.0;
        const int height = 8 + ((column * 7 + 3) % 15);
        pixelRect(painter, x, 51.0 + static_cast<qreal>(20 - height), 10, height, indigo);
        pixelRect(painter, x + 3, 49.0 + static_cast<qreal>(20 - height), 2, 2, red);
    }
    pixelRect(painter, 108, 48, 104, 2, gold);
    pixelRect(painter, 116, 51, 88, 1, amber);

    blockText(painter, QRectF(0, 4, 320, 12), QStringLiteral("CROWN//FOUR"), 10, gold);
    blockText(painter, QRectF(0, 19, 320, 9), QStringLiteral("8-BIT MATE IN FOUR"), 6, ivory);
    blockText(painter, QRectF(84, 40, 152, 9), QStringLiteral("KAIRO  VS  MADARA"), 7, ivory);
}

void CrownFourWindow::drawCharacter(QPainter &painter, bool kairo) const
{
    static constexpr std::array<std::string_view, 24> kairoSprite{{
        "................",
        "................",
        "......BBBB......",
        ".....BBBBBB.....",
        "....BBBBABBB....",
        "...BBBBBAAAA....",
        "..BBBBBAAAAA....",
        "..BBBBBBAAAA....",
        "...BBBIIIIBBB...",
        "...BII0000IIB...",
        "...BII0II0IIB...",
        "....IIIIIIII....",
        ".....IIIIII.....",
        "....TTTTTTTT....",
        "...TTTTTTTTTT...",
        "..TTTTTTTTTTTT..",
        "..TTTTGGTTTTTT..",
        ".TTTTTTTTTTTTTT.",
        ".TTTTTTTTTTTTTT.",
        "..TTTTTTTTTTTT..",
        "...BBBBBBBBBB...",
        "...BBB....BBB...",
        "..BBBB....BBBB..",
        "...BBB....BBB..."
    }};
    static constexpr std::array<std::string_view, 24> madaraSprite{{
        "....D......D....",
        "...DDD....DDD...",
        "..DDDDDDDDDDDD..",
        ".DDDDDDDDDDDDDD.",
        "...DDRRRRRRDD...",
        "...RRRRRRRRRR...",
        "..RRRIIIRRRR....",
        "..RRII0000IIRR..",
        "..RII0II0IIRRR..",
        "..RIIIIIIIIIRR..",
        "...IIIIIIIIII...",
        "....IIIIIIII....",
        "....DDDDDDDD....",
        "...DDDDDDDDDD...",
        "..DDRRDDDDRRDD..",
        "..DDRRDDDDRRDD..",
        "...DDDDDDDDDD...",
        "...DDDDDDDDDD...",
        "....DDDDDDDD....",
        ".....DDRRDD.....",
        ".....DDRRDD.....",
        "....DD....DD....",
        "...DDD....DDD...",
        "...DD......DD..."
    }};

    const QColor ink = px(8, 9, 13);
    const QColor red = px(166, 37, 52);
    const QColor deepRed = px(81, 22, 33);
    const QColor ivory = px(242, 232, 204);
    const QColor gold = px(255, 212, 0);
    const QColor teal = px(31, 112, 111);
    const QColor indigo = px(38, 36, 63);
    const QColor amber = px(240, 174, 43);
    const auto &sprite = kairo ? kairoSprite : madaraSprite;
    const int x = kairo ? 8 : 280;
    constexpr int y = 72;

    pixelRect(painter, static_cast<qreal>(x - 2), static_cast<qreal>(y - 2),
              36, 52, kairo ? indigo : deepRed);
    painter.setPen(QPen(gold, 1));
    painter.setBrush(Qt::NoBrush);
    painter.drawRect(QRect(x - 2, y - 2, 35, 51));

    for (std::size_t row = 0; row < sprite.size(); ++row) {
        for (std::size_t column = 0; column < sprite[row].size(); ++column) {
            QColor color;
            switch (sprite[row][column]) {
            case '0': color = ink; break;
            case 'R': color = red; break;
            case 'D': color = deepRed; break;
            case 'I': color = ivory; break;
            case 'G': color = gold; break;
            case 'T': color = teal; break;
            case 'B': color = indigo; break;
            case 'A': color = amber; break;
            default: continue;
            }
            pixelRect(painter,
                      static_cast<qreal>(x) + static_cast<qreal>(column * 2U),
                      static_cast<qreal>(y) + static_cast<qreal>(row * 2U),
                      2, 2, color);
        }
    }

    blockText(painter, QRectF(kairo ? 2 : 274, 126, 44, 8),
              kairo ? QStringLiteral("KAIRO") : QStringLiteral("MADARA"),
              6, kairo ? gold : ivory);
    if (!kairo && opponentThinking_) {
        blockText(painter, QRectF(298, 60, 12, 10), QStringLiteral("?"), 8, amber);
    }
    if (kairo && state_.checkmate) {
        pixelRect(painter, 34, 68, 4, 4, gold);
        pixelRect(painter, 38, 72, 4, 4, amber);
    } else if (kairo && state_.failed) {
        pixelRect(painter, 34, 68, 4, 4, red);
    }
    if (!kairo && state_.checkmate) {
        pixelRect(painter, 278, 68, 4, 4, amber);
    } else if (!kairo && state_.failed) {
        pixelRect(painter, 278, 68, 4, 4, gold);
    }
}

void CrownFourWindow::drawPiece(QPainter &painter, std::uint8_t square,
                                const dak::games::crown_four::Piece &piece) const
{
    const int row = static_cast<int>(square / 5U);
    const int column = static_cast<int>(square % 5U);
    const qreal x = kBoardX + static_cast<qreal>(column) * kCell;
    const qreal y = kBoardY + static_cast<qreal>(row) * kCell;
    const bool light = piece.side == Side::Light;
    const QColor main = light ? px(31, 112, 111) : px(81, 22, 33);
    const QColor trim = light ? px(38, 36, 63) : px(166, 37, 52);
    const QColor highlight = light ? px(255, 212, 0) : px(242, 232, 204);
    const QColor ink = px(8, 9, 13);

    if (piece.kind == dak::games::crown_four::Kind::King) {
        pixelRect(painter, x + 7, y + 1, 2, 4, highlight);
        pixelRect(painter, x + 5, y + 4, 6, 2, main);
        pixelRect(painter, x + 4, y + 6, 8, 6, main);
        pixelRect(painter, x + 5, y + 8, 6, 2, trim);
        pixelRect(painter, x + 3, y + 12, 10, 2, trim);
        pixelRect(painter, x + 2, y + 14, 12, 1, ink);
    } else if (piece.kind == dak::games::crown_four::Kind::Tower) {
        pixelRect(painter, x + 2, y + 2, 12, 2, main);
        pixelRect(painter, x + 3, y + 4, 10, 8, main);
        pixelRect(painter, x + 5, y + 6, 6, 4, trim);
        pixelRect(painter, x + 2, y + 12, 12, 2, trim);
        pixelRect(painter, x + 1, y + 14, 14, 1, ink);
        pixelRect(painter, x + 3, y + 1, 2, 3, highlight);
        pixelRect(painter, x + 7, y + 1, 2, 3, highlight);
        pixelRect(painter, x + 11, y + 1, 2, 3, highlight);
    }
}

void CrownFourWindow::drawBoard(QPainter &painter) const
{
    const QColor ink = px(8, 9, 13);
    const QColor red = px(166, 37, 52);
    const QColor ivory = px(242, 232, 204);
    const QColor gold = px(255, 212, 0);
    const QColor teal = px(31, 112, 111);

    pixelRect(painter, kBoardX - 2, kBoardY - 2, kBoardExtent + 4, kBoardExtent + 4,
              px(81, 22, 33));
    painter.setPen(QPen(gold, 1));
    painter.setBrush(Qt::NoBrush);
    painter.drawRect(QRectF(kBoardX - 2, kBoardY - 2, kBoardExtent + 4, kBoardExtent + 4));

    const Move hint = dak::games::crown_four::hintFor(state_.playerMoves);
    for (std::uint8_t square = 0U; square < dak::games::crown_four::kSquareCount; ++square) {
        const int row = static_cast<int>(square / 5U);
        const int column = static_cast<int>(square % 5U);
        const qreal x = kBoardX + static_cast<qreal>(column) * kCell;
        const qreal y = kBoardY + static_cast<qreal>(row) * kCell;
        const bool lightCell = ((row + column) % 2) == 0;
        pixelRect(painter, x, y, kCell, kCell, lightCell ? ivory : red);
        painter.setPen(QPen(ink, 1));
        painter.drawRect(QRectF(x, y, kCell, kCell));

        if (hintVisible_ && (square == hint.from || square == hint.to)) {
            pixelRect(painter, x + 1, y + 1, kCell - 2, 1, gold);
            pixelRect(painter, x + 1, y + kCell - 2, kCell - 2, 1, gold);
            pixelRect(painter, x + 1, y + 1, 1, kCell - 2, gold);
            pixelRect(painter, x + kCell - 2, y + 1, 1, kCell - 2, gold);
        }
        if (selectedSquare_ == static_cast<int>(square)) {
            pixelRect(painter, x + 2, y + 2, kCell - 4, 2, teal);
            pixelRect(painter, x + 2, y + kCell - 4, kCell - 4, 2, teal);
        }
        if (cursorSquare_ == static_cast<int>(square)) {
            pixelRect(painter, x + 1, y + 1, kCell - 2, 1, gold);
            pixelRect(painter, x + 1, y + kCell - 2, kCell - 2, 1, gold);
            pixelRect(painter, x + 1, y + 1, 1, kCell - 2, gold);
            pixelRect(painter, x + kCell - 2, y + 1, 1, kCell - 2, gold);
        }
    }

    if (selectedSquare_ >= 0) {
        const auto choices = dak::games::crown_four::legalMoves(state_, Side::Light);
        for (const Move move : choices) {
            if (move.from != static_cast<std::uint8_t>(selectedSquare_)) continue;
            const qreal x = kBoardX + static_cast<qreal>(move.to % 5U) * kCell;
            const qreal y = kBoardY + static_cast<qreal>(move.to / 5U) * kCell;
            pixelRect(painter, x + 6, y + 6, 4, 4, teal);
        }
    }

    for (std::uint8_t square = 0U; square < dak::games::crown_four::kSquareCount; ++square) {
        if (state_.board[square].kind != dak::games::crown_four::Kind::Empty) {
            drawPiece(painter, square, state_.board[square]);
        }
    }

    if (dak::games::crown_four::inCheck(state_, Side::Dark)) {
        const auto king = std::find_if(state_.board.begin(), state_.board.end(),
            [](const auto &piece) { return piece.kind == dak::games::crown_four::Kind::King
                && piece.side == Side::Dark; });
        if (king != state_.board.end()) {
            const auto square = static_cast<std::uint8_t>(std::distance(state_.board.begin(), king));
            const qreal x = kBoardX + static_cast<qreal>(square % 5U) * kCell;
            const qreal y = kBoardY + static_cast<qreal>(square / 5U) * kCell;
            pixelRect(painter, x + 1, y + 1, kCell - 2, 2, gold);
            pixelRect(painter, x + 1, y + kCell - 3, kCell - 2, 2, gold);
            pixelRect(painter, x + 1, y + 1, 2, kCell - 2, gold);
            pixelRect(painter, x + kCell - 3, y + 1, 2, kCell - 2, gold);
        }
    }

    for (int column = 0; column < 5; ++column) {
        const QString file = QString(QChar('A' + column));
        blockText(painter, QRectF(kBoardX + static_cast<qreal>(column) * kCell,
                                  kBoardY + kBoardExtent + 2, kCell, 8),
                  file, 5, gold);
    }
    for (int row = 0; row < 5; ++row) {
        blockText(painter, QRectF(kBoardX - 12, kBoardY + static_cast<qreal>(row) * kCell + 4,
                                  8, 8),
                  QString::number(5 - row), 5, gold);
    }
}

void CrownFourWindow::drawOverlay(QPainter &painter) const
{
    const QColor deepRed = px(81, 22, 33);
    const QColor ivory = px(242, 232, 204);
    const QColor gold = px(255, 212, 0);
    const QColor teal = px(31, 112, 111);
    const QColor indigo = px(38, 36, 63);
    const QColor red = px(166, 37, 52);

    pixelRect(painter, 4, 154, 312, 1, gold);
    blockText(painter, QRectF(6, 157, 82, 10),
              QStringLiteral("KAIRO %1/4").arg(state_.playerMoves), 7, gold,
              Qt::AlignLeft | Qt::AlignVCenter);

    QString status = QStringLiteral("TRAP THE KING IN FOUR MOVES");
    if (state_.checkmate) status = QStringLiteral("CHECKMATE!");
    else if (state_.failed) status = QStringLiteral("LINE LOST");
    else if (opponentThinking_) status = QStringLiteral("MADARA THINKS...");
    else if (selectedSquare_ >= 0) status = QStringLiteral("SELECT DESTINATION");
    else if (hintVisible_) status = QStringLiteral("FOLLOW THE GOLD MARKS");
    blockText(painter, QRectF(92, 157, 222, 10), status, 6,
              state_.failed ? red : ivory, Qt::AlignRight | Qt::AlignVCenter);

    const std::array<QRectF, 4U> buttons{{
        QRectF(6, 181, 68, 15), QRectF(80, 181, 56, 15),
        QRectF(224, 181, 44, 15), QRectF(274, 181, 40, 15)
    }};
    const std::array<QString, 4U> labels{{
        QStringLiteral("HINT [H]"), QStringLiteral("RULES [T]"),
        QStringLiteral("RETRY [R]"),
        audio_.available() ? (soundEnabled_ ? QStringLiteral("SOUND") : QStringLiteral("MUTED"))
                           : QStringLiteral("NO AUDIO")
    }};
    for (std::size_t index = 0; index < buttons.size(); ++index) {
        pixelRect(painter, buttons[index].x(), buttons[index].y(),
                  buttons[index].width(), buttons[index].height(), indigo);
        painter.setPen(QPen(index == 3U && !audio_.available() ? deepRed : gold, 1));
        painter.setBrush(Qt::NoBrush);
        painter.drawRect(buttons[index]);
        blockText(painter, buttons[index], labels[index], 5,
                  index == 3U && !audio_.available() ? deepRed : gold);
    }

    if (state_.checkmate || state_.failed) {
        const QColor panel = state_.checkmate ? indigo : deepRed;
        pixelRect(painter, 54, 54, 212, 88, panel);
        painter.setPen(QPen(gold, 2));
        painter.setBrush(Qt::NoBrush);
        painter.drawRect(QRectF(54, 54, 212, 88));
        blockText(painter, QRectF(64, 66, 192, 14),
                  state_.checkmate ? QStringLiteral("KAIRO WINS!") : QStringLiteral("LINE LOST"),
                  10, gold);
        blockText(painter, QRectF(64, 86, 192, 10),
                  state_.checkmate ? QStringLiteral("CHECKMATE IN FOUR") : QStringLiteral("TRY THE PUZZLE AGAIN"),
                  7, ivory);
        blockText(painter, QRectF(64, 106, 192, 10),
                  state_.checkmate ? QStringLiteral("PRESS R TO PLAY AGAIN") : QStringLiteral("H FOR A HINT  /  R TO RETRY"),
                  6, teal);
    }

    if (rulesVisible_) {
        pixelRect(painter, 48, 44, 224, 104, indigo);
        painter.setPen(QPen(gold, 2));
        painter.setBrush(Qt::NoBrush);
        painter.drawRect(QRectF(48, 44, 224, 104));
        blockText(painter, QRectF(56, 49, 208, 12),
                  QStringLiteral("THREE RULES. FOUR MOVES."), 8, gold);
        blockText(painter, QRectF(57, 65, 206, 9),
                  QStringLiteral("KING: ONE SQUARE IN ANY DIRECTION"), 6, ivory,
                  Qt::AlignLeft | Qt::AlignVCenter);
        blockText(painter, QRectF(57, 77, 206, 9),
                  QStringLiteral("TOWER: STRAIGHT, NO JUMPING"), 6, ivory,
                  Qt::AlignLeft | Qt::AlignVCenter);
        blockText(painter, QRectF(57, 89, 206, 9),
                  QStringLiteral("MADARA MAKES THE FORCED REPLY"), 6, ivory,
                  Qt::AlignLeft | Qt::AlignVCenter);
        blockText(painter, QRectF(57, 101, 206, 9),
                  QStringLiteral("MOUSE: PIECE, THEN DESTINATION"), 6, ivory,
                  Qt::AlignLeft | Qt::AlignVCenter);
        blockText(painter, QRectF(57, 113, 206, 9),
                  QStringLiteral("ARROWS + ENTER  /  H = HINT  /  R = RETRY"), 6, teal,
                  Qt::AlignLeft | Qt::AlignVCenter);
        blockText(painter, QRectF(57, 130, 206, 9),
                  QStringLiteral("PRESS T TO CLOSE"), 6, gold);
    }
}

