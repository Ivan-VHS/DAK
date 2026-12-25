#include "dak/frameforge.h"

#include <QApplication>
#include <QBuffer>
#include <QColorDialog>
#include <QComboBox>
#include <QDoubleSpinBox>
#include <QDir>
#include <QFile>
#include <QFileDialog>
#include <QFutureWatcher>
#include <QHBoxLayout>
#include <QImage>
#include <QVector>
#include <QStatusBar>
#include <QMap>
#include <QImageReader>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QLabel>
#include <QListWidget>
#include <QMainWindow>
#include <QMessageBox>
#include <QMouseEvent>
#include <QPainter>
#include <QPolygon>
#include <QProcess>
#include <QPushButton>
#include <QSaveFile>
#include <QSet>
#include <QSignalBlocker>
#include <QSlider>
#include <QSpinBox>
#include <QStandardPaths>
#include <QTemporaryDir>
#include <QTimer>
#include <QUuid>
#include <QVBoxLayout>
#include <QtConcurrent/QtConcurrentRun>

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <limits>
#include <vector>
#include <utility>
#include <functional>

namespace {
constexpr quint64 kRasterLimit = UINT64_C(536870912);
constexpr qint64 kProjectLimit = INT64_C(268435456);
const QColor kInk("#202020");
const QColor kPaper("#FAF9F5");
const QColor kAccent("#FFD600");

struct Layer {
    QString id;
    QString name;
    bool visible = true;
    QMap<int, QImage> cels;
    QVector<DakFrameForgeKeyframe> keys;
};

struct Project {
    int width = 1920;
    int height = 1080;
    int fps = 24;
    int frames = 120;
    QVector<Layer> layers;
};

uint32_t trackId(const QString &id)
{
    uint32_t hash = UINT32_C(2166136261);
    for (const unsigned char byte : id.toUtf8()) {
        hash ^= static_cast<uint32_t>(byte);
        hash *= UINT32_C(16777619);
    }
    return hash == 0u ? 1u : hash;
}

Layer newLayer(const QString &name)
{
    Layer layer;
    layer.id = QUuid::createUuid().toString(QUuid::WithoutBraces);
    layer.name = name;
    layer.keys.push_back({0u, 0.0f, 0.0f, 0.0f, 1.0f, 1.0f, 1.0f,
                          DAK_FRAMEFORGE_EASE_LINEAR});
    return layer;
}

DakFrameForgeStatus evaluate(const Layer &layer, int frame, DakFrameForgePose *pose)
{
    if (pose == nullptr || layer.keys.isEmpty()) return DAK_FRAMEFORGE_INVALID_KEYFRAMES;
    const DakFrameForgeTrack track{
        trackId(layer.id), layer.keys.constData(), static_cast<size_t>(layer.keys.size()),
        layer.visible ? 1u : 0u, 0u
    };
    return dak_frameforge_evaluate_track(&track, static_cast<uint64_t>(std::max(0, frame)), pose);
}

bool validateProject(const Project &project, QString *error)
{
    if (project.width <= 0 || project.height <= 0
        || project.width > static_cast<int>(DAK_FRAMEFORGE_MAX_DIMENSION)
        || project.height > static_cast<int>(DAK_FRAMEFORGE_MAX_DIMENSION)
        || static_cast<quint64>(project.width) * static_cast<quint64>(project.height) > DAK_FRAMEFORGE_MAX_PIXELS
        || project.fps < 1 || project.fps > static_cast<int>(DAK_FRAMEFORGE_MAX_FPS)
        || project.frames < 1 || project.frames > static_cast<int>(DAK_FRAMEFORGE_MAX_FRAMES)
        || project.layers.isEmpty() || project.layers.size() > static_cast<int>(DAK_FRAMEFORGE_MAX_TRACKS)) {
        if (error) *error = QStringLiteral("Недопустимые размеры, FPS, длительность или количество слоёв.");
        return false;
    }

    QSet<QString> ids;
    quint64 rasterBytes = 0u;
    std::vector<DakFrameForgeTrack> tracks;
    tracks.reserve(static_cast<size_t>(project.layers.size()));
    for (const Layer &layer : project.layers) {
        if (layer.id.isEmpty() || layer.name.trimmed().isEmpty() || layer.name.size() > 100
            || ids.contains(layer.id) || layer.keys.isEmpty()
            || layer.keys.size() > static_cast<int>(DAK_FRAMEFORGE_MAX_KEYFRAMES_PER_TRACK)
            || layer.cels.size() > project.frames) {
            if (error) *error = QStringLiteral("Некорректный слой, идентификатор, число ключей или cels.");
            return false;
        }
        ids.insert(layer.id);
        for (auto it = layer.cels.cbegin(); it != layer.cels.cend(); ++it) {
            if (it.key() < 0 || it.key() >= project.frames
                || it.value().size() != QSize(project.width, project.height)) {
                if (error) *error = QStringLiteral("Размер или номер кадра не совпадает с проектом.");
                return false;
            }
            rasterBytes += static_cast<quint64>(it.value().sizeInBytes());
            if (rasterBytes > kRasterLimit) {
                if (error) *error = QStringLiteral("Рисунки превышают лимит 512 МиБ.");
                return false;
            }
        }
        tracks.push_back({trackId(layer.id), layer.keys.constData(),
                          static_cast<size_t>(layer.keys.size()), layer.visible ? 1u : 0u, 0u});
    }
    const DakFrameForgeProject nativeProject{
        static_cast<uint32_t>(project.width), static_cast<uint32_t>(project.height),
        static_cast<uint32_t>(project.fps), static_cast<uint32_t>(project.frames),
        tracks.data(), tracks.size(), {0u, 0u}
    };
    const DakFrameForgeStatus result = dak_frameforge_validate_project(&nativeProject);
    if (result != DAK_FRAMEFORGE_OK) {
        if (error) *error = QStringLiteral("C11 FrameForge core отклонил проект: %1").arg(static_cast<int>(result));
        return false;
    }
    return true;
}

void drawTinted(QPainter &painter, const QImage &image, const QColor &tint)
{
    if (image.isNull()) return;
    QImage ghost(image.size(), QImage::Format_ARGB32_Premultiplied);
    ghost.fill(Qt::transparent);
    QPainter layerPainter(&ghost);
    layerPainter.drawImage(0, 0, image);
    layerPainter.setCompositionMode(QPainter::CompositionMode_SourceIn);
    layerPainter.fillRect(ghost.rect(), tint);
    layerPainter.end();
    painter.save();
    painter.setOpacity(0.18);
    painter.drawImage(0, 0, ghost);
    painter.restore();
}

QImage renderFrame(const Project &project, int frame, bool onion = false, int selectedLayer = -1)
{
    QImage image(project.width, project.height, QImage::Format_ARGB32_Premultiplied);
    image.fill(kPaper);
    QPainter painter(&image);
    painter.setRenderHint(QPainter::Antialiasing, true);
    painter.setRenderHint(QPainter::SmoothPixmapTransform, true);
    const QPointF center(project.width / 2.0, project.height / 2.0);

    for (int index = 0; index < project.layers.size(); ++index) {
        const Layer &layer = project.layers.at(index);
        if (!layer.visible) continue;
        DakFrameForgePose pose{};
        if (evaluate(layer, frame, &pose) != DAK_FRAMEFORGE_OK) continue;
        painter.save();
        painter.translate(center.x() + pose.x, center.y() + pose.y);
        painter.rotate(pose.rotation_degrees);
        painter.scale(pose.scale_x, pose.scale_y);
        painter.translate(-center.x(), -center.y());
        painter.setOpacity(std::clamp(static_cast<double>(pose.opacity), 0.0, 1.0));

        if (onion && index == selectedLayer) {
            const auto previous = layer.cels.constFind(frame - 1);
            if (previous != layer.cels.cend()) drawTinted(painter, previous.value(), QColor("#477B91"));
            const auto next = layer.cels.constFind(frame + 1);
            if (next != layer.cels.cend()) drawTinted(painter, next.value(), QColor("#AA793D"));
        }
        const auto cel = layer.cels.constFind(frame);
        if (cel != layer.cels.cend()) painter.drawImage(QPoint(0, 0), cel.value());
        painter.restore();
    }
    painter.end();
    return image;
}

QJsonObject projectToJson(const Project &project)
{
    QJsonArray layers;
    for (const Layer &layer : project.layers) {
        QJsonArray keys;
        for (const DakFrameForgeKeyframe &key : layer.keys) {
            keys.append(QJsonObject{
                {QStringLiteral("frame"), static_cast<qint64>(key.frame)},
                {QStringLiteral("x"), key.x}, {QStringLiteral("y"), key.y},
                {QStringLiteral("rotation"), key.rotation_degrees},
                {QStringLiteral("scaleX"), key.scale_x}, {QStringLiteral("scaleY"), key.scale_y},
                {QStringLiteral("opacity"), key.opacity}, {QStringLiteral("easing"), static_cast<int>(key.easing)}
            });
        }
        QJsonObject cels;
        for (auto it = layer.cels.cbegin(); it != layer.cels.cend(); ++it) {
            QByteArray bytes;
            QBuffer buffer(&bytes);
            if (buffer.open(QIODevice::WriteOnly) && it.value().save(&buffer, "PNG"))
                cels.insert(QString::number(it.key()), QString::fromLatin1(bytes.toBase64()));
        }
        layers.append(QJsonObject{
            {QStringLiteral("id"), layer.id}, {QStringLiteral("name"), layer.name},
            {QStringLiteral("visible"), layer.visible}, {QStringLiteral("keyframes"), keys},
            {QStringLiteral("cels"), cels}
        });
    }
    return {
        {QStringLiteral("schema"), QStringLiteral("dak.frameforge.project.v1")},
        {QStringLiteral("version"), 1}, {QStringLiteral("width"), project.width},
        {QStringLiteral("height"), project.height}, {QStringLiteral("fps"), project.fps},
        {QStringLiteral("frameCount"), project.frames}, {QStringLiteral("layers"), layers}
    };
}

bool projectFromJson(const QJsonObject &root, Project *destination, QString *error)
{
    if (destination == nullptr
        || root.value(QStringLiteral("schema")).toString() != QStringLiteral("dak.frameforge.project.v1")
        || root.value(QStringLiteral("version")).toInt() != 1
        || !root.value(QStringLiteral("layers")).isArray()) {
        if (error) *error = QStringLiteral("Формат проекта не поддерживается.");
        return false;
    }
    Project loaded;
    loaded.width = root.value(QStringLiteral("width")).toInt(-1);
    loaded.height = root.value(QStringLiteral("height")).toInt(-1);
    loaded.fps = root.value(QStringLiteral("fps")).toInt(-1);
    loaded.frames = root.value(QStringLiteral("frameCount")).toInt(-1);
    if (loaded.width < 1 || loaded.height < 1
        || loaded.width > static_cast<int>(DAK_FRAMEFORGE_MAX_DIMENSION)
        || loaded.height > static_cast<int>(DAK_FRAMEFORGE_MAX_DIMENSION)
        || static_cast<quint64>(loaded.width) * static_cast<quint64>(loaded.height) > DAK_FRAMEFORGE_MAX_PIXELS
        || loaded.fps < 1 || loaded.fps > static_cast<int>(DAK_FRAMEFORGE_MAX_FPS)
        || loaded.frames < 1 || loaded.frames > static_cast<int>(DAK_FRAMEFORGE_MAX_FRAMES)) {
        if (error) *error = QStringLiteral("Размеры, частота или длительность проекта выходят за пределы FrameForge.");
        return false;
    }
    quint64 decodedRasterBytes = 0u;
    const QJsonArray rows = root.value(QStringLiteral("layers")).toArray();
    if (rows.isEmpty() || rows.size() > static_cast<int>(DAK_FRAMEFORGE_MAX_TRACKS)) {
        if (error) *error = QStringLiteral("Количество слоёв проекта недопустимо.");
        return false;
    }

    for (const QJsonValue &row : rows) {
        if (!row.isObject()) return false;
        const QJsonObject object = row.toObject();
        Layer layer;
        layer.id = object.value(QStringLiteral("id")).toString();
        layer.name = object.value(QStringLiteral("name")).toString();
        layer.visible = object.value(QStringLiteral("visible")).toBool(true);
        const QJsonArray keys = object.value(QStringLiteral("keyframes")).toArray();
        if (keys.isEmpty() || keys.size() > static_cast<int>(DAK_FRAMEFORGE_MAX_KEYFRAMES_PER_TRACK)) return false;
        for (const QJsonValue &value : keys) {
            const QJsonObject key = value.toObject();
            const qint64 frame = static_cast<qint64>(key.value(QStringLiteral("frame")).toDouble(-1.0));
            if (frame < 0) return false;
            layer.keys.push_back({
                static_cast<uint64_t>(frame),
                static_cast<float>(key.value(QStringLiteral("x")).toDouble()),
                static_cast<float>(key.value(QStringLiteral("y")).toDouble()),
                static_cast<float>(key.value(QStringLiteral("rotation")).toDouble()),
                static_cast<float>(key.value(QStringLiteral("scaleX")).toDouble(1.0)),
                static_cast<float>(key.value(QStringLiteral("scaleY")).toDouble(1.0)),
                static_cast<float>(key.value(QStringLiteral("opacity")).toDouble(1.0)),
                static_cast<uint32_t>(key.value(QStringLiteral("easing")).toInt())
            });
        }
        const QJsonObject cels = object.value(QStringLiteral("cels")).toObject();
        if (cels.size() > loaded.frames) return false;
        for (auto it = cels.constBegin(); it != cels.constEnd(); ++it) {
            bool ok = false;
            const int frame = it.key().toInt(&ok);
            const QByteArray png = QByteArray::fromBase64(it.value().toString().toLatin1());
            if (!ok || frame < 0 || frame >= loaded.frames || png.isEmpty()) {
                if (error) *error = QStringLiteral("Номер кадра cels выходит за границы проекта.");
                return false;
            }
            const quint64 celBytes = static_cast<quint64>(loaded.width)
                * static_cast<quint64>(loaded.height) * UINT64_C(4);
            if (celBytes > kRasterLimit || decodedRasterBytes > kRasterLimit - celBytes) {
                if (error) *error = QStringLiteral("Рисунки проекта превышают лимит 512 МиБ.");
                return false;
            }
            QBuffer buffer;
            buffer.setData(png);
            if (!buffer.open(QIODevice::ReadOnly)) return false;
            QImageReader reader(&buffer);
            if (reader.size() != QSize(loaded.width, loaded.height)) return false;
            QImage cel = reader.read();
            if (cel.isNull()) return false;
            decodedRasterBytes += celBytes;
            layer.cels.insert(frame, cel.convertToFormat(QImage::Format_ARGB32_Premultiplied));
        }
        loaded.layers.push_back(std::move(layer));
    }
    if (!validateProject(loaded, error)) return false;
    *destination = std::move(loaded);
    return true;
}

class Canvas final : public QWidget {
public:
    explicit Canvas(QWidget *parent = nullptr) : QWidget(parent)
    {
        setMinimumSize(480, 300);
        setMouseTracking(true);
    }
    void setProject(Project *project) { project_ = project; update(); }
    void setFrame(int frame) { frame_ = frame; update(); }
    void setLayer(int layer) { activeLayer_ = layer; update(); }
    void setOnion(bool enabled) { onion_ = enabled; update(); }
    void setBrush(const QColor &colour, int size, bool eraser)
    {
        colour_ = colour; size_ = std::clamp(size, 1, 256); eraser_ = eraser;
    }
    std::function<void(const QString &)> notice;

protected:
    void paintEvent(QPaintEvent *) override
    {
        QPainter painter(this);
        painter.fillRect(rect(), QColor("#0B0B0B"));
        if (project_ == nullptr) return;
        const QSize fitted = QSize(project_->width, project_->height).scaled(size() - QSize(36, 36), Qt::KeepAspectRatio);
        if (fitted.isEmpty()) return;
        area_ = QRect((width() - fitted.width()) / 2, (height() - fitted.height()) / 2,
                      fitted.width(), fitted.height());
        painter.fillRect(area_, kPaper);
        painter.setRenderHint(QPainter::SmoothPixmapTransform, true);
        painter.drawImage(area_, renderFrame(*project_, frame_, onion_, activeLayer_));
        painter.setPen(QPen(kAccent, 1));
        painter.setBrush(Qt::NoBrush);
        painter.drawRect(area_);
    }

