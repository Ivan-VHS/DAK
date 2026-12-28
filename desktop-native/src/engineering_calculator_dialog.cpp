#include "engineering_calculator_dialog.hpp"

#include <QAction>
#include <QActionGroup>
#include <QAbstractSpinBox>
#include <QAbstractButton>
#include <QButtonGroup>
#include <QClipboard>
#include <QComboBox>
#include <QDateTime>
#include <QDoubleSpinBox>
#include <QFormLayout>
#include <QFrame>
#include <QGridLayout>
#include <QHBoxLayout>
#include <QKeySequence>
#include <QLabel>
#include <QLineEdit>
#include <QListWidget>
#include <QListWidgetItem>
#include <QMenu>
#include <QMenuBar>
#include <QMessageBox>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QShortcut>
#include <QSizePolicy>
#include <QStackedWidget>
#include <QStringList>
#include <QRegularExpression>
#include <QSignalBlocker>
#include <QVBoxLayout>
#include <QWidget>
#include <QApplication>

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <limits>
#include <numeric>
#include <vector>

namespace {

constexpr double kMaximumInput = 1.0e15;

QFrame *makeCard(QWidget *parent, const QString &objectName)
{
    auto *card = new QFrame(parent);
    card->setObjectName(objectName);
    card->setFrameShape(QFrame::NoFrame);
    return card;
}

QLabel *makeEyebrow(const QString &text, QWidget *parent)
{
    auto *label = new QLabel(text, parent);
    label->setObjectName(QStringLiteral("eyebrow"));
    return label;
}

QPushButton *makeFlatButton(const QString &text, const QString &objectName, QWidget *parent)
{
    auto *button = new QPushButton(text, parent);
    button->setObjectName(objectName);
    button->setCursor(Qt::PointingHandCursor);
    button->setMinimumHeight(38);
    return button;
}

QString formattedNumber(double value)
{
    if (std::abs(value) < 1.0e-14) value = 0.0;
    return QString::number(value, 'g', 13);
}

QStringList unitsForCategory(const QString &category)
{
    if (category == QStringLiteral("Длина"))
        return {QStringLiteral("м"), QStringLiteral("км"), QStringLiteral("см"),
                QStringLiteral("мм"), QStringLiteral("мкм"), QStringLiteral("дюйм"),
                QStringLiteral("фут"), QStringLiteral("миля")};
    if (category == QStringLiteral("Масса"))
        return {QStringLiteral("кг"), QStringLiteral("г"), QStringLiteral("мг"),
                QStringLiteral("т"), QStringLiteral("фунт"), QStringLiteral("унция")};
    if (category == QStringLiteral("Площадь"))
        return {QStringLiteral("м²"), QStringLiteral("км²"), QStringLiteral("см²"),
                QStringLiteral("га"), QStringLiteral("фут²"), QStringLiteral("акр")};
    if (category == QStringLiteral("Объём"))
        return {QStringLiteral("м³"), QStringLiteral("л"), QStringLiteral("мл"),
                QStringLiteral("см³"), QStringLiteral("галлон US"), QStringLiteral("фут³")};
    if (category == QStringLiteral("Время"))
        return {QStringLiteral("с"), QStringLiteral("мс"), QStringLiteral("мин"),
                QStringLiteral("ч"), QStringLiteral("сутки"), QStringLiteral("неделя")};
    if (category == QStringLiteral("Скорость"))
        return {QStringLiteral("м/с"), QStringLiteral("км/ч"), QStringLiteral("миль/ч"),
                QStringLiteral("узел")};
    if (category == QStringLiteral("Давление"))
        return {QStringLiteral("Па"), QStringLiteral("кПа"), QStringLiteral("МПа"),
                QStringLiteral("бар"), QStringLiteral("атм"), QStringLiteral("psi")};
    if (category == QStringLiteral("Энергия"))
        return {QStringLiteral("Дж"), QStringLiteral("кДж"), QStringLiteral("Вт·ч"),
                QStringLiteral("кВт·ч"), QStringLiteral("кал"), QStringLiteral("ккал")};
    if (category == QStringLiteral("Данные"))
        return {QStringLiteral("Б"), QStringLiteral("кБ"), QStringLiteral("МБ"),
                QStringLiteral("ГБ"), QStringLiteral("КиБ"), QStringLiteral("МиБ"),
                QStringLiteral("ГиБ")};
    return {QStringLiteral("°C"), QStringLiteral("°F"), QStringLiteral("K")};
}

double unitFactor(const QString &category, const QString &unit)
{
    if (category == QStringLiteral("Длина")) {
        if (unit == QStringLiteral("км")) return 1000.0;
        if (unit == QStringLiteral("см")) return 0.01;
        if (unit == QStringLiteral("мм")) return 0.001;
        if (unit == QStringLiteral("мкм")) return 1.0e-6;
        if (unit == QStringLiteral("дюйм")) return 0.0254;
        if (unit == QStringLiteral("фут")) return 0.3048;
        if (unit == QStringLiteral("миля")) return 1609.344;
    } else if (category == QStringLiteral("Масса")) {
        if (unit == QStringLiteral("г")) return 0.001;
        if (unit == QStringLiteral("мг")) return 1.0e-6;
        if (unit == QStringLiteral("т")) return 1000.0;
        if (unit == QStringLiteral("фунт")) return 0.45359237;
        if (unit == QStringLiteral("унция")) return 0.028349523125;
    } else if (category == QStringLiteral("Площадь")) {
        if (unit == QStringLiteral("км²")) return 1.0e6;
        if (unit == QStringLiteral("см²")) return 1.0e-4;
        if (unit == QStringLiteral("га")) return 10000.0;
        if (unit == QStringLiteral("фут²")) return 0.09290304;
        if (unit == QStringLiteral("акр")) return 4046.8564224;
    } else if (category == QStringLiteral("Объём")) {
        if (unit == QStringLiteral("л")) return 0.001;
        if (unit == QStringLiteral("мл") || unit == QStringLiteral("см³")) return 1.0e-6;
        if (unit == QStringLiteral("галлон US")) return 0.003785411784;
        if (unit == QStringLiteral("фут³")) return 0.028316846592;
    } else if (category == QStringLiteral("Время")) {
        if (unit == QStringLiteral("мс")) return 0.001;
        if (unit == QStringLiteral("мин")) return 60.0;
        if (unit == QStringLiteral("ч")) return 3600.0;
        if (unit == QStringLiteral("сутки")) return 86400.0;
        if (unit == QStringLiteral("неделя")) return 604800.0;
    } else if (category == QStringLiteral("Скорость")) {
        if (unit == QStringLiteral("км/ч")) return 1.0 / 3.6;
        if (unit == QStringLiteral("миль/ч")) return 0.44704;
        if (unit == QStringLiteral("узел")) return 0.514444444444;
    } else if (category == QStringLiteral("Давление")) {
        if (unit == QStringLiteral("кПа")) return 1000.0;
        if (unit == QStringLiteral("МПа")) return 1.0e6;
        if (unit == QStringLiteral("бар")) return 100000.0;
        if (unit == QStringLiteral("атм")) return 101325.0;
        if (unit == QStringLiteral("psi")) return 6894.757293168;
    } else if (category == QStringLiteral("Энергия")) {
        if (unit == QStringLiteral("кДж")) return 1000.0;
        if (unit == QStringLiteral("Вт·ч")) return 3600.0;
        if (unit == QStringLiteral("кВт·ч")) return 3.6e6;
        if (unit == QStringLiteral("кал")) return 4.184;
        if (unit == QStringLiteral("ккал")) return 4184.0;
    } else if (category == QStringLiteral("Данные")) {
        if (unit == QStringLiteral("кБ")) return 1000.0;
        if (unit == QStringLiteral("МБ")) return 1.0e6;
        if (unit == QStringLiteral("ГБ")) return 1.0e9;
        if (unit == QStringLiteral("КиБ")) return 1024.0;
        if (unit == QStringLiteral("МиБ")) return 1048576.0;
        if (unit == QStringLiteral("ГиБ")) return 1073741824.0;
    }
    return 1.0;
}

double convertTemperature(double value, const QString &from, const QString &to)
{
    double kelvin = value;
    if (from == QStringLiteral("°C")) kelvin = value + 273.15;
    else if (from == QStringLiteral("°F")) kelvin = (value - 32.0) * (5.0 / 9.0) + 273.15;

    if (to == QStringLiteral("°C")) return kelvin - 273.15;
    if (to == QStringLiteral("°F")) return (kelvin - 273.15) * (9.0 / 5.0) + 32.0;
    return kelvin;
}

QDoubleSpinBox *makeNumberField(QWidget *parent, const QString &suffix = {})
{
    auto *field = new QDoubleSpinBox(parent);
    field->setRange(-kMaximumInput, kMaximumInput);
    field->setDecimals(8);
    field->setButtonSymbols(QAbstractSpinBox::NoButtons);
    field->setKeyboardTracking(false);
    field->setSuffix(suffix);
    field->setMinimumHeight(44);
    return field;
}

QString binaryString(quint64 value, int width)
{
    QString result;
    result.reserve(width + width / 4);
    for (int bit = width - 1; bit >= 0; --bit) {
        result.append((value & (quint64(1) << bit)) != 0 ? QLatin1Char('1') : QLatin1Char('0'));
        if (bit > 0 && bit % 4 == 0) result.append(QLatin1Char(' '));
    }
    return result;
}

} // namespace

