#include "material_widgets.hpp"

#include <QApplication>
#include <QImage>
#include <QVBoxLayout>
#include <QWidget>

#include <cassert>
#include <cstdint>
#include <unordered_set>

namespace {

bool hasMaterialDetail(const QImage& image) {
    std::unordered_set<std::uint32_t> colours;
    for (int y = 0; y < image.height(); y += 2) {
        for (int x = 0; x < image.width(); x += 2) {
            colours.insert(image.pixel(x, y));
            if (colours.size() > 24) return true;
        }
    }
    return colours.size() > 8;
}

QImage renderWidget(QWidget& widget) {
    QImage image(widget.size(), QImage::Format_ARGB32_Premultiplied);
    image.fill(Qt::transparent);
    widget.render(&image);
    return image;
}

} // namespace

int main(int argc, char** argv) {
    QApplication application(argc, argv);

    const ventu::ui_materials::MaterialPalette materialPalette{
        QColor("#0A0809"), QColor("#200C0C"), QColor("#FFFFFF"),
        QColor("#D9C6C4"), QColor("#443D3E"), QColor("#E95D5B"),
        QColor("#FF8078"), QColor("#FFC4BE")
    };

    ventu::ui_materials::MaterialChassis chassis;
    chassis.setMaterialPalette(materialPalette);
    chassis.resize(640, 360);

    auto* layout = new QVBoxLayout(&chassis);
    layout->setContentsMargins(36, 30, 36, 30);

    ventu::ui_materials::MaterialGroupBox panel("SIGNAL / GENERATION");
    panel.setMaterialPalette(materialPalette);
    auto* panelLayout = new QVBoxLayout(&panel);

    ventu::ui_materials::MaterialButton button("RENDER SAMPLE PACK");
    button.setObjectName("primaryButton");
    button.setMaterialPalette(materialPalette);
    button.setMinimumHeight(48);

    ventu::ui_materials::MaterialToggle toggle("Enable saturation");
    toggle.setMaterialPalette(materialPalette);

    ventu::ui_materials::MaterialSlider slider(Qt::Horizontal);
    slider.setMaterialPalette(materialPalette);
    slider.setRange(0, 100);
    slider.setValue(42);

    panelLayout->addWidget(&toggle);
    panelLayout->addWidget(&slider);
    panelLayout->addWidget(&button);
    layout->addWidget(&panel);

    bool buttonActivated = false;
    QObject::connect(&button, &QPushButton::clicked, [&buttonActivated] {
        buttonActivated = true;
    });
    button.click();
    assert(buttonActivated);

    bool toggleChanged = false;
    QObject::connect(&toggle, &QCheckBox::toggled, [&toggleChanged](bool) {
        toggleChanged = true;
    });
    toggle.click();
    assert(toggleChanged);
    assert(toggle.isChecked());
    assert(slider.value() == 42);

    chassis.show();
    application.processEvents();
    assert(hasMaterialDetail(renderWidget(chassis)));
    assert(hasMaterialDetail(renderWidget(panel)));
    assert(hasMaterialDetail(renderWidget(button)));
    assert(hasMaterialDetail(renderWidget(slider)));
    assert(hasMaterialDetail(renderWidget(toggle)));

    return 0;
}
