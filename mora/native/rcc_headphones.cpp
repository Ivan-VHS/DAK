#include "rcc_headphones.h"

#include "dak/runtime_capability.h"

#include <QCheckBox>
#include <QComboBox>
#include <QDateTime>
#include <QCoreApplication>
#include <QDir>
#include <QFile>
#include <QFileDevice>
#include <QFileInfo>
#include <QFormLayout>
#include <QGroupBox>
#include <QLabel>
#include <QLibrary>
#include <QPointer>
#include <QProcess>
#include <QStringList>
#include <QPushButton>
#include <QSaveFile>
#include <QSettings>
#include <QSpinBox>
#include <QStandardPaths>
#include <QTimer>
#include <QVBoxLayout>
#include <QWidget>

#include <cstdlib>

#ifndef DAK_RCC_COMPILER_PATH
#define DAK_RCC_COMPILER_PATH ""
#endif
#ifndef DAK_RCC_INCLUDE_DIR
#define DAK_RCC_INCLUDE_DIR ""
#endif

namespace {

using ExtensionEntry = duck_rcc_extension_entry_fn;

QString moduleSuffix()
{
#if defined(Q_OS_WIN)
    return QStringLiteral(".dll");
#elif defined(Q_OS_MACOS)
    return QStringLiteral(".dylib");
#else
    return QStringLiteral(".so");
#endif
}

QStringList compilerArguments(const QString &sourcePath, const QString &modulePath,
                              const QString &includeDirectory)
{
    const QString includePath = includeDirectory;
#if defined(DAK_RCC_COMPILER_MSVC)
    return {
        QStringLiteral("/nologo"),
        QStringLiteral("/LD"),
        QStringLiteral("/std:c11"),
        QStringLiteral("/W4"),
        QStringLiteral("/WX"),
        QStringLiteral("/utf-8"),
        QStringLiteral("/I") + includePath,
        sourcePath,
        QStringLiteral("/link"),
        QStringLiteral("/OUT:") + modulePath
    };
#else
#if defined(Q_OS_MACOS)
    const QString sharedFlag = QStringLiteral("-dynamiclib");
#else
    const QString sharedFlag = QStringLiteral("-shared");
#endif
    return {
        QStringLiteral("-std=c11"),
        QStringLiteral("-Wall"),
        QStringLiteral("-Wextra"),
        QStringLiteral("-Wpedantic"),
        QStringLiteral("-Werror"),
        QStringLiteral("-fPIC"),
        sharedFlag,
        QStringLiteral("-I"),
        includePath,
        sourcePath,
        QStringLiteral("-o"),
        modulePath
    };
#endif
}

QString settingKey(const char *id)
{
    return QStringLiteral("RCC/Headphones/") + QString::fromUtf8(id);
}

void appendExtensionSettings(QVBoxLayout *layout,
                             const duck_rcc_extension_v1 *extension,
                             QLabel *status,
                             QPushButton *buildButton)
{
    status->setText(QStringLiteral("RCC 5/5: подключение проверенной возможности к сессии Mora…"));
    auto *group = new QGroupBox(QString::fromUtf8(extension->display_name));
    group->setObjectName(QString::fromUtf8(extension->extension_id));
    auto *form = new QFormLayout(group);
    QSettings settings(QStringLiteral("Ivan-VHS"), QStringLiteral("Duck Mora"));

    for (uint32_t index = 0u; index < extension->setting_count; ++index) {
        const duck_rcc_setting_v1 &spec = extension->settings[index];
        const QString key = settingKey(spec.id);
        const QString title = QString::fromUtf8(spec.title);
        QWidget *control = nullptr;

        if (spec.kind == DUCK_RCC_SETTING_TOGGLE) {
            auto *toggle = new QCheckBox(group);
            const bool fallback = qstrcmp(spec.default_value, "true") == 0;
            toggle->setChecked(settings.value(key, fallback).toBool());
            QObject::connect(toggle, &QCheckBox::toggled, toggle,
                [key](bool value) {
                    QSettings local(QStringLiteral("Ivan-VHS"), QStringLiteral("Duck Mora"));
                    local.setValue(key, value);
                    local.sync();
                });
            control = toggle;
        } else if (spec.kind == DUCK_RCC_SETTING_CHOICE) {
            auto *choice = new QComboBox(group);
            const QStringList options = QString::fromUtf8(spec.options).split(QLatin1Char('|'));
            choice->addItems(options);
            const QString saved = settings.value(key, QString::fromUtf8(spec.default_value)).toString();
            const int selected = choice->findText(saved);
            choice->setCurrentIndex(selected >= 0 ? selected : choice->findText(QString::fromUtf8(spec.default_value)));
            QObject::connect(choice, &QComboBox::currentTextChanged, choice,
                [key](const QString &value) {
                    QSettings local(QStringLiteral("Ivan-VHS"), QStringLiteral("Duck Mora"));
                    local.setValue(key, value);
                    local.sync();
                });
            control = choice;
        } else if (spec.kind == DUCK_RCC_SETTING_INTEGER) {
            auto *number = new QSpinBox(group);
            number->setRange(spec.minimum, spec.maximum);
            number->setSingleStep(spec.step);
            bool ok = false;
            const int fallback = QString::fromUtf8(spec.default_value).toInt(&ok);
            const int initial = settings.value(key, ok ? fallback : spec.minimum).toInt();
            number->setValue(qBound(spec.minimum, initial, spec.maximum));
            QObject::connect(number, qOverload<int>(&QSpinBox::valueChanged), number,
                [key](int value) {
                    QSettings local(QStringLiteral("Ivan-VHS"), QStringLiteral("Duck Mora"));
                    local.setValue(key, value);
                    local.sync();
                });
            control = number;
        }

        if (control != nullptr) {
            control->setToolTip(QString::fromUtf8(spec.description));
            auto *row = new QWidget(group);
            auto *rowLayout = new QVBoxLayout(row);
            rowLayout->setContentsMargins(0, 0, 0, 0);
            rowLayout->addWidget(control);
            auto *description = new QLabel(QString::fromUtf8(spec.description), row);
            description->setWordWrap(true);
            description->setStyleSheet(QStringLiteral("color:#A6A6A6; font-size:11px;"));
            rowLayout->addWidget(description);
            auto *capability = new QLabel(QStringLiteral("Provider: ") +
                QString::fromUtf8(spec.required_capability), row);
            capability->setStyleSheet(QStringLiteral("color:#FFD600; font-size:10px;"));
            rowLayout->addWidget(capability);
            form->addRow(title, row);
        }
    }

    layout->addWidget(group);
    auto *capabilityNote = new QLabel(
        QStringLiteral("RCC подключил расширение к Mora без перезапуска. Значения сохраняются как "
                       "пользовательские предпочтения. Фактическое управление эквалайзером, ANC, "
                       "sidetone и форматом станет доступно только после подключения аудиосервиса "
                       "и драйвера, объявивших соответствующие capabilities."),
        group);
    capabilityNote->setWordWrap(true);
    capabilityNote->setStyleSheet(QStringLiteral("color:#FFD600; padding:8px;"));
    layout->addWidget(capabilityNote);

    status->setText(QStringLiteral("Проверено: ABI v1. Расширение подключено в текущую сессию; "
                                   "параметры доступны без перезагрузки."));
    buildButton->setText(QStringLiteral("Расширение подключено"));
    buildButton->setEnabled(false);
}

void failBuild(QLabel *status, QPushButton *button, const QString &reason)
{
    status->setText(QStringLiteral("RCC не активировал расширение: ") + reason);
    button->setEnabled(true);
}

void activateModule(const QString &modulePath, QVBoxLayout *layout,
                    QLabel *status, QPushButton *button)
{
    auto *library = new QLibrary(modulePath, QCoreApplication::instance());
    library->setLoadHints(QLibrary::PreventUnloadHint);
    if (!library->load()) {
        const QString reason = library->errorString();
        delete library;
        failBuild(status, button, reason);
        return;
    }

    const ExtensionEntry entry = reinterpret_cast<ExtensionEntry>(
        library->resolve("duck_rcc_extension_entry_v1"));
    if (entry == nullptr) {
        const QString reason = library->errorString();
        library->unload();
        delete library;
        failBuild(status, button, reason.isEmpty()
            ? QStringLiteral("entry point отсутствует") : reason);
        return;
    }

    const duck_rcc_extension_v1 *extension = entry();
    char error[DUCK_RCC_TEXT_MAX] = {};
    if (!duck_rcc_validate_extension(extension, error, sizeof(error))) {
        library->unload();
        delete library;
        failBuild(status, button, QString::fromUtf8(error));
        return;
    }

    appendExtensionSettings(layout, extension, status, button);
}

} // namespace

