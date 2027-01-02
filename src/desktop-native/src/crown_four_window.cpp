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
    painter.fillRect(QRectF(0, 0, kWidth, kHeight), px(8, 8, 13));
    pixelRect(painter, 0, 0, kWidth, 108, px(14, 10, 17));
    pixelRect(painter, 0, 108, kWidth, 6, px(255, 212, 0));
    painter.setPen(Qt::NoPen);
    painter.setBrush(px(174, 34, 45));
    painter.drawEllipse(QRectF(468, 28, 270, 190));
    painter.setBrush(px(118, 19, 32));
    painter.drawEllipse(QRectF(510, 58, 205, 140));
    pixelRect(painter, 0, 350, 1200, 210, px(35, 12, 23, 160));

    for (int index = 0; index < 7; ++index) {
        const qreal x = 20.0 + static_cast<qreal>(index) * 185.0;
        pixelRect(painter, x, 378, 58, 125, px(9, 8, 13));
        pixelRect(painter, x - 12, 358, 82, 20, px(9, 8, 13));
        pixelRect(painter, x - 4, 342, 66, 16, px(9, 8, 13));
    }
    blockText(painter, QRectF(0, 20, 1200, 40), QStringLiteral("CROWN//FOUR"), 32, px(255, 221, 58));
    blockText(painter, QRectF(0, 68, 1200, 26),
              QStringLiteral("THE FOUR-MOVE PIXEL CHESS PUZZLE"), 15, px(244, 232, 207));
    blockText(painter, QRectF(430, 126, 340, 26),
              QStringLiteral("KAIRO  VS  MADARA"), 16, px(255, 244, 210));
    pixelRect(painter, 370, 148, 460, 3, px(255, 212, 0));
}

void CrownFourWindow::drawCharacter(QPainter &painter, bool kairo) const
{
    if (!kairo) {
        // Madara: deliberately stylized as a game sprite rather than portrait art.
        pixelRect(painter, 62, 310, 206, 206, px(30, 19, 24));
        pixelRect(painter, 88, 248, 155, 108, px(21, 15, 22));
        pixelRect(painter, 104, 228, 120, 48, px(21, 15, 22));
        pixelRect(painter, 91, 272, 28, 86, px(21, 15, 22));
        pixelRect(painter, 204, 274, 34, 82, px(21, 15, 22));
        pixelRect(painter, 106, 284, 116, 102, px(226, 186, 149));
        pixelRect(painter, 98, 365, 134, 122, px(134, 32, 42));
        pixelRect(painter, 73, 386, 72, 62, px(155, 40, 43));
        pixelRect(painter, 184, 386, 72, 62, px(155, 40, 43));
        pixelRect(painter, 128, 320, 18, 7, px(25, 14, 18));
        pixelRect(painter, 185, 320, 18, 7, px(25, 14, 18));
        pixelRect(painter, 174, 345, 22, 8, px(155, 22, 35));
        blockText(painter, QRectF(54, 526, 222, 26), QStringLiteral("UCHIHA MADARA"), 14, px(245, 210, 197));
        return;
    }

    // Kairo is a fictional, anonymized rival: short indigo hair, amber pixel fringe,
    // angular visor and a teal/charcoal jacket replace the source person's appearance.
    pixelRect(painter, 954, 312, 188, 206, px(27, 36, 42));
    pixelRect(painter, 970, 246, 150, 120, px(217, 166, 126));
    pixelRect(painter, 962, 235, 170, 58, px(28, 27, 49));
    pixelRect(painter, 954, 264, 35, 75, px(28, 27, 49));
    pixelRect(painter, 1093, 251, 33, 46, px(28, 27, 49));
    pixelRect(painter, 1047, 249, 32, 24, px(240, 174, 43));
    pixelRect(painter, 982, 285, 68, 27, px(24, 26, 36));
    pixelRect(painter, 1055, 285, 50, 27, px(24, 26, 36));
    pixelRect(painter, 978, 325, 136, 14, px(32, 24, 35));
    pixelRect(painter, 964, 359, 164, 136, px(31, 112, 111));
    pixelRect(painter, 944, 376, 56, 78, px(28, 85, 92));
    pixelRect(painter, 1094, 376, 56, 78, px(28, 85, 92));
    pixelRect(painter, 986, 394, 35, 18, px(255, 212, 0));
    pixelRect(painter, 1062, 394, 35, 18, px(255, 212, 0));
    pixelRect(painter, 1006, 438, 81, 8, px(11, 23, 30));
    blockText(painter, QRectF(948, 526, 198, 26), QStringLiteral("KAIRO"), 16, px(255, 221, 58));
}