    void mousePressEvent(QMouseEvent *event) override
    {
        if (event->button() != Qt::LeftButton || project_ == nullptr
            || activeLayer_ < 0 || activeLayer_ >= project_->layers.size()) return;
        const QPointF point = mapToCanvas(event->position());
        if (!inside(point)) return;
        previous_ = point;
        drawing_ = true;
        stroke(point, point);
    }

    void mouseMoveEvent(QMouseEvent *event) override
    {
        if (!drawing_ || project_ == nullptr) return;
        const QPointF point = mapToCanvas(event->position());
        if (inside(point) || inside(previous_)) stroke(previous_, point);
        previous_ = point;
    }

    void mouseReleaseEvent(QMouseEvent *event) override
    {
        if (event->button() == Qt::LeftButton && drawing_) {
            drawing_ = false;
            update();
        }
    }

private:
    Project *project_ = nullptr;
    int frame_ = 0;
    int activeLayer_ = 0;
    int size_ = 8;
    bool onion_ = true;
    bool eraser_ = false;
    bool drawing_ = false;
    QColor colour_ = kInk;
    QPointF previous_;
    QRect area_;

    QPointF mapToCanvas(const QPointF &point) const
    {
        if (area_.isEmpty() || project_ == nullptr) return {};
        return QPointF((point.x() - area_.left()) * project_->width / area_.width(),
                       (point.y() - area_.top()) * project_->height / area_.height());
    }