EngineeringCalculatorDialog::EngineeringCalculatorDialog(QWidget *parent)
    : QDialog(parent)
{
    setWindowTitle(QStringLiteral("Duck · Engineering Calculator"));
    setAttribute(Qt::WA_DeleteOnClose);
    setWindowFlag(Qt::Window, true);
    setMinimumSize(980, 680);
    resize(1440, 900);
    buildUi();
}

void EngineeringCalculatorDialog::buildUi()
{
    setStyleSheet(QStringLiteral(
        "QDialog{background:#080909;color:#F7F7F5;}"
        "QFrame#headerCard,QFrame#displayCard,QFrame#sidebarCard,QFrame#historyCard,QFrame#workCard{"
        "background:#111313;border:1px solid #292D2C;border-radius:16px;}"
        "QFrame#displayCard{background:#0D0F0F;border:1px solid #363B38;}"
        "QLabel{color:#F7F7F5;}"
        "QLabel#eyebrow{color:#A8AEAA;font-size:10px;font-weight:800;letter-spacing:2px;}"
        "QLabel#heroTitle{font-size:22px;font-weight:900;letter-spacing:1px;}"
        "QLabel#heroSubtitle{color:#929A95;font-size:11px;}"
        "QLabel#resultValue{color:#FFE600;font-size:38px;font-weight:900;}"
        "QLabel#statusLabel{color:#8F9992;font-size:11px;}"
        "QLabel#angleBadge{background:#3A3200;color:#FFE600;border:1px solid #6A5E00;"
        "border-radius:9px;padding:7px 12px;font-weight:900;}"
        "QPushButton{background:#1A1E1C;color:#F7F7F5;border:1px solid #303633;"
        "border-radius:10px;padding:9px 13px;font-weight:750;}"
        "QPushButton:hover{background:#252A27;border-color:#606B64;}"
        "QPushButton:pressed{background:#343B36;}"
        "QPushButton#primaryKey{background:#FFE600;color:#080909;border:0;font-weight:950;}"
        "QPushButton#primaryKey:hover{background:#FFF06A;}"
        "QPushButton#operatorKey{background:#252A27;color:#FFE600;border-color:#4B514D;}"
        "QPushButton#utilityKey{background:#292D2A;color:#D8DDD9;}"
        "QPushButton#navButton{background:transparent;text-align:left;border:1px solid transparent;"
        "padding:12px 14px;color:#B5BDB7;}"
        "QPushButton#navButton:checked{background:#292B1D;color:#FFE600;border:1px solid #625A13;}"
        "QPushButton#smallAction{background:#171B19;border-radius:8px;padding:7px 10px;}"
        "QLineEdit,QComboBox,QDoubleSpinBox,QPlainTextEdit{background:#0A0C0B;color:#F7F7F5;"
        "border:1px solid #343A36;border-radius:9px;padding:10px;selection-background-color:#6A6200;}"
        "QLineEdit:focus,QComboBox:focus,QDoubleSpinBox:focus,QPlainTextEdit:focus{border:1px solid #FFE600;}"
        "QLineEdit#expressionInput{background:transparent;border:0;color:#F7F7F5;"
        "font-size:25px;font-weight:700;padding:3px;}"
        "QListWidget{background:#0A0C0B;border:1px solid #292F2B;border-radius:10px;"
        "padding:5px;outline:0;}"
        "QListWidget::item{padding:10px;border-bottom:1px solid #202522;color:#D6DBD7;}"
        "QListWidget::item:selected{background:#292B1D;color:#FFE600;}"
        "QMenuBar{background:#0B0D0C;color:#DDE1DE;padding:3px;}"
        "QMenuBar::item:selected,QMenu::item:selected{background:#2B2E1E;color:#FFE600;}"
        "QMenu{background:#151917;color:#F7F7F5;border:1px solid #39413B;}"
        "QMenu::item{padding:7px 24px;}"
        "QToolTip{background:#151917;color:#F7F7F5;border:1px solid #FFE600;}"
    ));

    auto *root = new QVBoxLayout(this);
    root->setContentsMargins(18, 16, 18, 18);
    root->setSpacing(12);

    auto *menuBar = new QMenuBar(this);
    QMenu *fileMenu = menuBar->addMenu(QStringLiteral("Файл"));
    QAction *closeAction = fileMenu->addAction(QStringLiteral("Закрыть"));
    closeAction->setShortcut(QKeySequence(QStringLiteral("Ctrl+Q")));
    connect(closeAction, &QAction::triggered, this, &QDialog::close);

    QMenu *editMenu = menuBar->addMenu(QStringLiteral("Правка"));
    QAction *clearAction = editMenu->addAction(QStringLiteral("Очистить выражение"));
    clearAction->setShortcut(QKeySequence(QStringLiteral("Ctrl+L")));
    connect(clearAction, &QAction::triggered, this, [this] { clearExpression(); });
    QAction *deleteAction = editMenu->addAction(QStringLiteral("Удалить символ"));
    deleteAction->setShortcut(QKeySequence(QStringLiteral("Backspace")));
    connect(deleteAction, &QAction::triggered, this, [this] { removeLastCharacter(); });
    QAction *copyAction = editMenu->addAction(QStringLiteral("Копировать результат"));
    copyAction->setShortcut(QKeySequence(QStringLiteral("Ctrl+Shift+C")));
    connect(copyAction, &QAction::triggered, this, [this] {
        QApplication::clipboard()->setText(result_->text());
        status_->setText(QStringLiteral("Результат скопирован."));
    });

    QMenu *modeMenu = menuBar->addMenu(QStringLiteral("Режим"));
    const QStringList modeNames = {
        QStringLiteral("Обычный"), QStringLiteral("Научный"), QStringLiteral("Программист"),
        QStringLiteral("Конвертер"), QStringLiteral("Электротехника"), QStringLiteral("Статистика")
    };
    for (int index = 0; index < modeNames.size(); ++index) {
        QAction *action = modeMenu->addAction(modeNames.at(index));
        action->setShortcut(QKeySequence(QStringLiteral("Ctrl+%1").arg(index + 1)));
        connect(action, &QAction::triggered, this, [this, index] { setMode(index); });
    }

    QMenu *angleMenu = menuBar->addMenu(QStringLiteral("Углы"));
    auto *angleGroup = new QActionGroup(this);
    angleGroup->setExclusive(true);
    QAction *degreesAction = angleMenu->addAction(QStringLiteral("Градусы"));
    degreesAction->setCheckable(true);
    degreesAction->setChecked(true);
    degreesAction->setShortcut(QKeySequence(QStringLiteral("Ctrl+D")));
    QAction *radiansAction = angleMenu->addAction(QStringLiteral("Радианы"));
    radiansAction->setCheckable(true);
    radiansAction->setShortcut(QKeySequence(QStringLiteral("Ctrl+R")));
    angleGroup->addAction(degreesAction);
    angleGroup->addAction(radiansAction);
    connect(degreesAction, &QAction::triggered, this, [this] {
        angleUnit_ = dak::calculator::AngleUnit::Degrees;
        updateAngleBadge();
    });
    connect(radiansAction, &QAction::triggered, this, [this] {
        angleUnit_ = dak::calculator::AngleUnit::Radians;
        updateAngleBadge();
    });

    QMenu *helpMenu = menuBar->addMenu(QStringLiteral("Справка"));
    QAction *shortcutsAction = helpMenu->addAction(QStringLiteral("Горячие клавиши"));
    connect(shortcutsAction, &QAction::triggered, this, [this] {
        QMessageBox::information(this, QStringLiteral("Горячие клавиши"),
            QStringLiteral("Enter — вычислить\nEsc — очистить\nBackspace — удалить символ\n"
                           "Ctrl+1…6 — переключить режим\nCtrl+D — градусы\nCtrl+R — радианы\n"
                           "Ctrl+L — очистить выражение\nCtrl+Shift+C — копировать результат"));
    });
    QAction *aboutAction = helpMenu->addAction(QStringLiteral("О калькуляторе"));
    connect(aboutAction, &QAction::triggered, this, [this] {
        QMessageBox::about(this, QStringLiteral("Duck Engineering Calculator"),
            QStringLiteral("Нативный инженерный калькулятор Duck OS.\n"
                           "Локальный безопасный парсер выражений, научные функции, "
                           "системы счисления, преобразование величин и электротехнические расчёты.\n\n"
                           "Вычисления выполняются локально; произвольный код не исполняется."));
    });
    root->addWidget(menuBar);

    auto *header = makeCard(this, QStringLiteral("headerCard"));
    auto *headerLayout = new QHBoxLayout(header);
    headerLayout->setContentsMargins(18, 13, 18, 13);
    headerLayout->setSpacing(14);
    auto *brand = new QLabel(QStringLiteral("DUCK"), header);
    brand->setStyleSheet(QStringLiteral("font-size:24px;font-weight:1000;letter-spacing:3px;color:#FFE600;"));
    brand->setMinimumWidth(82);
    auto *titleBox = new QVBoxLayout;
    auto *title = new QLabel(QStringLiteral("ENGINEERING CALCULATOR"), header);
    title->setObjectName(QStringLiteral("heroTitle"));
    auto *subtitle = new QLabel(QStringLiteral("PRECISION WORKSPACE  /  LOCAL COMPUTATION ENGINE"), header);
    subtitle->setObjectName(QStringLiteral("heroSubtitle"));
    titleBox->addWidget(title);
    titleBox->addWidget(subtitle);
    headerLayout->addWidget(brand);
    auto *separator = new QFrame(header);
    separator->setFrameShape(QFrame::VLine);
    separator->setStyleSheet(QStringLiteral("color:#303632;"));
    headerLayout->addWidget(separator);
    headerLayout->addLayout(titleBox, 1);
    angleBadge_ = new QLabel(header);
    angleBadge_->setObjectName(QStringLiteral("angleBadge"));
    updateAngleBadge();
    headerLayout->addWidget(angleBadge_);
    root->addWidget(header);

    auto *displayCard = makeCard(this, QStringLiteral("displayCard"));
    auto *displayLayout = new QVBoxLayout(displayCard);
    displayLayout->setContentsMargins(20, 15, 20, 15);
    displayLayout->setSpacing(4);
    auto *displayTop = new QHBoxLayout;
    displayTop->addWidget(makeEyebrow(QStringLiteral("EXPRESSION / INPUT"), displayCard));
    displayTop->addStretch();
    auto *resultEyebrow = makeEyebrow(QStringLiteral("RESULT"), displayCard);
    displayTop->addWidget(resultEyebrow);
    displayLayout->addLayout(displayTop);
    auto *screenRow = new QHBoxLayout;
    expression_ = new QLineEdit(displayCard);
    expression_->setObjectName(QStringLiteral("expressionInput"));
    expression_->setPlaceholderText(QStringLiteral("Введите выражение или выберите функцию…"));
    expression_->setClearButtonEnabled(true);
    screenRow->addWidget(expression_, 3);
    result_ = new QLabel(QStringLiteral("0"), displayCard);
    result_->setObjectName(QStringLiteral("resultValue"));
    result_->setMinimumWidth(240);
    result_->setAlignment(Qt::AlignRight | Qt::AlignVCenter);
    screenRow->addWidget(result_, 2);
    displayLayout->addLayout(screenRow);
    status_ = new QLabel(QStringLiteral("Готов к вычислению  ·  Enter"), displayCard);
    status_->setObjectName(QStringLiteral("statusLabel"));
    displayLayout->addWidget(status_);
    root->addWidget(displayCard);

    auto *memoryRow = new QHBoxLayout;
    memoryRow->setSpacing(7);
    auto *memoryTitle = makeEyebrow(QStringLiteral("MEMORY"), this);
    memoryRow->addWidget(memoryTitle);
    auto *memoryValue = new QLabel(QStringLiteral("M = 0"), this);
    memoryValue->setObjectName(QStringLiteral("statusLabel"));
    const auto addMemoryButton = [this, memoryRow](const QString &label, const QString &tip, auto callback) {
        auto *button = makeFlatButton(label, QStringLiteral("smallAction"), this);
        button->setToolTip(tip);
        button->setMinimumWidth(44);
        memoryRow->addWidget(button);
        connect(button, &QPushButton::clicked, this, callback);
    };
    addMemoryButton(QStringLiteral("MC"), QStringLiteral("Очистить память"), [this, memoryValue] { memory_ = 0.0; memoryValue->setText(QStringLiteral("M = 0")); status_->setText(QStringLiteral("Память очищена.")); });
    addMemoryButton(QStringLiteral("MR"), QStringLiteral("Вставить значение из памяти"), [this] { appendExpression(formattedNumber(memory_)); });
    addMemoryButton(QStringLiteral("M+"), QStringLiteral("Добавить текущий результат в память"), [this, memoryValue] { memory_ += previousAnswer_; memoryValue->setText(QStringLiteral("M = %1").arg(formattedNumber(memory_))); status_->setText(QStringLiteral("Значение добавлено в память.")); });
    addMemoryButton(QStringLiteral("M−"), QStringLiteral("Вычесть текущий результат из памяти"), [this, memoryValue] { memory_ -= previousAnswer_; memoryValue->setText(QStringLiteral("M = %1").arg(formattedNumber(memory_))); status_->setText(QStringLiteral("Значение вычтено из памяти.")); });
    addMemoryButton(QStringLiteral("MS"), QStringLiteral("Сохранить текущий результат в память"), [this, memoryValue] { memory_ = previousAnswer_; memoryValue->setText(QStringLiteral("M = %1").arg(formattedNumber(memory_))); status_->setText(QStringLiteral("Результат сохранён в памяти.")); });
    memoryRow->addStretch();
    memoryRow->addWidget(memoryValue);
    root->addLayout(memoryRow);

    auto *workspace = new QHBoxLayout;
    workspace->setSpacing(12);

    auto *sidebar = makeCard(this, QStringLiteral("sidebarCard"));
    sidebar->setMinimumWidth(178);
    sidebar->setMaximumWidth(210);
    auto *sidebarLayout = new QVBoxLayout(sidebar);
    sidebarLayout->setContentsMargins(10, 14, 10, 14);
    sidebarLayout->setSpacing(7);
    sidebarLayout->addWidget(makeEyebrow(QStringLiteral("WORKSPACE"), sidebar));
    navigation_ = new QButtonGroup(this);
    navigation_->setExclusive(true);
    for (int index = 0; index < modeNames.size(); ++index) {
        auto *button = makeFlatButton(modeNames.at(index), QStringLiteral("navButton"), sidebar);
        button->setCheckable(true);
        navigation_->addButton(button, index);
        sidebarLayout->addWidget(button);
        connect(button, &QPushButton::clicked, this, [this, index] { setMode(index); });
    }
    sidebarLayout->addStretch();
    auto *localTag = new QLabel(QStringLiteral("LOCAL  /  SAFE PARSER"), sidebar);
    localTag->setStyleSheet(QStringLiteral("color:#828B84;font-size:9px;font-weight:900;letter-spacing:1px;"));
    sidebarLayout->addWidget(localTag);
    workspace->addWidget(sidebar);

    pages_ = new QStackedWidget(this);
    pages_->addWidget(buildStandardPage());
    pages_->addWidget(buildScientificPage());
    pages_->addWidget(buildProgrammerPage());
    pages_->addWidget(buildConverterPage());
    pages_->addWidget(buildElectricalPage());
    pages_->addWidget(buildStatisticsPage());
    workspace->addWidget(pages_, 1);

    auto *historyCard = makeCard(this, QStringLiteral("historyCard"));
    historyCard->setMinimumWidth(218);
    historyCard->setMaximumWidth(270);
    auto *historyLayout = new QVBoxLayout(historyCard);
    historyLayout->setContentsMargins(12, 14, 12, 12);
    historyLayout->setSpacing(8);
    auto *historyHeader = new QHBoxLayout;
    historyHeader->addWidget(makeEyebrow(QStringLiteral("HISTORY"), historyCard));
    historyHeader->addStretch();
    auto *clearHistory = makeFlatButton(QStringLiteral("Очистить"), QStringLiteral("smallAction"), historyCard);
    clearHistory->setMinimumWidth(74);
    historyHeader->addWidget(clearHistory);
    historyLayout->addLayout(historyHeader);
    history_ = new QListWidget(historyCard);
    history_->setWordWrap(true);
    history_->setSpacing(3);
    history_->setToolTip(QStringLiteral("Двойной щелчок возвращает выражение на экран."));
    historyLayout->addWidget(history_, 1);
    auto *historyHint = new QLabel(QStringLiteral("Двойной щелчок · восстановить"), historyCard);
    historyHint->setObjectName(QStringLiteral("statusLabel"));
    historyLayout->addWidget(historyHint);
    connect(clearHistory, &QPushButton::clicked, history_, &QListWidget::clear);
    connect(history_, &QListWidget::itemDoubleClicked, this, [this](QListWidgetItem *item) {
        if (item == nullptr) return;
        expression_->setText(item->data(Qt::UserRole).toString());
        expression_->setFocus();
        evaluateExpression();
    });
    workspace->addWidget(historyCard);
    root->addLayout(workspace, 1);

    connect(expression_, &QLineEdit::returnPressed, this, [this] { evaluateExpression(); });
    auto *enterShortcut = new QShortcut(QKeySequence(Qt::Key_Enter), this);
    connect(enterShortcut, &QShortcut::activated, this, [this] { evaluateExpression(); });
    auto *escapeShortcut = new QShortcut(QKeySequence(Qt::Key_Escape), this);
    connect(escapeShortcut, &QShortcut::activated, this, [this] { clearExpression(); });
    auto *copyShortcut = new QShortcut(QKeySequence(QStringLiteral("Ctrl+C")), this);
    connect(copyShortcut, &QShortcut::activated, this, [this] {
        QApplication::clipboard()->setText(result_->text());
        status_->setText(QStringLiteral("Результат скопирован."));
    });

    navigation_->button(0)->setChecked(true);
    pages_->setCurrentIndex(0);
    expression_->setFocus();
}

