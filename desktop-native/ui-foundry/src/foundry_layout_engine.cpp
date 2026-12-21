#include "foundry_layout_engine.hpp"

#include "dak/ui_foundry_layout.h"

#include <QMetaType>

#include <array>
#include <cmath>
#include <limits>

namespace {

bool readNumber(const QVariantMap &source, const QString &key, float fallback,
                float *output, QString *error)
{
    if (!source.contains(key)) {
        *output = fallback;
        return true;
    }
    bool converted = false;
    const double value = source.value(key).toDouble(&converted);
    if (!converted || !std::isfinite(value) ||
        std::abs(value) > static_cast<double>(std::numeric_limits<float>::max())) {
        *error = QStringLiteral("'%1' must be a finite number representable as float.").arg(key);
        return false;
    }
    *output = static_cast<float>(value);
    return true;
}

bool readUnsigned(const QVariantMap &source, const QString &key, uint32_t fallback,
                  uint32_t *output, QString *error)
{
    if (!source.contains(key)) {
        *output = fallback;
        return true;
    }
    bool converted = false;
    const qlonglong value = source.value(key).toLongLong(&converted);
    if (!converted || value < 0 || value > static_cast<qlonglong>(UINT32_MAX)) {
        *error = QStringLiteral("'%1' must be a non-negative 32-bit integer.").arg(key);
        return false;
    }
    *output = static_cast<uint32_t>(value);
    return true;
}

bool readFlow(const QString &value, dak_ui_flow *output)
{
    if (value == QStringLiteral("stack")) *output = DAK_UI_FLOW_STACK;
    else if (value == QStringLiteral("row")) *output = DAK_UI_FLOW_ROW;
    else if (value == QStringLiteral("column")) *output = DAK_UI_FLOW_COLUMN;
    else if (value == QStringLiteral("grid")) *output = DAK_UI_FLOW_GRID;
    else return false;
    return true;
}

bool readAlign(const QString &value, dak_ui_align *output)
{
    if (value == QStringLiteral("stretch")) *output = DAK_UI_ALIGN_STRETCH;
    else if (value == QStringLiteral("start")) *output = DAK_UI_ALIGN_START;
    else if (value == QStringLiteral("center")) *output = DAK_UI_ALIGN_CENTER;
    else if (value == QStringLiteral("end")) *output = DAK_UI_ALIGN_END;
    else return false;
    return true;
}

bool readJustify(const QString &value, dak_ui_justify *output)
{
    if (value == QStringLiteral("start")) *output = DAK_UI_JUSTIFY_START;
    else if (value == QStringLiteral("center")) *output = DAK_UI_JUSTIFY_CENTER;
    else if (value == QStringLiteral("end")) *output = DAK_UI_JUSTIFY_END;
    else if (value == QStringLiteral("space-between")) *output = DAK_UI_JUSTIFY_SPACE_BETWEEN;
    else return false;
    return true;
}

bool populateNode(const QVariantMap &source, uint32_t index, dak_ui_node *node, QString *error)
{
    *node = {};
    node->parent_index = index == 0u ? DAK_UI_NO_PARENT : 0u;
    node->flow = DAK_UI_FLOW_STACK;
    node->align = DAK_UI_ALIGN_STRETCH;
    node->justify = DAK_UI_JUSTIFY_START;
    node->shrink = 1.0f;

    if (source.contains(QStringLiteral("parent"))) {
        bool converted = false;
        const qlonglong parent = source.value(QStringLiteral("parent")).toLongLong(&converted);
        if (!converted || parent < -1 ||
            (parent >= 0 && parent >= static_cast<qlonglong>(index))) {
            *error = QStringLiteral("Node %1 has an invalid pre-order parent index.").arg(QString::number(index));
            return false;
        }
        node->parent_index = parent < 0 ? DAK_UI_NO_PARENT : static_cast<uint32_t>(parent);
    }

    const QString flow = source.value(QStringLiteral("flow"), QStringLiteral("stack")).toString().trimmed().toLower();
    const QString align = source.value(QStringLiteral("align"), QStringLiteral("stretch")).toString().trimmed().toLower();
    const QString justify = source.value(QStringLiteral("justify"), QStringLiteral("start")).toString().trimmed().toLower();
    if (!readFlow(flow, &node->flow)) {
        *error = QStringLiteral("Node %1 has an unknown flow '%2'.").arg(QString::number(index), flow);
        return false;
    }
    if (!readAlign(align, &node->align)) {
        *error = QStringLiteral("Node %1 has an unknown alignment '%2'.").arg(QString::number(index), align);
        return false;
    }
    if (!readJustify(justify, &node->justify)) {
        *error = QStringLiteral("Node %1 has an unknown justification '%2'.").arg(QString::number(index), justify);
        return false;
    }

    uint32_t columns = 0u;
    if (!readUnsigned(source, QStringLiteral("columns"), 0u, &columns, error) || columns > UINT8_MAX) {
        if (error->isEmpty()) *error = QStringLiteral("Node %1 grid column count exceeds 255.").arg(QString::number(index));
        return false;
    }
    node->grid_columns = static_cast<uint8_t>(columns);

    struct NumberField { const char *name; float *value; float fallback; };
    NumberField fields[] = {
        {"width", &node->preferred_width, 0.0f},
        {"height", &node->preferred_height, 0.0f},
        {"intrinsicWidth", &node->intrinsic_width, 0.0f},
        {"intrinsicHeight", &node->intrinsic_height, 0.0f},
        {"minWidth", &node->min_width, 0.0f},
        {"minHeight", &node->min_height, 0.0f},
        {"maxWidth", &node->max_width, 0.0f},
        {"maxHeight", &node->max_height, 0.0f},
        {"grow", &node->grow, 0.0f},
        {"shrink", &node->shrink, 1.0f},
        {"gap", &node->gap, 0.0f},
        {"paddingTop", &node->padding_top, 0.0f},
        {"paddingRight", &node->padding_right, 0.0f},
        {"paddingBottom", &node->padding_bottom, 0.0f},
        {"paddingLeft", &node->padding_left, 0.0f},
        {"offsetX", &node->offset_x, 0.0f},
        {"offsetY", &node->offset_y, 0.0f},
        {"aspectRatio", &node->aspect_ratio, 0.0f}
    };
    for (const NumberField &field : fields) {
        if (!readNumber(source, QString::fromLatin1(field.name), field.fallback, field.value, error)) {
            *error = QStringLiteral("Node %1: %2").arg(QString::number(index), *error);
            return false;
        }
    }
    return true;
}

} // namespace

