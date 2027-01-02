#pragma once

#include "crown_four_audio.hpp"
#include "crown_four_rules.hpp"

#include <QDialog>
#include <QPointF>
#include <QRectF>
#include <cstdint>

class QKeyEvent;
class QMouseEvent;
class QPaintEvent;
class QPainter;

class CrownFourWindow final : public QDialog {
public:
    explicit CrownFourWindow(QWidget *parent = nullptr);
    ~CrownFourWindow() override;

protected:
    void paintEvent(QPaintEvent *event) override;
    void mousePressEvent(QMouseEvent *event) override;
    void keyPressEvent(QKeyEvent *event) override;

private:
    void restart();
    void handleSquare(std::uint8_t square);
    void applyHint();
    void drawScene(QPainter &painter) const;
    void drawBoard(QPainter &painter) const;
    void drawPiece(QPainter &painter, std::uint8_t square,
                   const dak::games::crown_four::Piece &piece) const;
    void drawCharacter(QPainter &painter, bool kairo) const;
    void drawOverlay(QPainter &painter) const;
    [[nodiscard]] QPointF canvasPoint(const QPointF &point) const;
    [[nodiscard]] std::uint8_t squareAt(const QPointF &point) const;

    dak::games::crown_four::State state_;
    CrownFourAudio audio_;
    int selectedSquare_ = -1;
    int cursorSquare_ = 7;
    bool hintVisible_ = false;
    bool rulesVisible_ = true;
    bool opponentThinking_ = false;
    bool soundEnabled_ = true;
    std::uint64_t turnGeneration_ = 0U;
};