QWidget *EngineeringCalculatorDialog::buildStandardPage()
{
    auto *page = new QWidget(this);
    auto *layout = new QVBoxLayout(page);
    layout->setContentsMargins(0, 0, 0, 0);
    layout->setSpacing(10);

    auto *work = makeCard(page, QStringLiteral("workCard"));
    auto *workLayout = new QVBoxLayout(work);
    workLayout->setContentsMargins(15, 14, 15, 15);
    auto *quick = new QHBoxLayout;
    const QStringList quickLabels = {QStringLiteral("√"), QStringLiteral("x²"), QStringLiteral("1/x"), QStringLiteral("π"), QStringLiteral("e")};
    const QStringList quickTokens = {QStringLiteral("sqrt("), QStringLiteral("^2"), QStringLiteral("1/("), QStringLiteral("pi"), QStringLiteral("e")};
    for (int index = 0; index < quickLabels.size(); ++index) {
        auto *button = makeFlatButton(quickLabels.at(index), QStringLiteral("smallAction"), work);
        quick->addWidget(button);
        const QString token = quickTokens.at(index);
        connect(button, &QPushButton::clicked, this, [this, token] { appendExpression(token); });
    }
    quick->addStretch();
    workLayout->addLayout(quick);

    auto *grid = new QGridLayout;
    grid->setSpacing(8);
    struct Key { const char *label; const char *token; const char *role; };
    const Key keys[6][4] = {
        {{"AC", "clear", "utilityKey"}, {"⌫", "backspace", "utilityKey"}, {"%", "%", "operatorKey"}, {"÷", "/", "operatorKey"}},
        {{"7", "7", ""}, {"8", "8", ""}, {"9", "9", ""}, {"×", "*", "operatorKey"}},
        {{"4", "4", ""}, {"5", "5", ""}, {"6", "6", ""}, {"−", "-", "operatorKey"}},
        {{"1", "1", ""}, {"2", "2", ""}, {"3", "3", ""}, {"+", "+", "operatorKey"}},
        {{"(", "(", "utilityKey"}, {"0", "0", ""}, {")", ")", "utilityKey"}, {"=", "equals", "primaryKey"}},
        {{"+/−", "sign", "utilityKey"}, {".", ".", ""}, {"^", "^", "operatorKey"}, {"Ans", "ans", "utilityKey"}}
    };
    for (int row = 0; row < 6; ++row) {
        for (int column = 0; column < 4; ++column) {
            const Key &key = keys[row][column];
            auto *button = makeFlatButton(QString::fromUtf8(key.label),
                QString::fromLatin1(key.role), work);
            button->setMinimumHeight(row == 4 && column == 3 ? 62 : 54);
            grid->addWidget(button, row, column);
            const QString token = QString::fromUtf8(key.token);
            connect(button, &QPushButton::clicked, this, [this, token] {
                if (token == QStringLiteral("clear")) clearExpression();
                else if (token == QStringLiteral("backspace")) removeLastCharacter();
                else if (token == QStringLiteral("sign")) toggleSign();
                else if (token == QStringLiteral("equals")) evaluateExpression();
                else appendExpression(token);
            });
        }
    }
    workLayout->addLayout(grid);
    layout->addWidget(work, 1);
    return page;
}

