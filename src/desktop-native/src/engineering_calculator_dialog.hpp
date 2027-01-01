#pragma once

#include "calculator_engine.hpp"

#include <QDialog>

class QButtonGroup;
class QLabel;
class QLineEdit;
class QListWidget;
class QStackedWidget;

class EngineeringCalculatorDialog final : public QDialog {
public:
    explicit EngineeringCalculatorDialog(QWidget *parent = nullptr);

private:
    void buildUi();
    QWidget *buildStandardPage();
    QWidget *buildScientificPage();
    QWidget *buildProgrammerPage();
    QWidget *buildConverterPage();
    QWidget *buildElectricalPage();
    QWidget *buildStatisticsPage();

    void setMode(int index);
    void appendExpression(const QString &token);
    void clearExpression();
    void removeLastCharacter();
    void toggleSign();
    void evaluateExpression();
    void appendHistory(const QString &expression, const QString &result);
    void updateAngleBadge();

    QLineEdit *expression_ = nullptr;
    QLabel *result_ = nullptr;
    QLabel *status_ = nullptr;
    QLabel *angleBadge_ = nullptr;
    QListWidget *history_ = nullptr;
    QStackedWidget *pages_ = nullptr;
    QButtonGroup *navigation_ = nullptr;

    dak::calculator::AngleUnit angleUnit_ = dak::calculator::AngleUnit::Degrees;
    double previousAnswer_ = 0.0;
    double memory_ = 0.0;
};