FoundryLayoutEngine::FoundryLayoutEngine(QObject *parent)
    : QObject(parent)
{
}

QString FoundryLayoutEngine::lastError() const
{
    return lastError_;
}

void FoundryLayoutEngine::setError(const QString &message)
{
    if (lastError_ == message) return;
    lastError_ = message;
    emit lastErrorChanged();
}

QVariantList FoundryLayoutEngine::solve(const QVariantList &sourceNodes, double width,
                                        double height, double scale, const QVariantMap &safeArea)
{
    if (sourceNodes.isEmpty() ||
        sourceNodes.size() > static_cast<qsizetype>(DAK_UI_FOUNDRY_MAX_NODES)) {
        setError(QStringLiteral("Scene must contain between 1 and %1 nodes.")
                     .arg(static_cast<qulonglong>(DAK_UI_FOUNDRY_MAX_NODES)));
        return {};
    }
    if (!std::isfinite(width) || !std::isfinite(height) || !std::isfinite(scale) ||
        std::abs(width) > static_cast<double>(std::numeric_limits<float>::max()) ||
        std::abs(height) > static_cast<double>(std::numeric_limits<float>::max()) ||
        std::abs(scale) > static_cast<double>(std::numeric_limits<float>::max())) {
        setError(QStringLiteral("Viewport values must be finite and representable as float."));
        return {};
    }

    std::array<dak_ui_node, DAK_UI_FOUNDRY_MAX_NODES> nodes{};
    std::array<dak_ui_layout_result, DAK_UI_FOUNDRY_MAX_NODES> results{};
    for (qsizetype i = 0; i < sourceNodes.size(); ++i) {
        const QVariant value = sourceNodes.at(i);
        const QVariantMap map = value.toMap();
        if (map.isEmpty() && value.metaType().id() != QMetaType::QVariantMap) {
            setError(QStringLiteral("Node %1 must be an object/map.").arg(QString::number(i)));
            return {};
        }
        QString error;
        if (!populateNode(map, static_cast<uint32_t>(i), &nodes[static_cast<size_t>(i)], &error)) {
            setError(error);
            return {};
        }
    }

    dak_ui_viewport viewport{};
    viewport.width = static_cast<float>(width);
    viewport.height = static_cast<float>(height);
    viewport.scale = static_cast<float>(scale);
    QString error;
    struct SafeField { const char *name; float *value; };
    SafeField safeFields[] = {
        {"left", &viewport.safe_left},
        {"top", &viewport.safe_top},
        {"right", &viewport.safe_right},
        {"bottom", &viewport.safe_bottom}
    };
    for (const SafeField &field : safeFields) {
        if (!readNumber(safeArea, QString::fromLatin1(field.name), 0.0f, field.value, &error)) {
            setError(error);
            return {};
        }
    }

    const dak_ui_error status = dak_ui_foundry_layout(
        nodes.data(), static_cast<uint32_t>(sourceNodes.size()), &viewport,
        results.data(), DAK_UI_FOUNDRY_MAX_NODES);
    if (status != DAK_UI_OK) {
        setError(QString::fromLatin1(dak_ui_foundry_error_string(status)));
        return {};
    }

    QVariantList output;
    output.reserve(sourceNodes.size());
    for (qsizetype i = 0; i < sourceNodes.size(); ++i) {
        const dak_ui_layout_result &result = results[static_cast<size_t>(i)];
        QVariantMap rect;
        rect.insert(QStringLiteral("x"), result.x);
        rect.insert(QStringLiteral("y"), result.y);
        rect.insert(QStringLiteral("width"), result.width);
        rect.insert(QStringLiteral("height"), result.height);
        rect.insert(QStringLiteral("pixelX"), result.pixel_x);
        rect.insert(QStringLiteral("pixelY"), result.pixel_y);
        rect.insert(QStringLiteral("pixelWidth"), result.pixel_width);
        rect.insert(QStringLiteral("pixelHeight"), result.pixel_height);
        output.append(rect);
    }
    setError(QString());
    return output;
}