QWidget *EngineeringCalculatorDialog::buildScientificPage()
{
    auto *page = new QWidget(this);
    auto *layout = new QVBoxLayout(page);
    layout->setContentsMargins(0, 0, 0, 0);
    auto *work = makeCard(page, QStringLiteral("workCard"));
    auto *workLayout = new QVBoxLayout(work);
    workLayout->setContentsMargins(15, 14, 15, 15);
    workLayout->addWidget(makeEyebrow(QStringLiteral("TRIGONOMETRY / LOGARITHMS / POWERS"), work));

    struct FunctionKey { const char *label; const char *token; };
    const FunctionKey keys[] = {
        {"sin", "sin("}, {"cos", "cos("}, {"tan", "tan("}, {"asin", "asin("},
        {"acos", "acos("}, {"atan", "atan("}, {"sinh", "sinh("}, {"cosh", "cosh("},
        {"tanh", "tanh("}, {"√", "sqrt("}, {"∛", "cbrt("}, {"ln", "ln("},
        {"log", "log("}, {"log₂", "log2("}, {"exp", "exp("}, {"abs", "abs("},
        {"floor", "floor("}, {"ceil", "ceil("}, {"round", "round("}, {"trunc", "trunc("},
        {"π", "pi"}, {"τ", "tau"}, {"φ", "phi"}, {"e", "e"},
        {"xʸ", "^"}, {"n!", "!"}, {"mod", "mod("}, {"root", "root("},
        {"min", "min("}, {"max", "max("}, {"pow", "pow("}, {",", ","}
    };
    auto *grid = new QGridLayout;
    grid->setSpacing(8);
    constexpr int columns = 4;
    for (std::size_t index = 0; index < sizeof(keys) / sizeof(keys[0]); ++index) {
        const auto &key = keys[index];
        auto *button = makeFlatButton(QString::fromUtf8(key.label),
            QStringLiteral("operatorKey"), work);
        button->setMinimumHeight(50);
        grid->addWidget(button, static_cast<int>(index / columns),
                        static_cast<int>(index % columns));
        const QString token = QString::fromUtf8(key.token);
        connect(button, &QPushButton::clicked, this, [this, token] { appendExpression(token); });
    }
    workLayout->addLayout(grid);
    auto *note = new QLabel(QStringLiteral("Функции принимают аргументы в скобках. Например: sin(30), root(27,3), mod(17,5)."),
                            work);
    note->setWordWrap(true);
    note->setObjectName(QStringLiteral("statusLabel"));
    workLayout->addWidget(note);
    layout->addWidget(work, 1);
    return page;
}