void dak_mora_build_rcc_headphones_panel(QVBoxLayout *layout)
{
    if (layout == nullptr) return;

    auto *intro = new QLabel(
        QStringLiteral("Нажмите кнопку: Duck обнаружит недостающую панель, создаст "
                       "проверенный C11-модуль настроек, соберёт его, проверит ABI и "
                       "подключит в текущий процесс Mora. Системная перезагрузка не требуется."),
        layout->parentWidget());
    intro->setWordWrap(true);
    layout->addWidget(intro);

    auto *button = new QPushButton(QStringLiteral("Достроить расширенные настройки"), layout->parentWidget());
    auto *status = new QLabel(QStringLiteral("Расширение ещё не создано."), layout->parentWidget());
    status->setWordWrap(true);
    layout->addWidget(button);
    layout->addWidget(status);
    layout->addStretch(1);

    QObject::connect(button, &QPushButton::clicked, button,
        [layout, status, button]() {
            status->setText(QStringLiteral("RCC 1/5: проверка политики и инструментария…"));
            if (!duck_rcc_allows_user_hot_activation(
                    DUCK_RCC_LAYER_SHELL, DUCK_RCC_RISK_LOW, 0, UINT64_C(0))) {
                failBuild(status, button, QStringLiteral("Reaper/C11 policy запрещает live activation"));
                return;
            }

            const QString compiler = QString::fromUtf8(DAK_RCC_COMPILER_PATH);
            QString includeDir = QString::fromUtf8(DAK_RCC_INCLUDE_DIR);
            if (compiler.isEmpty()) {
                failBuild(status, button, QStringLiteral("сборка Duck не передала компилятор RCC"));
                return;
            }
            if (!QFileInfo::exists(QDir(includeDir).filePath(QStringLiteral("dak/runtime_capability.h")))) {
                const QString installedInclude = QDir(QCoreApplication::applicationDirPath())
                    .filePath(QStringLiteral("../include"));
                if (QFileInfo::exists(QDir(installedInclude).filePath(
                        QStringLiteral("dak/runtime_capability.h")))) {
                    includeDir = installedInclude;
                } else {
                    failBuild(status, button, QStringLiteral("не найден установленный RCC ABI header"));
                    return;
                }
            }

            const QString appData = QStandardPaths::writableLocation(QStandardPaths::AppLocalDataLocation);
            if (appData.isEmpty()) {
                failBuild(status, button, QStringLiteral("не определён пользовательский каталог данных Duck"));
                return;
            }
            const QString base = QDir(appData).filePath(QStringLiteral("rcc/headphones"));
            if (!QDir().mkpath(base)) {
                failBuild(status, button, QStringLiteral("не удалось создать пользовательский каталог RCC"));
                return;
            }
            const QFileDevice::Permissions privateDirectory =
                QFileDevice::ReadOwner | QFileDevice::WriteOwner | QFileDevice::ExeOwner;
            if (!QFile::setPermissions(base, privateDirectory)) {
                failBuild(status, button, QStringLiteral("не удалось ограничить права каталога RCC текущим пользователем"));
                return;
            }

            const QString token = QString::number(QDateTime::currentMSecsSinceEpoch());
            const QString sourcePath = QDir(base).filePath(QStringLiteral("headphones-") + token + QStringLiteral(".c"));
            const QString modulePath = QDir(base).filePath(QStringLiteral("headphones-") + token + moduleSuffix());

            status->setText(QStringLiteral("RCC 2/5: генерация недостающего C11-модуля…"));
            char generated[8192];
            size_t written = 0u;
            if (duck_rcc_generate_headphones_source(generated, sizeof(generated), &written) != 0 ||
                written == 0u) {
                failBuild(status, button, QStringLiteral("генератор RCC вернул некорректный артефакт"));
                return;
            }

            QSaveFile sourceFile(sourcePath);
            if (!sourceFile.open(QIODevice::WriteOnly) ||
                sourceFile.write(generated, static_cast<qint64>(written)) != static_cast<qint64>(written) ||
                !sourceFile.commit()) {
                failBuild(status, button, QStringLiteral("не удалось атомарно записать C11-исходник"));
                return;
            }
            if (!QFile::setPermissions(sourcePath,
                    QFileDevice::ReadOwner | QFileDevice::WriteOwner)) {
                QFile::remove(sourcePath);
                failBuild(status, button, QStringLiteral("не удалось ограничить доступ к C11-исходнику"));
                return;
            }

            button->setEnabled(false);
            status->setText(QStringLiteral("RCC 3/5: сборка staged shared library…"));

            auto *process = new QProcess(button);
            process->setProcessChannelMode(QProcess::MergedChannels);
            const QStringList arguments = compilerArguments(sourcePath, modulePath, includeDir);
            QObject::connect(process, qOverload<int, QProcess::ExitStatus>(&QProcess::finished),
                button, [layout, status, button, process, modulePath](int exitCode, QProcess::ExitStatus exitStatus) {
                    const QString output = QString::fromLocal8Bit(process->readAll());
                    const bool timedOut = process->property("rccTimedOut").toBool();
                    process->deleteLater();
                    if (timedOut) {
                        QFile::remove(modulePath);
                        failBuild(status, button, QStringLiteral("превышено ограничение времени сборки (60 с)"));
                        return;
                    }
                    if (exitStatus != QProcess::NormalExit || exitCode != 0 || !QFile::exists(modulePath)) {
                        QFile::remove(modulePath);
                        const QString details = output.trimmed().isEmpty()
                            ? QStringLiteral("компилятор завершился с ошибкой")
                            : output.trimmed().right(1200);
                        failBuild(status, button, details);
                        return;
                    }
                    if (!QFile::setPermissions(modulePath,
                            QFileDevice::ReadOwner | QFileDevice::ExeOwner)) {
                        QFile::remove(modulePath);
                        failBuild(status, button, QStringLiteral("не удалось ограничить права собранного модуля"));
                        return;
                    }
                    status->setText(QStringLiteral("RCC 4/5: проверка ABI, схемы и диапазонов…"));
                    activateModule(modulePath, layout, status, button);
                });
            QObject::connect(process, &QProcess::errorOccurred, button,
                [status, button, process](QProcess::ProcessError error) {
                    if (error == QProcess::FailedToStart) {
                        const QString reason = process->errorString();
                        process->deleteLater();
                        failBuild(status, button, reason);
                    }
                });
            QTimer::singleShot(60000, process, [process]() {
                if (process->state() != QProcess::NotRunning) {
                    process->setProperty("rccTimedOut", true);
                    process->kill();
                }
            });
            process->start(compiler, arguments);
        });
}