    bool inside(const QPointF &point) const
    {
        return project_ != nullptr && point.x() >= 0.0 && point.y() >= 0.0
            && point.x() < project_->width && point.y() < project_->height;
    }

    void stroke(const QPointF &from, const QPointF &to)
    {
        Layer &layer = project_->layers[activeLayer_];
        QImage &cel = layer.cels[frame_];
        if (cel.isNull()) {
            quint64 used = 0u;
            for (const Layer &item : project_->layers)
                for (auto it = item.cels.cbegin(); it != item.cels.cend(); ++it)
                    used += static_cast<quint64>(it.value().sizeInBytes());
            const quint64 next = static_cast<quint64>(project_->width)
                * static_cast<quint64>(project_->height) * UINT64_C(4);
            if (next > kRasterLimit || used > kRasterLimit - next) {
                if (notice) notice(QStringLiteral("Достигнут лимит 512 МиБ для рисунков проекта."));
                drawing_ = false;
                return;
            }
            cel = QImage(project_->width, project_->height, QImage::Format_ARGB32_Premultiplied);
            cel.fill(Qt::transparent);
        }
        QPainter painter(&cel);
        painter.setRenderHint(QPainter::Antialiasing, true);
        if (eraser_) painter.setCompositionMode(QPainter::CompositionMode_Clear);
        painter.setPen(QPen(colour_, size_, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
        painter.drawLine(from, to);
        painter.end();
        update();
    }
};

class Timeline final : public QWidget {
public:
    explicit Timeline(QWidget *parent = nullptr) : QWidget(parent)
    {
        setMinimumHeight(100);
        setMaximumHeight(170);
    }
    void setProject(const Project *project) { project_ = project; update(); }
    void setFrame(int frame) { frame_ = frame; update(); }
    std::function<void(int)> selectFrame;

protected:
    void paintEvent(QPaintEvent *) override
    {
        QPainter painter(this);
        painter.fillRect(rect(), QColor("#111111"));
        if (project_ == nullptr || project_->frames <= 0) return;
        const int left = 112;
        const int right = width() - 12;
        const int span = std::max(1, right - left);
        painter.setPen(QColor("#777777"));
        for (int tick = 0; tick < project_->frames; tick += 10) {
            const int x = left + static_cast<int>(static_cast<double>(tick) / project_->frames * span);
            painter.drawLine(x, 2, x, 22);
            painter.drawText(x + 3, 17, QString::number(tick));
        }
        const int rows = std::min(4, project_->layers.size());
        for (int row = 0; row < rows; ++row) {
            const int y = 40 + row * 24;
            painter.setPen(Qt::white);
            painter.drawText(8, y + 4, project_->layers.at(row).name.left(14));
            painter.setPen(QColor("#414141"));
            painter.drawLine(left, y + 8, right, y + 8);
            painter.setPen(Qt::NoPen);
            painter.setBrush(kAccent);
            for (const DakFrameForgeKeyframe &key : project_->layers.at(row).keys) {
                const int x = left + static_cast<int>(static_cast<double>(key.frame) / project_->frames * span);
                QPolygon diamond;
                diamond << QPoint(x, y + 1) << QPoint(x + 5, y + 8)
                        << QPoint(x, y + 15) << QPoint(x - 5, y + 8);
                painter.drawPolygon(diamond);
            }
        }
        const int x = left + static_cast<int>(static_cast<double>(frame_) / project_->frames * span);
        painter.setPen(QPen(kAccent, 2));
        painter.drawLine(x, 0, x, height());
    }

    void mousePressEvent(QMouseEvent *event) override
    {
        if (project_ == nullptr || !selectFrame) return;
        const int left = 112;
        const int span = std::max(1, width() - left - 12);
        const double amount = std::clamp((event->position().x() - left) / span, 0.0, 1.0);
        selectFrame(std::clamp(static_cast<int>(std::lround(amount * (project_->frames - 1))),
                               0, project_->frames - 1));
    }

private:
    const Project *project_ = nullptr;
    int frame_ = 0;
};

QDoubleSpinBox *numberField(double minimum, double maximum, double step, QWidget *parent)
{
    auto *field = new QDoubleSpinBox(parent);
    field->setRange(minimum, maximum);
    field->setSingleStep(step);
    field->setDecimals(2);
    return field;
}

QPushButton *makeButton(const QString &label, QWidget *parent, bool accent = false)
{
    auto *button = new QPushButton(label, parent);
    button->setMinimumHeight(32);
    button->setCursor(Qt::PointingHandCursor);
    if (accent) button->setObjectName(QStringLiteral("accent"));
    return button;
}

class FrameForgeWindow final : public QMainWindow {
public:
    FrameForgeWindow()
    {
        setWindowTitle(QStringLiteral("FrameForge Studio · Duck"));
        resize(1440, 900);
        setMinimumSize(1100, 680);
        project_.layers.push_back(newLayer(QStringLiteral("Layer 01")));
        build();
        setStyleSheet(QStringLiteral(R"(
            QMainWindow,QWidget{background:#101010;color:#fff;font-family:"Segoe UI";font-size:10pt}
            QListWidget,QComboBox,QSpinBox,QDoubleSpinBox{background:#1B1B1B;border:1px solid #444;border-radius:7px;padding:4px}
            QPushButton{background:#202020;color:#fff;border:1px solid #444;border-radius:7px;padding:7px 10px}
            QPushButton:hover{border-color:#FFD600;background:#29250F}
            QPushButton#accent{background:#FFD600;color:#111;font-weight:700;border-color:#FFD600}
            QListWidget::item{padding:8px;border-bottom:1px solid #333}
            QListWidget::item:selected{background:#463B00;border:1px solid #FFD600}
            QSlider::groove:horizontal{height:5px;background:#414141;border-radius:2px}
            QSlider::handle:horizontal{width:14px;margin:-5px 0;border-radius:7px;background:#FFD600}
        )"));
        statusBar()->showMessage(QStringLiteral("Локальная покадровая студия · без сетевой зависимости"));
    }

private:
    Project project_;
    int frame_ = 0;
    int activeLayer_ = 0;
    QColor brushColour_ = kInk;
    int brushSize_ = 8;
    bool eraser_ = false;
    bool playing_ = false;
    Canvas *canvas_ = nullptr;
    Timeline *timeline_ = nullptr;
    QListWidget *layers_ = nullptr;
    QSlider *frameSlider_ = nullptr;
    QLabel *frameLabel_ = nullptr;
    QComboBox *resolution_ = nullptr;
    QComboBox *fps_ = nullptr;
    QSpinBox *duration_ = nullptr;
    QSpinBox *brush_ = nullptr;
    QDoubleSpinBox *x_ = nullptr;
    QDoubleSpinBox *y_ = nullptr;
    QDoubleSpinBox *rotation_ = nullptr;
    QDoubleSpinBox *scaleX_ = nullptr;
    QDoubleSpinBox *scaleY_ = nullptr;
    QDoubleSpinBox *opacity_ = nullptr;
    QComboBox *easing_ = nullptr;
    QPushButton *onion_ = nullptr;
    QPushButton *colour_ = nullptr;
    QTimer *timer_ = nullptr;

    void build()
    {
        auto *root = new QWidget(this);
        auto *layout = new QVBoxLayout(root);
        layout->setContentsMargins(12, 10, 12, 10);
        auto *toolbar = new QHBoxLayout;
        auto *brand = new QLabel(QStringLiteral("FRAMEFORGE  /  STUDIO"), root);
        brand->setStyleSheet(QStringLiteral("font-weight:800;letter-spacing:2px;color:#FFD600"));
        toolbar->addWidget(brand);
        auto *newButton = makeButton(QStringLiteral("Новый"), root);
        auto *openButton = makeButton(QStringLiteral("Открыть"), root);
        auto *saveButton = makeButton(QStringLiteral("Сохранить"), root);
        toolbar->addWidget(newButton);
        toolbar->addWidget(openButton);
        toolbar->addWidget(saveButton);
        toolbar->addStretch();
        auto *pngButton = makeButton(QStringLiteral("PNG sequence"), root);
        auto *mp4Button = makeButton(QStringLiteral("Экспорт MP4"), root, true);
        toolbar->addWidget(pngButton);
        toolbar->addWidget(mp4Button);
        layout->addLayout(toolbar);

        auto *format = new QHBoxLayout;
        format->addWidget(new QLabel(QStringLiteral("Формат"), root));
        resolution_ = new QComboBox(root);
        resolution_->addItem("HD · 1920×1080", QSize(1920,1080));
        resolution_->addItem("4K · 3840×2160", QSize(3840,2160));
        resolution_->addItem("8K · 7680×4320", QSize(7680,4320));
        fps_ = new QComboBox(root);
        for (int value : {24, 25, 30, 48, 50, 60})
            fps_->addItem(QStringLiteral("%1 fps").arg(value), value);
        duration_ = new QSpinBox(root);
        duration_->setRange(1, static_cast<int>(DAK_FRAMEFORGE_MAX_FRAMES));
        duration_->setSuffix(QStringLiteral(" frames"));
        duration_->setValue(project_.frames);
        format->addWidget(resolution_);
        format->addWidget(fps_);
        format->addWidget(duration_);
        format->addStretch();
        layout->addLayout(format);

        auto *body = new QHBoxLayout;
        auto *left = new QWidget(root);
        left->setFixedWidth(190);
        auto *leftLayout = new QVBoxLayout(left);
        leftLayout->addWidget(new QLabel(QStringLiteral("LAYERS"), left));
        layers_ = new QListWidget(left);
        leftLayout->addWidget(layers_, 1);
        auto *addLayer = makeButton(QStringLiteral("+ Слой"), left);
        auto *removeLayer = makeButton(QStringLiteral("Удалить слой"), left);
        leftLayout->addWidget(addLayer);
        leftLayout->addWidget(removeLayer);
        left->setStyleSheet("background:#151515;border:1px solid #414141;border-radius:9px");
        body->addWidget(left);

        auto *middle = new QWidget(root);
        auto *middleLayout = new QVBoxLayout(middle);
        middleLayout->setContentsMargins(0,0,0,0);
        canvas_ = new Canvas(middle);
        middleLayout->addWidget(canvas_, 1);
        timeline_ = new Timeline(middle);
        middleLayout->addWidget(timeline_);
        auto *transport = new QHBoxLayout;
        auto *play = makeButton(QStringLiteral("▶ / Ⅱ"), middle);
        auto *back = makeButton(QStringLiteral("◀"), middle);
        auto *forward = makeButton(QStringLiteral("▶"), middle);
        frameSlider_ = new QSlider(Qt::Horizontal, middle);
        frameLabel_ = new QLabel(middle);
        transport->addWidget(play);
        transport->addWidget(back);
        transport->addWidget(forward);
        transport->addWidget(frameSlider_, 1);
        transport->addWidget(frameLabel_);
        middleLayout->addLayout(transport);
        body->addWidget(middle, 1);

        auto *right = new QWidget(root);
        right->setFixedWidth(230);
        auto *rightLayout = new QVBoxLayout(right);
        rightLayout->addWidget(new QLabel(QStringLiteral("DRAWING"), right));
        colour_ = makeButton(QStringLiteral("Цвет кисти"), right);
        auto *eraserButton = makeButton(QStringLiteral("Ластик"), right);
        brush_ = new QSpinBox(right);
        brush_->setRange(1,256);
        brush_->setValue(brushSize_);
        brush_->setPrefix(QStringLiteral("Размер: "));
        onion_ = makeButton(QStringLiteral("Onion skin: ON"), right);
        onion_->setCheckable(true);
        onion_->setChecked(true);
        rightLayout->addWidget(colour_);
        rightLayout->addWidget(eraserButton);
        rightLayout->addWidget(brush_);
        rightLayout->addWidget(onion_);
        rightLayout->addSpacing(10);
        rightLayout->addWidget(new QLabel(QStringLiteral("TRANSFORM KEYFRAME"), right));
        x_ = numberField(-100000,100000,1,right);
        y_ = numberField(-100000,100000,1,right);
        rotation_ = numberField(-36000,36000,1,right);
        scaleX_ = numberField(0.01,100,0.05,right);
        scaleY_ = numberField(0.01,100,0.05,right);
        opacity_ = numberField(0,1,0.05,right);
        addField(rightLayout, "X", x_);
        addField(rightLayout, "Y", y_);
        addField(rightLayout, "Поворот", rotation_);
        addField(rightLayout, "Масштаб X", scaleX_);
        addField(rightLayout, "Масштаб Y", scaleY_);
        addField(rightLayout, "Opacity", opacity_);
        easing_ = new QComboBox(right);
        easing_->addItem("Linear", DAK_FRAMEFORGE_EASE_LINEAR);
        easing_->addItem("Smooth", DAK_FRAMEFORGE_EASE_SMOOTH);
        easing_->addItem("Hold / Step", DAK_FRAMEFORGE_EASE_STEP);
        rightLayout->addWidget(easing_);
        auto *key = makeButton(QStringLiteral("◆ Установить ключ"), right, true);
        rightLayout->addWidget(key);
        rightLayout->addStretch();
        right->setStyleSheet("background:#151515;border:1px solid #414141;border-radius:9px");
        body->addWidget(right);
        layout->addLayout(body,1);
        setCentralWidget(root);

        timer_ = new QTimer(this);
        connect(timer_, &QTimer::timeout, this, [this] {
            setFrame(frame_ + 1 >= project_.frames ? 0 : frame_ + 1);
        });
        connect(play, &QPushButton::clicked, this, [this] {
            playing_ = !playing_;
            if (playing_) timer_->start(std::max(1,1000/project_.fps));
            else timer_->stop();
        });
        connect(back, &QPushButton::clicked, this, [this] { setFrame(std::max(0,frame_-1)); });
        connect(forward, &QPushButton::clicked, this, [this] { setFrame(std::min(project_.frames-1,frame_+1)); });
        connect(frameSlider_, &QSlider::valueChanged, this, [this](int value) { setFrame(value); });
        timeline_->selectFrame = [this](int value) { setFrame(value); };
        canvas_->notice = [this](const QString &message) { statusBar()->showMessage(message,5000); };
        connect(layers_, &QListWidget::currentRowChanged, this, [this](int row) {
            activeLayer_ = row;
            canvas_->setLayer(row);
            loadProperties();
        });
        connect(addLayer, &QPushButton::clicked, this, [this] {
            if (project_.layers.size() >= static_cast<int>(DAK_FRAMEFORGE_MAX_TRACKS)) return;
            project_.layers.push_back(newLayer(QStringLiteral("Layer %1").arg(project_.layers.size()+1,2,10,QLatin1Char('0'))));
            refreshLayers();
            layers_->setCurrentRow(project_.layers.size()-1);
            refreshViews();
        });
        connect(removeLayer, &QPushButton::clicked, this, [this] {
            if (project_.layers.size() <= 1) return;
            project_.layers.removeAt(activeLayer_);
            activeLayer_ = std::clamp(activeLayer_,0,project_.layers.size()-1);
            refreshLayers();
            layers_->setCurrentRow(activeLayer_);
            refreshViews();
        });
        connect(key, &QPushButton::clicked, this, [this] { setKeyframe(); });
        connect(colour_, &QPushButton::clicked, this, [this] {
            const QColor selected = QColorDialog::getColor(brushColour_,this);
            if (selected.isValid()) { brushColour_ = selected; eraser_ = false; updateBrush(); }
        });
        connect(eraserButton, &QPushButton::clicked, this, [this] { eraser_ = true; updateBrush(); });
        connect(brush_, &QSpinBox::valueChanged, this, [this](int value) {
            brushSize_ = value; canvas_->setBrush(brushColour_,brushSize_,eraser_);
        });
        connect(onion_, &QPushButton::toggled, this, [this](bool enabled) {
            onion_->setText(enabled ? "Onion skin: ON" : "Onion skin: OFF");
            canvas_->setOnion(enabled);
        });
        connect(resolution_, &QComboBox::currentIndexChanged, this, [this](int index) {
            const QSize size = resolution_->itemData(index).toSize();
            bool artwork = false;
            for (const Layer &layer : project_.layers) artwork = artwork || !layer.cels.isEmpty();
            if (artwork && size != QSize(project_.width,project_.height)) {
                const QSignalBlocker blocker(resolution_);
                restoreResolutionChoice();
                QMessageBox::information(this,"FrameForge","Сначала экспортируйте рисунки или создайте новый проект: смена размера изменила бы существующие cels.");
                return;
            }
            project_.width = size.width(); project_.height = size.height();
            refreshViews();
        });
        connect(fps_, &QComboBox::currentIndexChanged, this, [this](int index) {
            project_.fps = fps_->itemData(index).toInt();
            if (playing_) timer_->start(std::max(1,1000/project_.fps));
        });
        connect(duration_, &QSpinBox::valueChanged, this, [this](int value) {
            int highest = -1;
            for (const Layer &layer : project_.layers) {
                if (!layer.keys.isEmpty()) highest = std::max(highest,static_cast<int>(layer.keys.last().frame));
                if (!layer.cels.isEmpty()) highest = std::max(highest,layer.cels.lastKey());
            }
            if (value <= highest) {
                const QSignalBlocker blocker(duration_);
                duration_->setValue(project_.frames);
                QMessageBox::information(this,"FrameForge","Нельзя обрезать кадры, уже содержащие рисунки или ключи.");
                return;
            }
            project_.frames = value;
            setFrame(std::min(frame_,value-1));
            refreshViews();
        });
        connect(newButton, &QPushButton::clicked, this, [this] { newProject(); });
        connect(openButton, &QPushButton::clicked, this, [this] { openProject(); });
        connect(saveButton, &QPushButton::clicked, this, [this] { saveProject(); });
        connect(pngButton, &QPushButton::clicked, this, [this] { exportPng(); });
        connect(mp4Button, &QPushButton::clicked, this, [this] { exportMp4(); });
        for (QDoubleSpinBox *field : {x_,y_,rotation_,scaleX_,scaleY_,opacity_})
            connect(field,&QDoubleSpinBox::editingFinished,this,[this] { updateExistingKey(); });
        refreshLayers();
        canvas_->setProject(&project_);
        setFrame(0);
        updateBrush();
    }

    static void addField(QVBoxLayout *layout, const QString &title, QDoubleSpinBox *field)
    {
        auto *row = new QHBoxLayout;
        auto *label = new QLabel(title,field->parentWidget());
        label->setMinimumWidth(88);
        row->addWidget(label);
        row->addWidget(field,1);
        layout->addLayout(row);
    }

    void updateBrush()
    {
        colour_->setText(eraser_ ? "Кисть: ластик" : "Цвет: " + brushColour_.name().toUpper());
        canvas_->setBrush(brushColour_,brushSize_,eraser_);
    }

    void refreshLayers()
    {
        const QSignalBlocker blocker(layers_);
        layers_->clear();
        for (const Layer &layer : project_.layers)
            layers_->addItem((layer.visible ? "◉  " : "○  ") + layer.name);
        if (activeLayer_ >= 0 && activeLayer_ < layers_->count()) layers_->setCurrentRow(activeLayer_);
        canvas_->setLayer(activeLayer_);
    }

    void refreshViews()
    {
        canvas_->setProject(&project_);
        timeline_->setProject(&project_);
        frameSlider_->setMaximum(std::max(0,project_.frames-1));
        frameSlider_->setValue(frame_);
        timeline_->setFrame(frame_);
        frameLabel_->setText(QStringLiteral("%1 / %2").arg(frame_).arg(project_.frames-1));
    }

    void setFrame(int value)
    {
        frame_ = std::clamp(value,0,std::max(0,project_.frames-1));
        const QSignalBlocker blocker(frameSlider_);
        frameSlider_->setMaximum(std::max(0,project_.frames-1));
        frameSlider_->setValue(frame_);
        frameLabel_->setText(QStringLiteral("%1 / %2").arg(frame_).arg(project_.frames-1));
        canvas_->setFrame(frame_);
        timeline_->setFrame(frame_);
        loadProperties();
    }

    void loadProperties()
    {
        if (activeLayer_ < 0 || activeLayer_ >= project_.layers.size()) return;
        DakFrameForgePose pose{};
        if (evaluate(project_.layers.at(activeLayer_),frame_,&pose) != DAK_FRAMEFORGE_OK) return;
        const QList<QDoubleSpinBox *> fields{x_,y_,rotation_,scaleX_,scaleY_,opacity_};
        for (QDoubleSpinBox *field : fields) field->blockSignals(true);
        x_->setValue(pose.x); y_->setValue(pose.y); rotation_->setValue(pose.rotation_degrees);
        scaleX_->setValue(pose.scale_x); scaleY_->setValue(pose.scale_y); opacity_->setValue(pose.opacity);
        for (QDoubleSpinBox *field : fields) field->blockSignals(false);
    }

    DakFrameForgeKeyframe currentKey(uint32_t easing) const
    {
        return {static_cast<uint64_t>(frame_),static_cast<float>(x_->value()),static_cast<float>(y_->value()),
                static_cast<float>(rotation_->value()),static_cast<float>(scaleX_->value()),
                static_cast<float>(scaleY_->value()),static_cast<float>(opacity_->value()),easing};
    }

    void setKeyframe()
    {
        if (activeLayer_ < 0 || activeLayer_ >= project_.layers.size()) return;
        Layer &layer = project_.layers[activeLayer_];
        const auto key = currentKey(static_cast<uint32_t>(easing_->currentData().toInt()));
        auto found = std::lower_bound(layer.keys.begin(),layer.keys.end(),key.frame,
            [](const DakFrameForgeKeyframe &item,uint64_t frame) { return item.frame < frame; });
        if (found != layer.keys.end() && found->frame == key.frame) *found = key;
        else {
            if (layer.keys.size() >= static_cast<int>(DAK_FRAMEFORGE_MAX_KEYFRAMES_PER_TRACK)) return;
            layer.keys.insert(found,key);
        }
        refreshViews();
        statusBar()->showMessage(QStringLiteral("Ключ установлен на кадре %1").arg(frame_),2000);
    }

    void updateExistingKey()
    {
        if (activeLayer_ < 0 || activeLayer_ >= project_.layers.size()) return;
        Layer &layer = project_.layers[activeLayer_];
        for (DakFrameForgeKeyframe &key : layer.keys) {
            if (key.frame == static_cast<uint64_t>(frame_)) {
                const uint32_t easing = key.easing;
                key = currentKey(easing);
                refreshViews();
                return;
            }
        }
    }

    void restoreResolutionChoice()
    {
        for (int i = 0; i < resolution_->count(); ++i) {
            if (resolution_->itemData(i).toSize() == QSize(project_.width,project_.height)) {
                resolution_->setCurrentIndex(i);
                return;
            }
        }
    }

    void newProject()
    {
        if (QMessageBox::question(this,"FrameForge","Создать новый проект? Несохранённые изменения будут потеряны?")
            != QMessageBox::Yes) return;
        project_ = Project{};
        project_.layers.push_back(newLayer("Layer 01"));
        frame_ = 0; activeLayer_ = 0;
        resolution_->setCurrentIndex(0);
        fps_->setCurrentIndex(0);
        duration_->setValue(project_.frames);
        refreshLayers(); refreshViews(); loadProperties();
    }

    void saveProject()
    {
        const QString path = QFileDialog::getSaveFileName(this,"Сохранить FrameForge",QString(),
            "FrameForge project (*.ffproj.json)");
        if (path.isEmpty()) return;
        QString error;
        if (!validateProject(project_,&error)) {
            QMessageBox::warning(this,"FrameForge",error);
            return;
        }
        const QByteArray bytes = QJsonDocument(projectToJson(project_)).toJson(QJsonDocument::Indented);
        if (bytes.size() > kProjectLimit) {
            QMessageBox::warning(this,"FrameForge","Проект превышает лимит 256 МиБ.");
            return;
        }
        QSaveFile file(path);
        if (!file.open(QIODevice::WriteOnly) || file.write(bytes) != bytes.size() || !file.commit()) {
            QMessageBox::critical(this,"FrameForge","Не удалось сохранить проект: " + file.errorString());
            return;
        }
        statusBar()->showMessage("Проект сохранён: " + path,3000);
    }

    void openProject()
    {
        const QString path = QFileDialog::getOpenFileName(this,"Открыть FrameForge",QString(),
            "FrameForge project (*.ffproj.json);;JSON (*.json)");
        if (path.isEmpty()) return;
        QFile file(path);
        if (!file.open(QIODevice::ReadOnly) || file.size() > kProjectLimit) {
            QMessageBox::warning(this,"FrameForge","Файл недоступен или превышает 256 МиБ.");
            return;
        }
        QJsonParseError parseError;
        const QJsonDocument json = QJsonDocument::fromJson(file.readAll(),&parseError);
        Project loaded;
        QString error;
        if (parseError.error != QJsonParseError::NoError || !json.isObject()
            || !projectFromJson(json.object(),&loaded,&error)) {
            QMessageBox::warning(this,"FrameForge",error.isEmpty() ? parseError.errorString() : error);
            return;
        }
        project_ = std::move(loaded);
        activeLayer_ = 0; frame_ = 0;
        restoreResolutionChoice();
        bool fpsFound = false;
        for (int i=0;i<fps_->count();++i) if (fps_->itemData(i).toInt()==project_.fps) { fps_->setCurrentIndex(i); fpsFound=true; break; }
        if (!fpsFound) { fps_->addItem(QStringLiteral("%1 fps · custom").arg(project_.fps),project_.fps); fps_->setCurrentIndex(fps_->count()-1); }
        duration_->setValue(project_.frames);
        refreshLayers(); refreshViews(); loadProperties();
    }

    void setBusy(bool busy, const QString &message)
    {
        statusBar()->showMessage(message);
        setEnabled(!busy);
    }

    void exportPng()
    {
        const QString folder = QFileDialog::getExistingDirectory(this,"PNG sequence");
        if (folder.isEmpty()) return;
        QString error;
        if (!validateProject(project_,&error)) { QMessageBox::warning(this,"FrameForge",error); return; }
        const Project snapshot = project_;
        setBusy(true,"Рендер PNG-последовательности…");
        auto *watcher = new QFutureWatcher<QString>(this);
        connect(watcher,&QFutureWatcher<QString>::finished,this,[this,watcher] {
            const QString result = watcher->result();
            watcher->deleteLater();
            setBusy(false,result.isEmpty() ? "PNG-последовательность готова." : result);
            if (!result.isEmpty()) QMessageBox::warning(this,"FrameForge",result);
        });
        watcher->setFuture(QtConcurrent::run([snapshot,folder] {
            for (int frame=0;frame<snapshot.frames;++frame) {
                const QString path = QDir(folder).filePath(QStringLiteral("frame_%1.png").arg(frame,6,10,QLatin1Char('0')));
                const QImage image = renderFrame(snapshot,frame);
                if (image.isNull() || !image.save(path,"PNG"))
                    return QStringLiteral("Не удалось сохранить кадр %1.").arg(frame);
            }
            return QString{};
        }));
    }

    void exportMp4()
    {
        const QString ffmpeg = QStandardPaths::findExecutable("ffmpeg");
        if (ffmpeg.isEmpty()) {
            QMessageBox::information(this,"FrameForge","FFmpeg не найден. Сначала экспортируйте PNG sequence или установите локальный FFmpeg.");
            return;
        }
        const QString output = QFileDialog::getSaveFileName(this,"Экспорт MP4",QString(),"MP4 video (*.mp4)");
        if (output.isEmpty()) return;
        QString error;
        if (!validateProject(project_,&error)) { QMessageBox::warning(this,"FrameForge",error); return; }
        const Project snapshot = project_;
        setBusy(true,"Рендер кадров и кодирование MP4…");
        auto *watcher = new QFutureWatcher<QString>(this);
        connect(watcher,&QFutureWatcher<QString>::finished,this,[this,watcher] {
            const QString result = watcher->result();
            watcher->deleteLater();
            setBusy(false,result.isEmpty() ? "MP4 экспортирован." : result);
            if (!result.isEmpty()) QMessageBox::warning(this,"FrameForge",result);
        });
        watcher->setFuture(QtConcurrent::run([snapshot,output,ffmpeg] {
            QTemporaryDir temporary(QDir(QDir::tempPath()).filePath("frameforge-XXXXXX"));
            if (!temporary.isValid()) return QStringLiteral("Не удалось создать временную папку.");
            for (int frame=0;frame<snapshot.frames;++frame) {
                const QString path = QDir(temporary.path()).filePath(QStringLiteral("frame_%1.png").arg(frame,6,10,QLatin1Char('0')));
                const QImage image = renderFrame(snapshot,frame);
                if (image.isNull() || !image.save(path,"PNG"))
                    return QStringLiteral("Ошибка рендера кадра %1.").arg(frame);
            }
            QProcess encoder;
            encoder.setProgram(ffmpeg);
            encoder.setArguments({
                "-hide_banner","-loglevel","error","-y",
                "-framerate",QString::number(snapshot.fps),
                "-start_number","0",
                "-i",QDir(temporary.path()).filePath("frame_%06d.png"),
                "-frames:v",QString::number(snapshot.frames),
                "-c:v","libx264","-preset","slow","-crf","15",
                "-pix_fmt","yuv420p","-movflags","+faststart",output
            });
            encoder.start();
            if (!encoder.waitForStarted(5000)) return "FFmpeg не запустился: " + encoder.errorString();
            if (!encoder.waitForFinished(-1)) {
                encoder.kill(); encoder.waitForFinished();
                return QStringLiteral("Ожидание FFmpeg было прервано.");
            }
            if (encoder.exitStatus()!=QProcess::NormalExit || encoder.exitCode()!=0)
                return QStringLiteral("FFmpeg: ") + QString::fromLocal8Bit(encoder.readAllStandardError()).trimmed();
            return QString{};
        }));
    }
};
} // namespace

int main(int argc,char **argv)
{
    QApplication application(argc,argv);
    QApplication::setOrganizationName("Ivan-VHS");
    QApplication::setApplicationName("FrameForge Studio");
    FrameForgeWindow window;
    window.show();
    return application.exec();
}