QWidget *EngineeringCalculatorDialog::buildProgrammerPage()
{
    auto *page = new QWidget(this);
    auto *layout = new QVBoxLayout(page);
    layout->setContentsMargins(0, 0, 0, 0);
    auto *card = makeCard(page, QStringLiteral("workCard"));
    auto *cardLayout = new QVBoxLayout(card);
    cardLayout->setContentsMargins(18, 16, 18, 18);
    cardLayout->setSpacing(12);
    cardLayout->addWidget(makeEyebrow(QStringLiteral("INTEGER BASE / BITWISE OPERATIONS"), card));

    auto *form = new QFormLayout;
    auto *left = new QLineEdit(QStringLiteral("255"), card);
    auto *right = new QLineEdit(QStringLiteral("15"), card);
    left->setPlaceholderText(QStringLiteral("Первое целое число (десятичное)"));
    right->setPlaceholderText(QStringLiteral("Второй операнд или величина сдвига"));
    auto *width = new QComboBox(card);
    width->addItems({QStringLiteral("8 bit"), QStringLiteral("16 bit"),
                     QStringLiteral("32 bit"), QStringLiteral("64 bit")});
    width->setCurrentIndex(2);
    auto *operation = new QComboBox(card);
    operation->addItems({QStringLiteral("AND  ·  &"), QStringLiteral("OR  ·  |"),
                         QStringLiteral("XOR  ·  ^"), QStringLiteral("NOT  ·  ~"),
                         QStringLiteral("SHIFT LEFT  ·  <<"), QStringLiteral("SHIFT RIGHT  ·  >>")});
    form->addRow(QStringLiteral("Число A"), left);
    form->addRow(QStringLiteral("Число B"), right);
    form->addRow(QStringLiteral("Разрядность"), width);
    form->addRow(QStringLiteral("Операция"), operation);
    cardLayout->addLayout(form);

    auto *calculate = makeFlatButton(QStringLiteral("Выполнить преобразование"), QStringLiteral("primaryKey"), card);
    cardLayout->addWidget(calculate);
    auto *outputs = new QGridLayout;
    outputs->setHorizontalSpacing(12);
    outputs->setVerticalSpacing(7);
    const QStringList labels = {QStringLiteral("DECIMAL"), QStringLiteral("HEX"),
                                QStringLiteral("OCTAL"), QStringLiteral("BINARY")};
    auto *decimal = new QLabel(QStringLiteral("255"), card);
    auto *hex = new QLabel(QStringLiteral("0x000000FF"), card);
    auto *octal = new QLabel(QStringLiteral("0377"), card);
    auto *binary = new QLabel(QStringLiteral("0000 0000 0000 0000 0000 0000 1111 1111"), card);
    const QList<QLabel *> values = {decimal, hex, octal, binary};
    for (int index = 0; index < labels.size(); ++index) {
        auto *label = makeEyebrow(labels.at(index), card);
        outputs->addWidget(label, index, 0);
        auto *value = values.at(index);
        value->setTextInteractionFlags(Qt::TextSelectableByMouse);
        value->setStyleSheet(QStringLiteral("color:#FFE600;font-size:15px;font-weight:800;"));
        value->setWordWrap(true);
        outputs->addWidget(value, index, 1);
    }
    cardLayout->addLayout(outputs);
    auto *result = new QLabel(QStringLiteral("Операция будет выполнена над беззнаковыми битовыми представлениями выбранной разрядности."), card);
    result->setWordWrap(true);
    result->setObjectName(QStringLiteral("statusLabel"));
    cardLayout->addWidget(result);

    const auto update = [left, right, width, operation, decimal, hex, octal, binary, result] {
        bool leftOk = false;
        bool rightOk = false;
        const qlonglong signedLeft = left->text().trimmed().toLongLong(&leftOk, 10);
        const qlonglong signedRight = right->text().trimmed().toLongLong(&rightOk, 10);
        if (!leftOk || !rightOk) {
            result->setText(QStringLiteral("Введите два корректных целых числа в десятичной системе."));
            return;
        }
        const int bits = 8 << width->currentIndex();
        const quint64 mask = bits == 64 ? std::numeric_limits<quint64>::max()
                                        : ((quint64(1) << bits) - 1U);
        const quint64 a = static_cast<quint64>(signedLeft) & mask;
        const quint64 b = static_cast<quint64>(signedRight) & mask;
        quint64 value = 0;
        switch (operation->currentIndex()) {
        case 0: value = a & b; break;
        case 1: value = a | b; break;
        case 2: value = a ^ b; break;
        case 3: value = (~a) & mask; break;
        case 4:
        case 5:
            if (signedRight < 0 || signedRight >= bits) {
                result->setText(QStringLiteral("Сдвиг должен быть в диапазоне 0…%1.").arg(bits - 1));
                return;
            }
            value = operation->currentIndex() == 4
                ? (a << static_cast<unsigned int>(signedRight)) & mask
                : (a >> static_cast<unsigned int>(signedRight));
            break;
        default: return;
        }
        decimal->setText(QString::number(value));
        hex->setText(QStringLiteral("0x%1").arg(QString::number(value, 16).toUpper().rightJustified(bits / 4, QLatin1Char('0'))));
        octal->setText(QString::number(value, 8));
        binary->setText(binaryString(value, bits));
        result->setText(QStringLiteral("%1-bit result · 0x%2").arg(bits).arg(QString::number(value, 16).toUpper()));
    };
    connect(calculate, &QPushButton::clicked, page, update);
    connect(left, &QLineEdit::returnPressed, page, update);
    connect(right, &QLineEdit::returnPressed, page, update);
    layout->addWidget(card, 1);
    update();
    return page;
}