void CrownFourWindow::drawPiece(QPainter &painter, std::uint8_t square,
                                const dak::games::crown_four::Piece &piece) const
{
    const int row = static_cast<int>(square / 5U);
    const int column = static_cast<int>(square % 5U);
    const qreal x = kBoardX + static_cast<qreal>(column) * kCell;
    const qreal y = kBoardY + static_cast<qreal>(row) * kCell;
    const QColor main = piece.side == Side::Light ? px(255, 239, 198) : px(150, 37, 48);
    const QColor shadow = piece.side == Side::Light ? px(190, 156, 98) : px(65, 18, 29);
    painter.setPen(QPen(px(7, 8, 13), 3));
    painter.setBrush(shadow);
    if (piece.kind == Kind::King) {
        painter.drawRect(QRectF(x + 25, y + 42, 38, 27));
        painter.fillRect(QRectF(x + 19, y + 31, 50, 12), main);
        painter.fillRect(QRectF(x + 26, y + 20, 36, 11), main);
        painter.fillRect(QRectF(x + 41, y + 9, 7, 12), px(255, 212, 0));
    } else if (piece.kind == Kind::Tower) {
        painter.drawRect(QRectF(x + 24, y + 35, 40, 33));
        painter.fillRect(QRectF(x + 18, y + 25, 52, 14), main);
        painter.fillRect(QRectF(x + 22, y + 15, 10, 12), main);
        painter.fillRect(QRectF(x + 39, y + 15, 10, 12), main);
        painter.fillRect(QRectF(x + 56, y + 15, 10, 12), main);
    }
}

void CrownFourWindow::drawBoard(QPainter &painter) const
{
    painter.setPen(QPen(px(255, 212, 0), 5));
    painter.setBrush(px(20, 17, 20));
    painter.drawRect(QRectF(kBoardX - 10, kBoardY - 10, kBoardExtent + 20, kBoardExtent + 20));

    const Move hint = dak::games::crown_four::hintFor(state_.playerMoves);
    for (std::uint8_t square = 0U; square < dak::games::crown_four::kSquareCount; ++square) {
        const int row = static_cast<int>(square / 5U);
        const int column = static_cast<int>(square % 5U);
        const qreal x = kBoardX + static_cast<qreal>(column) * kCell;
        const qreal y = kBoardY + static_cast<qreal>(row) * kCell;
        const bool lightCell = ((row + column) % 2) == 0;
        painter.fillRect(QRectF(x, y, kCell, kCell),
                         lightCell ? px(233, 218, 179) : px(83, 38, 42));
        painter.setPen(QPen(px(22, 16, 18, 120), 1));
        painter.drawRect(QRectF(x, y, kCell, kCell));

        if (hintVisible_ && (square == hint.from || square == hint.to)) {
            painter.fillRect(QRectF(x + 4, y + 4, kCell - 8, kCell - 8), px(255, 212, 0, 115));
        }
        if (selectedSquare_ == static_cast<int>(square)) {
            painter.fillRect(QRectF(x + 6, y + 6, kCell - 12, kCell - 12), px(20, 183, 166, 130));
        }
        if (cursorSquare_ == static_cast<int>(square)) {
            painter.setPen(QPen(px(20, 183, 166), 4));
            painter.setBrush(Qt::NoBrush);
            painter.drawRect(QRectF(x + 3, y + 3, kCell - 6, kCell - 6));
        }
    }

    if (selectedSquare_ >= 0) {
        const auto choices = dak::games::crown_four::legalMoves(state_, Side::Light);
        for (const Move move : choices) {
            if (move.from != static_cast<std::uint8_t>(selectedSquare_)) continue;
            const qreal x = kBoardX + static_cast<qreal>(move.to % 5U) * kCell;
            const qreal y = kBoardY + static_cast<qreal>(move.to / 5U) * kCell;
            painter.fillRect(QRectF(x + 34, y + 34, 20, 20), px(255, 212, 0, 210));
        }
    }

    if (dak::games::crown_four::inCheck(state_, Side::Dark)) {
        const auto king = std::find_if(state_.board.begin(), state_.board.end(),
            [](const auto &piece) { return piece.kind == Kind::King && piece.side == Side::Dark; });
        if (king != state_.board.end()) {
            const auto square = static_cast<std::uint8_t>(std::distance(state_.board.begin(), king));
            const qreal x = kBoardX + static_cast<qreal>(square % 5U) * kCell;
            const qreal y = kBoardY + static_cast<qreal>(square / 5U) * kCell;
            painter.setPen(QPen(px(255, 212, 0), 5));
            painter.setBrush(Qt::NoBrush);
            painter.drawRect(QRectF(x + 2, y + 2, kCell - 4, kCell - 4));
        }
    }

    for (std::uint8_t square = 0U; square < dak::games::crown_four::kSquareCount; ++square) {
        if (state_.board[square].kind != Kind::Empty) drawPiece(painter, square, state_.board[square]);
    }

    for (int column = 0; column < 5; ++column) {
        const QString file = QString(QChar('A' + column));
        blockText(painter, QRectF(kBoardX + static_cast<qreal>(column) * kCell, 560, kCell, 20),
                  file, 12, px(255, 224, 94));
    }
    for (int row = 0; row < 5; ++row) {
        blockText(painter, QRectF(375, kBoardY + static_cast<qreal>(row) * kCell + 25, 24, 26),
                  QString::number(5 - row), 12, px(255, 224, 94));
    }
}

