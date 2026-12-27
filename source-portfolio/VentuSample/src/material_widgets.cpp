#include "material_widgets.hpp"

#include <QFontMetrics>
#include <QIcon>
#include <QLinearGradient>
#include <QPaintEvent>
#include <QPixmap>
#include <QPainter>
#include <QPainterPath>
#include <QRadialGradient>
#include <QStyle>
#include <QStyleOptionButton>
#include <QStyleOptionSlider>
#include <QStyleOptionButton>

#include <algorithm>
#include <cstdint>

namespace ventu::ui_materials {
namespace {

QPixmap brushedTexture() {
    static const QPixmap texture = [] {
        QPixmap image(128, 128);
        image.fill(Qt::transparent);
        QPainter painter(&image);
        for (int y = 0; y < 128; y += 2) {
            const int alpha = (y % 8 == 0) ? 14 : 5;
            painter.setPen(QColor(255, 245, 242, alpha));
            painter.drawLine(0, y, 127, y);
        }

        std::uint32_t seed = 0x43524154u;
        for (int point = 0; point < 1900; ++point) {
            seed = seed * 1664525u + 1013904223u;
            const int x = static_cast<int>((seed >> 8u) & 127u);
            seed = seed * 1664525u + 1013904223u;
            const int y = static_cast<int>((seed >> 8u) & 127u);
            const int alpha = 3 + static_cast<int>((seed >> 28u) & 7u);
            painter.setPen(QColor(255, 245, 242, alpha));
            painter.drawPoint(x, y);
        }
        return image;
    }();
    return texture;
}

QPixmap powderTexture() {
    static const QPixmap texture = [] {
        QPixmap image(96, 96);
        image.fill(Qt::transparent);
        QPainter painter(&image);

        std::uint32_t seed = 0x56454e54u;
        for (int point = 0; point < 2600; ++point) {
            seed = seed * 1103515245u + 12345u;
            const int x = static_cast<int>((seed >> 9u) % 96u);
            seed = seed * 1103515245u + 12345u;
            const int y = static_cast<int>((seed >> 9u) % 96u);
            const int alpha = 4 + static_cast<int>((seed >> 27u) & 7u);
            const bool highlight = (seed & 1u) != 0u;
            painter.setPen(highlight
                ? QColor(255, 238, 235, alpha)
                : QColor(0, 0, 0, alpha + 2));
            painter.drawPoint(x, y);
        }
        return image;
    }();
    return texture;
}

QColor translucent(QColor color, int alpha) {
    color.setAlpha(alpha);
    return color;
}

void drawTexture(QPainter& painter, const QRectF& bounds, bool brushed) {
    painter.save();
    QPainterPath clip;
    clip.addRoundedRect(bounds, 9.0, 9.0);
    painter.setClipPath(clip);
    // Keep texture tactile but quiet: polished surfaces should not compete with the signal.
    painter.setOpacity(brushed ? 0.42 : 0.30);
    painter.drawTiledPixmap(bounds, brushed ? brushedTexture() : powderTexture());
    painter.restore();
}

void drawFastener(QPainter& painter, const QPointF& center, qreal radius,
                  const QColor& metal) {
    painter.save();
    painter.setRenderHint(QPainter::Antialiasing, true);

    const QRectF shadow(center.x() - radius, center.y() - radius + 1.4,
                        radius * 2.0, radius * 2.0);
    painter.setPen(Qt::NoPen);
    painter.setBrush(QColor(0, 0, 0, 175));
    painter.drawEllipse(shadow);

    const QRectF head(center.x() - radius, center.y() - radius,
                      radius * 2.0, radius * 2.0);
    QRadialGradient face(center.x() - radius * 0.32, center.y() - radius * 0.42,
                         radius * 2.2);
    face.setColorAt(0.0, metal.lighter(185));
    face.setColorAt(0.38, metal.lighter(125));
    face.setColorAt(0.78, metal.darker(112));
    face.setColorAt(1.0, metal.darker(185));
    painter.setBrush(face);
    painter.setPen(QPen(metal.darker(210), 0.8));
    painter.drawEllipse(head);

    painter.setBrush(Qt::NoBrush);
    painter.setPen(QPen(translucent(metal.lighter(205), 150), 0.65));
    painter.drawArc(head.adjusted(0.6, 0.6, -0.6, -0.6), 35 * 16, 112 * 16);

    painter.setPen(QPen(QColor(34, 22, 22, 220), 1.25, Qt::SolidLine,
                        Qt::RoundCap));
    painter.drawLine(QPointF(center.x() - radius * 0.42, center.y() - radius * 0.36),
                     QPointF(center.x() + radius * 0.42, center.y() + radius * 0.36));
    painter.setPen(QPen(QColor(255, 245, 238, 115), 0.55));
    painter.drawLine(QPointF(center.x() - radius * 0.35, center.y() - radius * 0.48),
                     QPointF(center.x() + radius * 0.32, center.y() + radius * 0.18));
    painter.restore();
}

QLinearGradient verticalGradient(const QRectF& bounds, const QColor& top,
                                 const QColor& middle, const QColor& bottom) {
    QLinearGradient gradient(bounds.topLeft(), bounds.bottomLeft());
    gradient.setColorAt(0.0, top);
    gradient.setColorAt(0.48, middle);
    gradient.setColorAt(1.0, bottom);
    return gradient;
}

void drawRaisedCap(QPainter& painter, const QRectF& bounds, const QColor& base,
                   bool pressed, qreal radius) {
    const QRectF shadow = bounds.translated(0.0, pressed ? 0.8 : 2.8);
    painter.setPen(Qt::NoPen);
    painter.setBrush(QColor(0, 0, 0, pressed ? 90 : 175));
    painter.drawRoundedRect(shadow, radius, radius);

    const QColor top = pressed ? base.darker(112) : base.lighter(165);
    const QColor middle = pressed ? base : base.lighter(122);
    const QColor bottom = pressed ? base.lighter(108) : base.darker(142);
    painter.setBrush(verticalGradient(bounds, top, middle, bottom));
    painter.setPen(QPen(base.darker(215), 1.0));
    painter.drawRoundedRect(bounds, radius, radius);

    const QRectF face = bounds.adjusted(1.6, 1.4, -1.6, -1.8);
    painter.setBrush(Qt::NoBrush);
    painter.setPen(QPen(translucent(base.lighter(205), pressed ? 58 : 155), 0.8));
    painter.drawLine(face.topLeft() + QPointF(radius * 0.55, 0.3),
                     face.topRight() - QPointF(radius * 0.55, 0.3));
    painter.setPen(QPen(translucent(base.darker(230), pressed ? 70 : 190), 0.9));
    painter.drawLine(face.bottomLeft() + QPointF(radius * 0.55, -0.2),
                     face.bottomRight() - QPointF(radius * 0.55, -0.2));
}

} // namespace

MaterialChassis::MaterialChassis(QWidget* parent) : QWidget(parent) {
    setObjectName(QStringLiteral("materialChassis"));
    setAttribute(Qt::WA_OpaquePaintEvent, true);
    setAttribute(Qt::WA_StyledBackground, false);
    setAutoFillBackground(false);
}

void MaterialChassis::setMaterialPalette(const MaterialPalette& palette) {
    palette_ = palette;
    update();
}

void MaterialChassis::paintEvent(QPaintEvent*) {
    QPainter painter(this);
    painter.setRenderHint(QPainter::Antialiasing, true);

    const QRectF body = QRectF(rect()).adjusted(2.0, 2.0, -2.0, -2.0);
    const QColor darkEdge = palette_.page.darker(155);
    painter.fillRect(rect(), palette_.page);
    painter.setPen(QPen(darkEdge, 1.0));
    painter.setBrush(verticalGradient(body, palette_.edge.lighter(145),
                                      palette_.panel.darker(108), darkEdge));
    painter.drawRoundedRect(body, 15.0, 15.0);

    drawTexture(painter, body.adjusted(3.0, 3.0, -3.0, -3.0), false);

    const QRectF inner = body.adjusted(1.5, 1.5, -1.5, -1.5);
    painter.setBrush(Qt::NoBrush);
    painter.setPen(QPen(translucent(palette_.text, 34), 1.0));
    painter.drawRoundedRect(inner, 13.0, 13.0);
    painter.setPen(QPen(translucent(palette_.edge.lighter(180), 80), 1.0));
    painter.drawLine(QPointF(inner.left() + 18.0, inner.top() + 1.0),
                     QPointF(inner.right() - 18.0, inner.top() + 1.0));

    const QRectF leftBumper(5.0, 38.0, 10.0, std::max(0, height() - 76));
    const QRectF rightBumper(width() - 15.0, 38.0, 10.0, std::max(0, height() - 76));
    const auto drawBumper = [&painter](const QRectF& bumper) {
        QLinearGradient rubber(bumper.topLeft(), bumper.topRight());
        rubber.setColorAt(0.0, QColor("#070607"));
        rubber.setColorAt(0.5, QColor("#302A2B"));
        rubber.setColorAt(1.0, QColor("#090809"));
        painter.setPen(QPen(QColor("#080708"), 0.8));
        painter.setBrush(rubber);
        painter.drawRoundedRect(bumper, 3.0, 3.0);
        painter.setPen(QPen(QColor(255, 255, 255, 22), 0.7));
        for (qreal y = bumper.top() + 8.0; y < bumper.bottom() - 4.0; y += 12.0) {
            painter.drawLine(QPointF(bumper.left() + 2.0, y + 3.0),
                             QPointF(bumper.right() - 2.0, y - 3.0));
        }
    };
    if (leftBumper.height() > 0.0) drawBumper(leftBumper);
    if (rightBumper.height() > 0.0) drawBumper(rightBumper);

    drawFastener(painter, QPointF(23.0, 22.0), 4.3, palette_.edge);
    drawFastener(painter, QPointF(width() - 23.0, 22.0), 4.3, palette_.edge);
    drawFastener(painter, QPointF(23.0, height() - 22.0), 4.3, palette_.edge);
    drawFastener(painter, QPointF(width() - 23.0, height() - 22.0), 4.3, palette_.edge);
}

MaterialGroupBox::MaterialGroupBox(const QString& title, QWidget* parent)
    : QGroupBox(title, parent) {
    setObjectName(QStringLiteral("materialPanel"));
    setAttribute(Qt::WA_OpaquePaintEvent, true);
    setAttribute(Qt::WA_StyledBackground, false);
    setAutoFillBackground(false);
}

void MaterialGroupBox::setMaterialPalette(const MaterialPalette& palette) {
    palette_ = palette;
    update();
}

void MaterialGroupBox::paintEvent(QPaintEvent*) {
    QPainter painter(this);
    painter.setRenderHint(QPainter::Antialiasing, true);
    painter.fillRect(rect(), palette_.page);

    const QRectF body = QRectF(rect()).adjusted(1.0, 8.0, -2.0, -3.0);
    painter.setPen(Qt::NoPen);
    painter.setBrush(QColor(0, 0, 0, 150));
    painter.drawRoundedRect(body.translated(0.0, 2.2), 11.0, 11.0);

    painter.setPen(QPen(palette_.edge.darker(155), 1.0));
    painter.setBrush(verticalGradient(body, palette_.edge.lighter(125),
                                      palette_.panel, palette_.page.darker(118)));
    painter.drawRoundedRect(body, 11.0, 11.0);

    const QRectF face = body.adjusted(1.4, 1.4, -1.4, -1.4);
    painter.setPen(QPen(translucent(palette_.text, 42), 0.7));
    painter.setBrush(verticalGradient(face, palette_.panel.lighter(142),
                                      palette_.panel.lighter(112),
                                      palette_.panel.darker(118)));
    painter.drawRoundedRect(face, 9.5, 9.5);
    drawTexture(painter, face, true);

    // A restrained inner glazing rim adds a second tactile plane without
    // turning the panel into a translucent overlay or obscuring its controls.
    const QRectF glassRim = face.adjusted(4.0, 4.0, -4.0, -4.0);
    painter.setBrush(Qt::NoBrush);
    painter.setPen(QPen(translucent(palette_.text, 26), 0.65));
    painter.drawRoundedRect(glassRim, 7.0, 7.0);
    painter.setPen(QPen(translucent(palette_.accent, 62), 0.9));
    painter.drawLine(QPointF(glassRim.left() + 12.0, glassRim.top() + 0.8),
                     QPointF(glassRim.left() + std::min(112.0, glassRim.width() * 0.28),
                             glassRim.top() + 0.8));
    painter.setPen(QPen(translucent(palette_.page, 135), 0.8));
    painter.drawLine(QPointF(glassRim.left() + 12.0, glassRim.bottom() - 0.8),
                     QPointF(glassRim.right() - 12.0, glassRim.bottom() - 0.8));

    painter.setPen(QPen(translucent(palette_.text, 58), 0.8));
    painter.drawLine(face.left() + 14.0, face.top() + 1.0,
                     face.right() - 14.0, face.top() + 1.0);
    painter.setPen(QPen(translucent(palette_.page, 165), 0.8));
    painter.drawLine(face.left() + 14.0, face.bottom() - 1.0,
                     face.right() - 14.0, face.bottom() - 1.0);

    const QFont titleFont = font();
    QFont engravedFont = titleFont;
    engravedFont.setBold(true);
    engravedFont.setLetterSpacing(QFont::AbsoluteSpacing, 0.55);
    const QFontMetrics metrics(engravedFont);
    const QRectF titlePlate(18.0, 0.0, metrics.horizontalAdvance(title()) + 22.0,
                            std::max(20, metrics.height() + 2));
    painter.setBrush(palette_.page);
    painter.setPen(Qt::NoPen);
    painter.drawRoundedRect(titlePlate, 3.0, 3.0);
    painter.setFont(engravedFont);
    painter.setPen(translucent(palette_.muted, 225));
    painter.drawText(titlePlate.adjusted(9.0, 0.0, -5.0, 0.0),
                     Qt::AlignVCenter | Qt::AlignLeft, title());

    painter.setPen(QPen(translucent(palette_.accent, 165), 1.4));
    painter.drawLine(titlePlate.right() + 12.0, titlePlate.center().y(),
                     face.right() - 14.0, titlePlate.center().y());

    drawFastener(painter, QPointF(12.0, 20.0), 3.2, palette_.edge);
    drawFastener(painter, QPointF(width() - 13.0, 20.0), 3.2, palette_.edge);
    drawFastener(painter, QPointF(12.0, height() - 14.0), 3.2, palette_.edge);
    drawFastener(painter, QPointF(width() - 13.0, height() - 14.0), 3.2, palette_.edge);
}

MaterialButton::MaterialButton(const QString& text, QWidget* parent)
    : QPushButton(text, parent) {
    setObjectName(QStringLiteral("materialButton"));
    setAttribute(Qt::WA_Hover, true);
    setAttribute(Qt::WA_StyledBackground, false);
    setMinimumHeight(42);
    setCursor(Qt::PointingHandCursor);
    setAutoDefault(false);
    setDefault(false);
}

void MaterialButton::setMaterialPalette(const MaterialPalette& palette) {
    palette_ = palette;
    update();
}

void MaterialButton::paintEvent(QPaintEvent*) {
    QPainter painter(this);
    painter.setRenderHint(QPainter::Antialiasing, true);

    const bool enabled = isEnabled();
    const bool pressed = isDown();
    const bool primary = objectName() == QStringLiteral("primaryButton");
    const bool danger = objectName() == QStringLiteral("dangerButton");
    const QRectF outer = QRectF(rect()).adjusted(2.0, 2.0, -2.0, -3.0);
    const QColor capColor = primary
        ? (underMouse() ? palette_.accentHover : palette_.accent)
        : danger
            ? palette_.accent.darker(underMouse() ? 105 : 118)
            : palette_.panel.lighter(underMouse() ? 166 : 142);
    const QColor bezelColor = enabled ? palette_.edge.lighter(128) : palette_.edge.darker(110);

    painter.setPen(Qt::NoPen);
    painter.setBrush(QColor(0, 0, 0, pressed ? 75 : 160));
    painter.drawRoundedRect(outer.translated(0.0, pressed ? 1.0 : 3.0), 8.0, 8.0);

    painter.setBrush(verticalGradient(outer, bezelColor.lighter(150),
                                      bezelColor, bezelColor.darker(155)));
    painter.setPen(QPen(palette_.page.darker(160), 0.9));
    painter.drawRoundedRect(outer, 8.0, 8.0);

    QRectF cap = outer.adjusted(2.0, 1.6, -2.0, -2.8);
    if (pressed) cap.translate(0.0, 1.2);
    QColor faceTop = enabled ? capColor.lighter(155) : capColor.darker(108);
    QColor faceBottom = capColor.darker(pressed ? 118 : 142);
    if (pressed) std::swap(faceTop, faceBottom);
    painter.setBrush(verticalGradient(cap, faceTop, capColor, faceBottom));
    painter.setPen(QPen(capColor.darker(190), 0.9));
    painter.drawRoundedRect(cap, 6.5, 6.5);

    painter.setBrush(Qt::NoBrush);
    painter.setPen(QPen(translucent(palette_.text, enabled ? 82 : 28), 0.7));
    painter.drawLine(cap.left() + 9.0, cap.top() + 1.0,
                     cap.right() - 9.0, cap.top() + 1.0);

    painter.save();
    QPainterPath clip;
    clip.addRoundedRect(cap.adjusted(1.0, 1.0, -1.0, -1.0), 6.0, 6.0);
    painter.setClipPath(clip);
    painter.setPen(QPen(translucent(palette_.text, pressed ? 10 : 22), 0.65));
    for (qreal x = cap.left() + 8.0; x < cap.right() - 5.0; x += 9.0) {
        painter.drawLine(QPointF(x, cap.top() + 3.0), QPointF(x + 5.0, cap.top() + 3.0));
    }
    for (qreal x = cap.left() + 7.0; x < cap.right() - 5.0; x += 8.0) {
        painter.setPen(QPen(QColor(255, 248, 242, 24), 0.55));
        painter.drawLine(QPointF(x, cap.top() + 6.0), QPointF(x, cap.bottom() - 6.0));
        painter.setPen(QPen(QColor(0, 0, 0, 24), 0.55));
        painter.drawLine(QPointF(x + 1.2, cap.top() + 6.0),
                         QPointF(x + 1.2, cap.bottom() - 6.0));
    }
    painter.restore();

    const bool lampOn = isCheckable() && isChecked();
    const QPointF lampCenter(cap.right() - 10.0, cap.center().y());
    if (lampOn) {
        painter.setPen(QPen(palette_.accent.darker(170), 1.0));
        painter.setBrush(QColor(0, 0, 0, 190));
        painter.drawEllipse(lampCenter, 4.6, 4.6);
        QRadialGradient lens(lampCenter - QPointF(1.0, 1.2), 5.0);
        lens.setColorAt(0.0, palette_.accentHover.lighter(145));
        lens.setColorAt(0.45, palette_.accent);
        lens.setColorAt(1.0, palette_.accent.darker(165));
        painter.setBrush(lens);
        painter.setPen(QPen(palette_.accent.lighter(125), 0.7));
        painter.drawEllipse(lampCenter, 3.5, 3.5);
    }

    if (hasFocus()) {
        painter.setBrush(Qt::NoBrush);
        painter.setPen(QPen(palette_.focus, 1.6, Qt::DashLine));
        painter.drawRoundedRect(outer.adjusted(4.0, 4.0, -4.0, -4.0), 5.0, 5.0);
    }

    QColor labelColor = enabled ? (primary || danger ? palette_.page : palette_.text)
                                : palette_.muted.darker(145);
    if (!enabled && (primary || danger)) labelColor = palette_.text.darker(135);
    painter.setPen(labelColor);
    painter.setFont(font());

    QRect textRect = cap.toRect().adjusted(8, 1, lampOn ? -19 : -8, -1);
    if (!icon().isNull()) {
        const QSize iconExtent = iconSize();
        const QRect iconRect(textRect.left() + 3,
                             textRect.center().y() - iconExtent.height() / 2,
                             iconExtent.width(), iconExtent.height());
        icon().paint(&painter, iconRect, Qt::AlignCenter,
                     enabled ? QIcon::Normal : QIcon::Disabled);
        textRect.setLeft(iconRect.right() + 7);
    }
    const int buttonTextFlags = static_cast<int>(Qt::AlignCenter)
        | static_cast<int>(Qt::TextShowMnemonic);
    painter.drawText(textRect, buttonTextFlags, text());
}

MaterialSlider::MaterialSlider(Qt::Orientation orientation, QWidget* parent)
    : QSlider(orientation, parent) {
    setObjectName(QStringLiteral("materialSlider"));
    setAttribute(Qt::WA_StyledBackground, false);
    setAttribute(Qt::WA_OpaquePaintEvent, false);
    setAttribute(Qt::WA_Hover, true);
    setMinimumHeight(44);
    setMinimumWidth(76);
    setTracking(true);
}

void MaterialSlider::setMaterialPalette(const MaterialPalette& palette) {
    palette_ = palette;
    update();
}

void MaterialSlider::paintEvent(QPaintEvent*) {
    QPainter painter(this);
    painter.setRenderHint(QPainter::Antialiasing, true);

    const bool enabled = isEnabled();
    const bool hovering = underMouse();
    const bool pressed = isSliderDown();
    QStyleOptionSlider sliderOption;
    initStyleOption(&sliderOption);
    const QColor inactive = palette_.page.darker(135);
    const QColor railEdge = palette_.edge.darker(125);
    const QColor active = enabled ? palette_.accent : palette_.muted.darker(155);

    if (orientation() == Qt::Horizontal) {
        const qreal sideInset = 14.0;
        const qreal centerY = height() / 2.0;
        const qreal railWidth = std::max<qreal>(1.0, width() - sideInset * 2.0);
        const qreal range = std::max(1, maximum() - minimum());
        qreal ratio = static_cast<qreal>(sliderPosition() - minimum()) / range;
        ratio = std::clamp(ratio, 0.0, 1.0);
        if (sliderOption.upsideDown) ratio = 1.0 - ratio;

        const QRectF rail(sideInset, centerY - 4.5, railWidth, 9.0);
        painter.setPen(QPen(railEdge, 1.0));
        painter.setBrush(verticalGradient(rail, palette_.edge.lighter(112),
                                          inactive, palette_.page.darker(190)));
        painter.drawRoundedRect(rail, 4.0, 4.0);

        const QRectF innerRail = rail.adjusted(1.2, 1.2, -1.2, -1.2);
        painter.setPen(Qt::NoPen);
        painter.setBrush(verticalGradient(innerRail, palette_.page.darker(108),
                                          palette_.page, QColor("#050405")));
        painter.drawRoundedRect(innerRail, 3.0, 3.0);

        const qreal handleX = sideInset + ratio * railWidth;
        const QRectF activeRail(innerRail.left(), innerRail.top(),
                                std::max<qreal>(0.0, handleX - innerRail.left()),
                                innerRail.height());
        if (activeRail.width() > 0.5) {
            painter.setPen(Qt::NoPen);
            painter.setBrush(verticalGradient(activeRail, palette_.accentHover,
                                              active, palette_.accent.darker(155)));
            painter.drawRoundedRect(activeRail, 3.0, 3.0);
        }

        for (int tick = 0; tick <= 10; ++tick) {
            const qreal x = sideInset + railWidth * tick / 10.0;
            painter.setPen(QPen(translucent(palette_.muted, tick % 5 == 0 ? 105 : 55), 0.8));
            painter.drawLine(QPointF(x, rail.top() - (tick % 5 == 0 ? 5.0 : 3.0)),
                             QPointF(x, rail.top() - 1.0));
        }

        const QRectF handle(handleX - 13.0, centerY - 14.0, 26.0, 28.0);
        painter.setPen(QPen(palette_.page.darker(185), 0.9));
        painter.setBrush(QColor(0, 0, 0, 170));
        painter.drawRoundedRect(handle.translated(0.0, 2.0), 6.0, 6.0);

        QLinearGradient metal(handle.topLeft(), handle.topRight());
        const QColor brushedHighlight = pressed ? QColor("#FFF8F3")
            : hovering ? QColor("#F1E9E5") : QColor("#D6CECA");
        metal.setColorAt(0.0, QColor("#6D6262"));
        metal.setColorAt(0.18, brushedHighlight);
        metal.setColorAt(0.42, pressed ? QColor("#A79A96") : QColor("#766B6A"));
        metal.setColorAt(0.72, pressed ? QColor("#E4DCD7") : QColor("#C4BAB6"));
        metal.setColorAt(1.0, QColor("#514849"));
        painter.setBrush(metal);
        painter.setPen(QPen(palette_.edge.lighter(155), 0.9));
        painter.drawRoundedRect(handle, 6.0, 6.0);

        for (int ridge = 0; ridge < 5; ++ridge) {
            const qreal x = handle.left() + 6.0 + ridge * 3.5;
            painter.setPen(QPen(QColor(255, 250, 245, ridge == 2 ? 120 : 65), 0.7));
            painter.drawLine(QPointF(x, handle.top() + 5.0),
                             QPointF(x, handle.bottom() - 5.0));
        }
        painter.setPen(QPen(palette_.accent.darker(115), 1.4));
        painter.drawLine(QPointF(handle.center().x(), handle.top() + 4.0),
                         QPointF(handle.center().x(), handle.bottom() - 4.0));
        painter.setPen(QPen(QColor(255, 255, 255, 130), 0.7));
        painter.drawLine(QPointF(handle.left() + 7.0, handle.top() + 1.5),
                         QPointF(handle.right() - 7.0, handle.top() + 1.5));
        if (hasFocus()) {
            painter.setBrush(Qt::NoBrush);
            painter.setPen(QPen(palette_.focus, 1.2, Qt::DashLine));
            painter.drawRoundedRect(handle.adjusted(-2.5, -2.5, 2.5, 2.5), 7.0, 7.0);
        }
    } else {
        const qreal sideInset = 14.0;
        const qreal centerX = width() / 2.0;
        const qreal railHeight = std::max<qreal>(1.0, height() - sideInset * 2.0);
        const qreal range = std::max(1, maximum() - minimum());
        qreal ratio = static_cast<qreal>(sliderPosition() - minimum()) / range;
        ratio = std::clamp(ratio, 0.0, 1.0);
        if (sliderOption.upsideDown) ratio = 1.0 - ratio;

        const QRectF rail(centerX - 4.5, sideInset, 9.0, railHeight);
        painter.setPen(QPen(railEdge, 1.0));
        painter.setBrush(verticalGradient(rail, palette_.edge.lighter(112),
                                          inactive, palette_.page.darker(190)));
        painter.drawRoundedRect(rail, 4.0, 4.0);

        const qreal handleY = sideInset + (1.0 - ratio) * railHeight;
        const QRectF activeRail(rail.left() + 1.2, handleY,
                                rail.width() - 2.4,
                                std::max<qreal>(0.0, rail.bottom() - handleY));
        painter.setPen(Qt::NoPen);
        painter.setBrush(palette_.accent);
        painter.drawRoundedRect(activeRail, 3.0, 3.0);

        const QRectF handle(centerX - 14.0, handleY - 13.0, 28.0, 26.0);
        drawRaisedCap(painter, handle, QColor("#A79A96"), pressed, 6.0);
        if (hasFocus()) {
            painter.setBrush(Qt::NoBrush);
            painter.setPen(QPen(palette_.focus, 1.4, Qt::DashLine));
            painter.drawRoundedRect(handle.adjusted(-2.5, -2.5, 2.5, 2.5), 7.0, 7.0);
        }
    }
}

MaterialToggle::MaterialToggle(const QString& text, QWidget* parent)
    : QCheckBox(text, parent) {
    setObjectName(QStringLiteral("materialToggle"));
    setAttribute(Qt::WA_Hover, true);
    setAttribute(Qt::WA_StyledBackground, false);
    setCursor(Qt::PointingHandCursor);
}

void MaterialToggle::setMaterialPalette(const MaterialPalette& palette) {
    palette_ = palette;
    update();
}

void MaterialToggle::paintEvent(QPaintEvent*) {
    QStyleOptionButton option;
    initStyleOption(&option);

    QPainter painter(this);
    painter.setRenderHint(QPainter::Antialiasing, true);

    QRect indicator = style()->subElementRect(QStyle::SE_CheckBoxIndicator, &option, this);
    if (!indicator.isValid() || indicator.isEmpty()) {
        indicator = QRect(2, (height() - 23) / 2, 42, 23);
    }

    const bool enabled = isEnabled();
    const QColor well = palette_.page.darker(165);
    const QRectF switchWell(indicator.adjusted(0, 1, 0, -1));
    const bool hovering = underMouse();
    painter.setPen(QPen(hovering ? palette_.accent : palette_.edge.darker(140), 1.0));
    painter.setBrush(verticalGradient(switchWell,
                                      hovering ? palette_.edge.lighter(145) : palette_.edge.darker(125),
                                      well, QColor("#050405")));
    painter.drawRoundedRect(switchWell, switchWell.height() / 2.0,
                            switchWell.height() / 2.0);

    const qreal knobRadius = switchWell.height() * 0.39;
    const qreal knobX = isChecked() ? switchWell.right() - knobRadius - 2.0
                                    : switchWell.left() + knobRadius + 2.0;
    const QPointF knobCenter(knobX, switchWell.center().y());
    painter.setPen(QPen(palette_.page.darker(180), 0.8));
    painter.setBrush(QColor(0, 0, 0, 175));
    painter.drawEllipse(knobCenter + QPointF(0.0, 1.0), knobRadius, knobRadius);

    QRadialGradient knob(knobCenter - QPointF(knobRadius * 0.28, knobRadius * 0.35),
                         knobRadius * 2.2);
    knob.setColorAt(0.0, QColor("#F6F0ED"));
    knob.setColorAt(0.35, QColor("#C4BAB6"));
    knob.setColorAt(0.75, QColor("#777071"));
    knob.setColorAt(1.0, QColor("#3B3234"));
    painter.setBrush(knob);
    painter.setPen(QPen(QColor("#D7CECA"), 0.7));
    painter.drawEllipse(knobCenter, knobRadius, knobRadius);

    const QColor lamp = isChecked() ? palette_.accent : palette_.edge.darker(125);
    const QPointF lampCenter(switchWell.center().x(),
                             switchWell.center().y());
    painter.setPen(QPen(lamp.darker(170), 0.6));
    painter.setBrush(lamp);
    painter.drawEllipse(lampCenter, 2.0, 2.0);

    QRect textRect = style()->subElementRect(QStyle::SE_CheckBoxContents, &option, this);
    if (!textRect.isValid() || textRect.isEmpty()) {
        textRect = QRect(indicator.right() + 10, 0,
                         width() - indicator.right() - 12, height());
    }
    const QColor label = enabled ? palette_.text : palette_.muted.darker(150);
    painter.setPen(label);
    painter.setFont(font());
    const int toggleTextFlags =
        static_cast<int>(Qt::AlignLeft | Qt::AlignVCenter)
        | static_cast<int>(Qt::TextShowMnemonic);
    painter.drawText(textRect, toggleTextFlags, text());

    if (hasFocus()) {
        painter.setBrush(Qt::NoBrush);
        painter.setPen(QPen(palette_.focus, 1.3, Qt::DashLine));
        painter.drawRoundedRect(indicator.adjusted(-2, -2, 2, 2), 7.0, 7.0);
    }
}

} // namespace ventu::ui_materials