QWidget *EngineeringCalculatorDialog::buildConverterPage()
{
    auto *page = new QWidget(this);
    auto *layout = new QVBoxLayout(page);
    layout->setContentsMargins(0, 0, 0, 0);
    auto *card = makeCard(page, QStringLiteral("workCard"));
    auto *cardLayout = new QVBoxLayout(card);
    cardLayout->setContentsMargins(18, 16, 18, 18);
    cardLayout->setSpacing(14);
    cardLayout->addWidget(makeEyebrow(QStringLiteral("PHYSICAL UNITS / ENGINEERING SCALE"), card));

    auto *form = new QFormLayout;
    auto *category = new QComboBox(card);
    category->addItems({QStringLiteral("Длина"), QStringLiteral("Масса"), QStringLiteral("Площадь"),
                        QStringLiteral("Объём"), QStringLiteral("Время"), QStringLiteral("Скорость"),
                        QStringLiteral("Давление"), QStringLiteral("Энергия"), QStringLiteral("Данные"),
                        QStringLiteral("Температура")});
    auto *from = new QComboBox(card);
    auto *to = new QComboBox(card);
    auto *amount = makeNumberField(card);
    amount->setValue(1.0);
    form->addRow(QStringLiteral("Категория"), category);
    form->addRow(QStringLiteral("Из"), from);
    form->addRow(QStringLiteral("В"), to);
    form->addRow(QStringLiteral("Значение"), amount);
    cardLayout->addLayout(form);

    auto *swapRow = new QHBoxLayout;
    auto *swap = makeFlatButton(QStringLiteral("⇄  Поменять единицы"), QStringLiteral("smallAction"), card);
    swapRow->addWidget(swap);
    swapRow->addStretch();
    cardLayout->addLayout(swapRow);
    auto *resultLabel = new QLabel(QStringLiteral("1 м  =  1 м"), card);
    resultLabel->setObjectName(QStringLiteral("resultValue"));
    resultLabel->setWordWrap(true);
    cardLayout->addWidget(resultLabel);
    auto *details = new QLabel(QStringLiteral("Преобразование выполняется по точным коэффициентам SI; для температуры используется отдельное аффинное преобразование."),
                               card);
    details->setWordWrap(true);
    details->setObjectName(QStringLiteral("statusLabel"));
    cardLayout->addWidget(details);
    cardLayout->addStretch();

    const auto populate = [category, from, to] {
        const QStringList units = unitsForCategory(category->currentText());
        const QSignalBlocker fromBlock(from);
        const QSignalBlocker toBlock(to);
        from->clear();
        to->clear();
        from->addItems(units);
        to->addItems(units);
        if (units.size() > 1) to->setCurrentIndex(1);
    };
    const auto recalculate = [category, from, to, amount, resultLabel] {
        if (from->currentText().isEmpty() || to->currentText().isEmpty()) return;
        const QString kind = category->currentText();
        const QString fromUnit = from->currentText();
        const QString toUnit = to->currentText();
        const double input = amount->value();
        double output = 0.0;
        if (kind == QStringLiteral("Температура")) {
            output = convertTemperature(input, fromUnit, toUnit);
        } else {
            output = input * unitFactor(kind, fromUnit) / unitFactor(kind, toUnit);
        }
        if (!std::isfinite(output)) {
            resultLabel->setText(QStringLiteral("Вне допустимого диапазона"));
            return;
        }
        resultLabel->setText(QStringLiteral("%1 %2  =  %3 %4")
            .arg(formattedNumber(input), fromUnit, formattedNumber(output), toUnit));
    };
    connect(category, qOverload<int>(&QComboBox::currentIndexChanged), page, [populate, recalculate] {
        populate();
        recalculate();
    });
    connect(from, qOverload<int>(&QComboBox::currentIndexChanged), page, recalculate);
    connect(to, qOverload<int>(&QComboBox::currentIndexChanged), page, recalculate);
    connect(amount, qOverload<double>(&QDoubleSpinBox::valueChanged), page, recalculate);
    connect(swap, &QPushButton::clicked, page, [from, to, recalculate] {
        const int fromIndex = from->currentIndex();
        const int toIndex = to->currentIndex();
        from->setCurrentIndex(toIndex);
        to->setCurrentIndex(fromIndex);
        recalculate();
    });
    layout->addWidget(card, 1);
    populate();
    recalculate();
    return page;
}

