#pragma once

#include <QCheckBox>
#include <QColor>
#include <QGroupBox>
#include <QPushButton>
#include <QSlider>
#include <QWidget>

class QPaintEvent;

namespace ventu::ui_materials {

struct MaterialPalette {
    QColor page{"#0A0809"};
    QColor panel{"#200C0C"};
    QColor text{"#FFFFFF"};
    QColor muted{"#D9C6C4"};
    QColor edge{"#443D3E"};
    QColor accent{"#E95D5B"};
    QColor accentHover{"#FF8078"};
    QColor focus{"#FFC4BE"};
};

class MaterialSurface {
public:
    virtual ~MaterialSurface() = default;
    virtual void setMaterialPalette(const MaterialPalette& palette) = 0;
};

class MaterialChassis final : public QWidget, public MaterialSurface {
public:
    explicit MaterialChassis(QWidget* parent = nullptr);
    void setMaterialPalette(const MaterialPalette& palette) override;

protected:
    void paintEvent(QPaintEvent* event) override;

private:
    MaterialPalette palette_;
};

class MaterialGroupBox final : public QGroupBox, public MaterialSurface {
public:
    explicit MaterialGroupBox(const QString& title, QWidget* parent = nullptr);
    void setMaterialPalette(const MaterialPalette& palette) override;

protected:
    void paintEvent(QPaintEvent* event) override;

private:
    MaterialPalette palette_;
};

class MaterialButton final : public QPushButton, public MaterialSurface {
public:
    explicit MaterialButton(const QString& text, QWidget* parent = nullptr);
    void setMaterialPalette(const MaterialPalette& palette) override;

protected:
    void paintEvent(QPaintEvent* event) override;

private:
    MaterialPalette palette_;
};

class MaterialSlider final : public QSlider, public MaterialSurface {
public:
    explicit MaterialSlider(Qt::Orientation orientation, QWidget* parent = nullptr);
    void setMaterialPalette(const MaterialPalette& palette) override;

protected:
    void paintEvent(QPaintEvent* event) override;

private:
    MaterialPalette palette_;
};

class MaterialToggle final : public QCheckBox, public MaterialSurface {
public:
    explicit MaterialToggle(const QString& text, QWidget* parent = nullptr);
    void setMaterialPalette(const MaterialPalette& palette) override;

protected:
    void paintEvent(QPaintEvent* event) override;

private:
    MaterialPalette palette_;
};

} // namespace ventu::ui_materials