void CrownFourWindow::drawOverlay(QPainter &painter) const
{
    pixelRect(painter, 42, 590, 1116, 2, px(255, 212, 0));
    blockText(painter, QRectF(62, 600, 420, 32),
              QStringLiteral("KAIRO MOVES: %1 / 4").arg(state_.playerMoves), 19, px(255, 221, 58),
              Qt::AlignLeft | Qt::AlignVCenter);
    const QString status = state_.checkmate ? QStringLiteral("CHECKMATE!")
        : state_.failed ? QStringLiteral("LINE LOST — PRESS R TO RETRY")
        : opponentThinking_ ? QStringLiteral("MADARA IS THINKING…")
        : QStringLiteral("SELECT A TOWER AND FIND THE FOUR-MOVE MATE");
    blockText(painter, QRectF(500, 600, 640, 32), status, 14,
              state_.failed ? px(255, 105, 105) : px(244, 232, 207),
              Qt::AlignRight | Qt::AlignVCenter);

    const std::array<QRectF, 4U> buttons{{
        QRectF(72, 676, 160, 48), QRectF(250, 676, 160, 48),
        QRectF(932, 676, 120, 48), QRectF(1064, 676, 120, 48)
    }};
    const std::array<QString, 4U> labels{{
        QStringLiteral("HINT  [H]"), QStringLiteral("RULES  [T]"),
        QStringLiteral("RESTART [R]"),
        audio_.available() ? (soundEnabled_ ? QStringLiteral("SOUND ON") : QStringLiteral("SOUND OFF"))
                           : QStringLiteral("NO AUDIO")
    }};
    for (std::size_t index = 0U; index < buttons.size(); ++index) {
        painter.setPen(QPen(px(255, 212, 0), 2));
        painter.setBrush(px(19, 19, 23));
        painter.drawRect(buttons[index]);
        blockText(painter, buttons[index], labels[index], index == 2U ? 12 : 13,
                  index == 3U && !audio_.available() ? px(130, 130, 130) : px(255, 221, 58));
    }

    if (state_.checkmate) {
        painter.fillRect(QRectF(345, 230, 510, 250), px(5, 5, 9, 238));
        painter.setPen(QPen(px(255, 212, 0), 5));
        painter.drawRect(QRectF(345, 230, 510, 250));
        blockText(painter, QRectF(365, 270, 470, 70), QStringLiteral("KAIRO WINS!"), 42, px(255, 221, 58));
        blockText(painter, QRectF(365, 350, 470, 38), QStringLiteral("CHECKMATE IN FOUR"), 21, px(255, 239, 198));
        blockText(painter, QRectF(365, 405, 470, 34), QStringLiteral("MADARA  0  —  KAIRO  1"), 19, px(255, 255, 255));
    }

    if (rulesVisible_) {
        painter.fillRect(QRectF(300, 205, 600, 330), px(5, 5, 9, 245));
        painter.setPen(QPen(px(255, 212, 0), 3));
        painter.drawRect(QRectF(300, 205, 600, 330));
        blockText(painter, QRectF(330, 224, 540, 42), QStringLiteral("THREE RULES. FOUR MOVES."), 23, px(255, 221, 58));
        blockText(painter, QRectF(335, 286, 530, 38), QStringLiteral("KING  = one square in any direction"), 17, px(255, 239, 198),
                  Qt::AlignLeft | Qt::AlignVCenter);
        blockText(painter, QRectF(335, 335, 530, 38), QStringLiteral("TOWER = straight lines, no jumping"), 17, px(255, 239, 198),
                  Qt::AlignLeft | Qt::AlignVCenter);
        blockText(painter, QRectF(335, 384, 530, 56), QStringLiteral("Move the two towers to trap Madara's king.\nThe dark king replies automatically."), 16,
                  px(255, 239, 198), Qt::AlignLeft | Qt::AlignVCenter);
        blockText(painter, QRectF(335, 454, 530, 40), QStringLiteral("Press T or click RULES to close."), 14, px(255, 221, 58));
        blockText(painter, QRectF(335, 490, 530, 26), QStringLiteral("ARROWS + ENTER TO PLAY  ·  R TO RETRY"), 13, px(20, 183, 166));
    }
}