QWidget *EngineeringCalculatorDialog::buildElectricalPage()
{
    auto *page = new QWidget(this);
    auto *layout = new QVBoxLayout(page);
    layout->setContentsMargins(0, 0, 0, 0);
    auto *card = makeCard(page, QStringLiteral("workCard"));
    auto *cardLayout = new QVBoxLayout(card);
    cardLayout->setContentsMargins(18, 16, 18, 18);
    cardLayout->setSpacing(12);
    cardLayout->addWidget(makeEyebrow(QStringLiteral("OHM'S LAW / ELECTRICAL POWER"), card));
    auto *form = new QFormLayout;
    auto *voltage = makeNumberField(card, QStringLiteral(" V"));
    auto *current = makeNumberField(card, QStringLiteral(" A"));
    auto *resistance = makeNumberField(card, QStringLiteral(" Ω"));
    voltage->setValue(12.0);
    current->setValue(2.0);
    resistance->setValue(6.0);
    auto *unknown = new QComboBox(card);
    unknown->addItems({QStringLiteral("Напряжение  ·  V = I × R"),
                       QStringLiteral("Ток  ·  I = V / R"),
                       QStringLiteral("Сопротивление  ·  R = V / I")});
    form->addRow(QStringLiteral("Найти"), unknown);
    form->addRow(QStringLiteral("Напряжение"), voltage);
    form->addRow(QStringLiteral("Ток"), current);
    form->addRow(QStringLiteral("Сопротивление"), resistance);
    cardLayout->addLayout(form);
    auto *solve = makeFlatButton(QStringLiteral("Рассчитать по закону Ома"), QStringLiteral("primaryKey"), card);
    cardLayout->addWidget(solve);
    auto *result = new QLabel(QStringLiteral("P = 24 W"), card);
    result->setObjectName(QStringLiteral("resultValue"));
    result->setWordWrap(true);
    cardLayout->addWidget(result);
    auto *explanation = new QLabel(QStringLiteral("Введите две известные величины, выберите неизвестную. Мощность рассчитывается как P = V × I. Все значения — в единицах SI."),
                                   card);
    explanation->setWordWrap(true);
    explanation->setObjectName(QStringLiteral("statusLabel"));
    cardLayout->addWidget(explanation);
    cardLayout->addStretch();

    const auto solveCircuit = [voltage, current, resistance, unknown, result, explanation] {
        double v = voltage->value();
        double i = current->value();
        double r = resistance->value();
        switch (unknown->currentIndex()) {
        case 0: v = i * r; voltage->setValue(v); break;
        case 1:
            if (r == 0.0) {
                explanation->setText(QStringLiteral("Нельзя вычислить ток: сопротивление равно нулю."));
                return;
            }
            i = v / r; current->setValue(i); break;
        case 2:
            if (i == 0.0) {
                explanation->setText(QStringLiteral("Нельзя вычислить сопротивление: ток равен нулю."));
                return;
            }
            r = v / i; resistance->setValue(r); break;
        default: return;
        }
        const double power = v * i;
        if (!std::isfinite(v) || !std::isfinite(i) || !std::isfinite(r) || !std::isfinite(power)) {
            explanation->setText(QStringLiteral("Результат выходит за конечный числовой диапазон."));
            return;
        }
        result->setText(QStringLiteral("P = %1 W").arg(formattedNumber(power)));
        explanation->setText(QStringLiteral("V = %1 V    ·    I = %2 A    ·    R = %3 Ω")
            .arg(formattedNumber(v), formattedNumber(i), formattedNumber(r)));
    };
    connect(solve, &QPushButton::clicked, page, solveCircuit);
    connect(unknown, qOverload<int>(&QComboBox::currentIndexChanged), page,
        [unknown, voltage, current, resistance, explanation] {
            Q_UNUSED(unknown);
            Q_UNUSED(voltage);
            Q_UNUSED(current);
            Q_UNUSED(resistance);
            explanation->setText(QStringLiteral("Измените две известные величины и нажмите «Рассчитать»."));
        });
    layout->addWidget(card, 1);
    solveCircuit();
    return page;
}

QWidget *EngineeringCalculatorDialog::buildStatisticsPage()
{
    auto *page = new QWidget(this);
    auto *layout = new QVBoxLayout(page);
    layout->setContentsMargins(0, 0, 0, 0);
    auto *card = makeCard(page, QStringLiteral("workCard"));
    auto *cardLayout = new QVBoxLayout(card);
    cardLayout->setContentsMargins(18, 16, 18, 18);
    cardLayout->setSpacing(12);
    cardLayout->addWidget(makeEyebrow(QStringLiteral("DESCRIPTIVE STATISTICS"), card));
    auto *values = new QPlainTextEdit(card);
    values->setPlaceholderText(QStringLiteral("Введите числа через пробел, запятую или с новой строки.\nНапример: 12, 15, 18, 19, 24, 24, 31"));
    values->setPlainText(QStringLiteral("12, 15, 18, 19, 24, 24, 31"));
    values->setMinimumHeight(125);
    cardLayout->addWidget(values);
    auto *calculate = makeFlatButton(QStringLiteral("Рассчитать статистику"), QStringLiteral("primaryKey"), card);
    cardLayout->addWidget(calculate);
    auto *summary = new QLabel(card);
    summary->setWordWrap(true);
    summary->setTextInteractionFlags(Qt::TextSelectableByMouse);
    summary->setStyleSheet(QStringLiteral("font-size:14px;line-height:1.6;color:#F3F4EF;"));
    cardLayout->addWidget(summary, 1);
    auto *note = new QLabel(QStringLiteral("Дисперсия рассчитывается для генеральной совокупности и выборки; медиана — после сортировки."),
                            card);
    note->setObjectName(QStringLiteral("statusLabel"));
    note->setWordWrap(true);
    cardLayout->addWidget(note);

    const auto calculateStats = [values, summary, note] {
        const QStringList tokens = values->toPlainText().split(
            QRegularExpression(QStringLiteral("[,;\\s]+")), Qt::SkipEmptyParts);
        if (tokens.isEmpty() || tokens.size() > 100000) {
            note->setText(QStringLiteral("Нужно от 1 до 100 000 чисел."));
            summary->clear();
            return;
        }
        std::vector<double> samples;
        samples.reserve(static_cast<std::size_t>(tokens.size()));
        for (const QString &token : tokens) {
            bool ok = false;
            const double number = token.toDouble(&ok);
            if (!ok || !std::isfinite(number)) {
                note->setText(QStringLiteral("Некорректное или не конечное число: %1").arg(token));
                summary->clear();
                return;
            }
            samples.push_back(number);
        }
        std::sort(samples.begin(), samples.end());
        const double sum = std::accumulate(samples.begin(), samples.end(), 0.0);
        const double mean = sum / static_cast<double>(samples.size());
        const std::size_t middle = samples.size() / 2U;
        const double median = samples.size() % 2U == 0U
            ? samples[middle - 1U] / 2.0 + samples[middle] / 2.0
            : samples[middle];
        double squared = 0.0;
        for (double sample : samples) {
            const double delta = sample - mean;
            squared += delta * delta;
        }
        const double populationVariance = squared / static_cast<double>(samples.size());
        const double sampleVariance = samples.size() > 1U
            ? squared / static_cast<double>(samples.size() - 1U)
            : 0.0;
        if (!std::isfinite(sum) || !std::isfinite(mean) || !std::isfinite(populationVariance)) {
            note->setText(QStringLiteral("Значения слишком велики для устойчивого расчёта."));
            summary->clear();
            return;
        }
        summary->setText(QStringLiteral(
            "COUNT       %1\nSUM         %2\nMEAN        %3\nMEDIAN      %4\nMIN         %5\nMAX         %6\n"
            "RANGE       %7\nVARIANCE σ² %8\nSAMPLE s²   %9\nSTD DEV σ   %10")
            .arg(static_cast<qulonglong>(samples.size()))
            .arg(formattedNumber(sum), formattedNumber(mean), formattedNumber(median),
                 formattedNumber(samples.front()), formattedNumber(samples.back()),
                 formattedNumber(samples.back() - samples.front()),
                 formattedNumber(populationVariance), formattedNumber(sampleVariance),
                 formattedNumber(std::sqrt(populationVariance))));
        note->setText(QStringLiteral("Проверено чисел: %1 · некорректных значений нет.").arg(static_cast<qulonglong>(samples.size())));
    };
    connect(calculate, &QPushButton::clicked, page, calculateStats);
    layout->addWidget(card, 1);
    calculateStats();
    return page;
}

void EngineeringCalculatorDialog::setMode(int index)
{
    if (pages_ == nullptr || navigation_ == nullptr || index < 0 || index >= pages_->count()) return;
    pages_->setCurrentIndex(index);
    if (QAbstractButton *button = navigation_->button(index)) button->setChecked(true);
    status_->setText(QStringLiteral("Режим: %1").arg(navigation_->button(index)->text()));
}

void EngineeringCalculatorDialog::appendExpression(const QString &token)
{
    if (expression_ == nullptr) return;
    expression_->insert(token);
    expression_->setFocus();
}

void EngineeringCalculatorDialog::clearExpression()
{
    if (expression_ == nullptr) return;
    expression_->clear();
    result_->setText(QStringLiteral("0"));
    status_->setText(QStringLiteral("Выражение очищено."));
    expression_->setFocus();
}

void EngineeringCalculatorDialog::removeLastCharacter()
{
    if (expression_ == nullptr) return;
    const int cursor = expression_->cursorPosition();
    if (cursor <= 0) return;
    QString text = expression_->text();
    text.remove(cursor - 1, 1);
    expression_->setText(text);
    expression_->setCursorPosition(cursor - 1);
    expression_->setFocus();
}

void EngineeringCalculatorDialog::toggleSign()
{
    const QString text = expression_->text().trimmed();
    if (text.isEmpty()) {
        expression_->setText(QStringLiteral("-"));
    } else if (text.startsWith(QStringLiteral("-(")) && text.endsWith(QLatin1Char(')'))) {
        expression_->setText(text.mid(2, text.size() - 3));
    } else {
        expression_->setText(QStringLiteral("-(%1)").arg(text));
    }
    expression_->setFocus();
}

void EngineeringCalculatorDialog::evaluateExpression()
{
    if (expression_ == nullptr) return;
    QString normalized = expression_->text().trimmed();
    normalized.replace(QStringLiteral("×"), QStringLiteral("*"));
    normalized.replace(QStringLiteral("÷"), QStringLiteral("/"));
    normalized.replace(QStringLiteral("−"), QStringLiteral("-"));
    normalized.replace(QStringLiteral("π"), QStringLiteral("pi"));
    const QByteArray bytes = normalized.toUtf8();
    const auto evaluation = dak::calculator::ExpressionEngine::evaluate(
        std::string_view(bytes.constData(), static_cast<std::size_t>(bytes.size())),
        angleUnit_, previousAnswer_);
    if (!evaluation.success) {
        result_->setText(QStringLiteral("—"));
        status_->setText(QStringLiteral("Ошибка: %1").arg(QString::fromStdString(evaluation.error)));
        return;
    }
    previousAnswer_ = evaluation.value;
    const QString resultText = formattedNumber(evaluation.value);
    result_->setText(resultText);
    status_->setText(QStringLiteral("Вычислено локально  ·  %1").arg(
        QDateTime::currentDateTime().toString(QStringLiteral("HH:mm:ss"))));
    appendHistory(normalized, resultText);
}

void EngineeringCalculatorDialog::appendHistory(const QString &expression, const QString &result)
{
    if (history_ == nullptr || expression.isEmpty()) return;
    auto *item = new QListWidgetItem(QStringLiteral("%1\n= %2").arg(expression, result), history_);
    item->setData(Qt::UserRole, expression);
    item->setToolTip(QStringLiteral("Двойной щелчок — вернуть выражение"));
    while (history_->count() > 60) {
        delete history_->takeItem(0);
    }
}

void EngineeringCalculatorDialog::updateAngleBadge()
{
    if (angleBadge_ == nullptr) return;
    angleBadge_->setText(angleUnit_ == dak::calculator::AngleUnit::Degrees
        ? QStringLiteral("DEG  ·  °")
        : QStringLiteral("RAD  ·  π"));
}
