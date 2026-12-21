#include "virtualization_lab.hpp"

#include <QComboBox>
#include <QCoreApplication>
#include <QCheckBox>
#include <QDir>
#include <QFileDialog>
#include <QFileInfo>
#include <QFormLayout>
#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QMessageBox>
#include <QInputDialog>
#include <QProcess>
#include <QRegularExpression>
#include <QTimer>
#include <QPushButton>
#include <QSpinBox>
#include <QStandardPaths>
#include <QTextEdit>
#include <QVBoxLayout>
#include <QWidget>

namespace {
QString vmControlPath()
{
#ifdef Q_OS_WIN
    const QString local = QDir(QCoreApplication::applicationDirPath()).filePath(QStringLiteral("dak-vmctl.exe"));
#else
    const QString local = QDir(QCoreApplication::applicationDirPath()).filePath(QStringLiteral("dak-vmctl"));
#endif
    if (QFileInfo(local).isExecutable()) return local;
    return QStandardPaths::findExecutable(QStringLiteral("dak-vmctl"));
}

void chooseImage(QLineEdit *target, QWidget *parent, const QString &caption,
    const QString &filter)
{
    const QString path = QFileDialog::getOpenFileName(parent, caption, QDir::homePath(), filter);
    if (!path.isEmpty()) target->setText(QFileInfo(path).absoluteFilePath());
}
}

void showVirtualizationLab(QWidget *parent)
{
    auto *dialog = new QWidget(parent, Qt::Window);
    dialog->setAttribute(Qt::WA_DeleteOnClose);
    dialog->setWindowTitle(QStringLiteral("DAK · Virtualization Lab"));
    dialog->resize(940, 720);

    auto *root = new QVBoxLayout(dialog);
    auto *intro = new QLabel(
        QStringLiteral("Виртуальная аппаратная лаборатория. QEMU запускает отдельную гостевую машину; "
                       "Android Emulator запускает выбранный AVD. Гостевая графика открывается в отдельном окне."),
        dialog);
    intro->setWordWrap(true);
    root->addWidget(intro);

    auto *form = new QFormLayout;
    auto *guest = new QComboBox(dialog);
    guest->addItem(QStringLiteral("DAK / PC x86-64"), QStringLiteral("x86_64"));
    guest->addItem(QStringLiteral("Другая ОС / PC x86-64"), QStringLiteral("x86_64"));
    guest->addItem(QStringLiteral("ARM64 UEFI"), QStringLiteral("arm64"));
    guest->addItem(QStringLiteral("Android AVD"), QStringLiteral("android"));

    auto *avd = new QComboBox(dialog);
    avd->setEditable(true);
    avd->setInsertPolicy(QComboBox::NoInsert);
    avd->lineEdit()->setPlaceholderText(QStringLiteral("Например: Pixel_8_API_35"));

    auto *iso = new QLineEdit(dialog);
    iso->setReadOnly(true);
    auto *isoButton = new QPushButton(QStringLiteral("Выбрать ISO…"), dialog);
    auto *isoRow = new QHBoxLayout;
    isoRow->addWidget(iso, 1);
    isoRow->addWidget(isoButton);

    auto *firmware = new QLineEdit(dialog);
    firmware->setReadOnly(true);
    auto *firmwareButton = new QPushButton(QStringLiteral("UEFI…"), dialog);
    auto *firmwareRow = new QHBoxLayout;
    firmwareRow->addWidget(firmware, 1);
    firmwareRow->addWidget(firmwareButton);

    auto *disk = new QLineEdit(dialog);
    disk->setReadOnly(true);
    auto *diskButton = new QPushButton(QStringLiteral("QCOW2-диск…"), dialog);
    auto *createDiskButton = new QPushButton(QStringLiteral("Создать новый QCOW2…"), dialog);
    auto *diskRow = new QHBoxLayout;
    diskRow->addWidget(disk, 1);
    diskRow->addWidget(diskButton);

    auto *memory = new QSpinBox(dialog);
    memory->setRange(512, 131072);
    memory->setSingleStep(512);
    memory->setValue(4096);
    memory->setSuffix(QStringLiteral(" MiB"));

    auto *cpus = new QSpinBox(dialog);
    cpus->setRange(1, 64);
    cpus->setValue(4);

    auto *acceleration = new QComboBox(dialog);
    acceleration->addItem(QStringLiteral("Авто: гипервизор хоста / TCG"), QStringLiteral("auto"));
    acceleration->addItem(QStringLiteral("Программная эмуляция TCG"), QStringLiteral("tcg"));
    acceleration->addItem(QStringLiteral("Только аппаратное ускорение"), QStringLiteral("hardware"));

    auto *testMode = new QCheckBox(QStringLiteral("Тестовый режим: временный слой диска, не сохранять изменения"), dialog);
    testMode->setChecked(true);
    auto *network = new QCheckBox(QStringLiteral("Разрешить гостевой NAT-доступ в сеть"), dialog);
    network->setChecked(false);
    auto *wipeAvd = new QCheckBox(QStringLiteral("Сбросить userdata Android AVD (удалит приложения и настройки)"), dialog);
    wipeAvd->setChecked(false);
    auto *persistentAvd = new QCheckBox(QStringLiteral("Сохранять изменения Android AVD между запусками"), dialog);
    persistentAvd->setChecked(false);

    form->addRow(QStringLiteral("Тип гостевой системы"), guest);
    form->addRow(QStringLiteral("Android Virtual Device"), avd);
    form->addRow(QStringLiteral("Загрузочный образ"), isoRow);
    form->addRow(QStringLiteral("UEFI firmware"), firmwareRow);
    form->addRow(QStringLiteral("Виртуальный диск"), diskRow);
    form->addRow(QStringLiteral("Оперативная память"), memory);
    form->addRow(QStringLiteral("Виртуальные CPU"), cpus);
    form->addRow(QStringLiteral("Режим ускорения"), acceleration);
    form->addRow(QString(), testMode);
    form->addRow(QString(), network);
    form->addRow(QString(), wipeAvd);
    form->addRow(QString(), persistentAvd);
    root->addLayout(form);

    auto *status = new QLabel(QStringLiteral("Проверка зависимостей запускается по кнопке «Проверить»."), dialog);
    status->setWordWrap(true);
    root->addWidget(status);

    auto *output = new QTextEdit(dialog);
    output->setReadOnly(true);
    output->setPlaceholderText(QStringLiteral("Здесь появятся сообщения VM-контроллера и serial console."));
    root->addWidget(output, 1);

    auto *buttons = new QHBoxLayout;
    auto *refreshAvds = new QPushButton(QStringLiteral("Обновить список AVD"), dialog);
    auto *doctor = new QPushButton(QStringLiteral("Проверить движки"), dialog);
    auto *start = new QPushButton(QStringLiteral("Запустить гостевую ОС"), dialog);
    auto *stop = new QPushButton(QStringLiteral("Остановить VM"), dialog);
    stop->setEnabled(false);
    buttons->addWidget(refreshAvds);
    buttons->addWidget(createDiskButton);
    buttons->addWidget(doctor);
    buttons->addStretch(1);
    buttons->addWidget(start);
    buttons->addWidget(stop);
    root->addLayout(buttons);

    auto *process = new QProcess(dialog);
    process->setProcessChannelMode(QProcess::MergedChannels);

    const auto appendOutput = [output, status](const QString &text) {
        if (!text.trimmed().isEmpty()) output->append(text.toHtmlEscaped());
        status->setText(QStringLiteral("VM controller: %1").arg(text.trimmed().left(240)));
    };
    QObject::connect(process, &QProcess::readyRead, dialog, [process, appendOutput] {
        appendOutput(QString::fromLocal8Bit(process->readAll()));
    });
    QObject::connect(process,
        QOverload<int, QProcess::ExitStatus>::of(&QProcess::finished),
        dialog, [start, stop, appendOutput](int code, QProcess::ExitStatus state) {
            start->setEnabled(true);
            stop->setEnabled(false);
            appendOutput(state == QProcess::NormalExit
                ? QStringLiteral("VM controller exited with code %1.").arg(code)
                : QStringLiteral("VM controller crashed."));
        });
    QObject::connect(process, &QProcess::errorOccurred, dialog,
        [start, stop, appendOutput](QProcess::ProcessError error) {
            if (error == QProcess::FailedToStart) {
                start->setEnabled(true);
                stop->setEnabled(false);
                appendOutput(QStringLiteral("Не удалось запустить dak-vmctl. Собери desktop-native target или добавь dak-vmctl в PATH."));
            }
        });

    const auto controller = [dialog]() -> QString {
        const QString path = vmControlPath();
        if (path.isEmpty()) {
            QMessageBox::warning(dialog, QStringLiteral("DAK Virtualization Lab"),
                QStringLiteral("Не найден dak-vmctl. Собери target dak-vmctl вместе с DAK Native Desktop."));
            return {};
        }
        return path;
    };

    QObject::connect(refreshAvds, &QPushButton::clicked, dialog,
        [dialog, avd, appendOutput, controller] {
            const QString program = controller();
            if (program.isEmpty()) return;
            QProcess probe;
            probe.setProgram(program);
            probe.setArguments({QStringLiteral("android-list")});
            probe.start();
            if (!probe.waitForStarted(2000) || !probe.waitForFinished(5000)) {
                appendOutput(QStringLiteral("Android Emulator недоступен или не ответил на android-list."));
                return;
            }
            const QString text = QString::fromLocal8Bit(probe.readAllStandardOutput());
            avd->clear();
            const QStringList names = text.split(QRegularExpression(QStringLiteral("[\\r\\n]+")), Qt::SkipEmptyParts);
            for (const QString &name : names) avd->addItem(name.trimmed());
            appendOutput(avd->count() > 0
                ? QStringLiteral("Найдено AVD: %1").arg(avd->count())
                : QStringLiteral("AVD не найдены. Проверь Android SDK и ANDROID_SDK_ROOT."));
        });

    QObject::connect(doctor, &QPushButton::clicked, dialog,
        [process, start, stop, controller, appendOutput] {
            if (process->state() != QProcess::NotRunning) return;
            const QString program = controller();
            if (program.isEmpty()) return;
            process->setProgram(program);
            process->setArguments({QStringLiteral("doctor")});
            start->setEnabled(false);
            stop->setEnabled(true);
            process->start();
            appendOutput(QStringLiteral("Проверка QEMU / Android Emulator…"));
        });

    QObject::connect(start, &QPushButton::clicked, dialog,
        [=] {
            if (process->state() != QProcess::NotRunning) return;
            const QString program = controller();
            if (program.isEmpty()) return;

            QStringList arguments;
            const QString mode = guest->currentData().toString();
            if (mode == QStringLiteral("android")) {
                const QString avdName = avd->currentText().trimmed();
                if (avdName.isEmpty()) {
                    QMessageBox::warning(dialog, QStringLiteral("Android AVD"),
                        QStringLiteral("Сначала выбери или введи имя созданного Android AVD."));
                    return;
                }
                arguments << QStringLiteral("android") << QStringLiteral("--avd") << avdName;
                if (wipeAvd->isChecked()) {
                    const auto choice = QMessageBox::warning(dialog, QStringLiteral("Сброс Android AVD"),
                        QStringLiteral("Это удалит пользовательские данные выбранного Android AVD. Продолжить?"),
                        QMessageBox::Yes | QMessageBox::Cancel, QMessageBox::Cancel);
                    if (choice != QMessageBox::Yes) return;
                    arguments << QStringLiteral("--wipe-data");
                } else if (persistentAvd->isChecked()) {
                    arguments << QStringLiteral("--persistent");
                }
            } else {
                if (iso->text().isEmpty()) {
                    QMessageBox::warning(dialog, QStringLiteral("Загрузочный образ"),
                        QStringLiteral("Выбери ISO-образ гостевой ОС."));
                    return;
                }
                arguments << QStringLiteral("launch")
                          << QStringLiteral("--guest") << mode
                          << QStringLiteral("--iso") << iso->text()
                          << QStringLiteral("--ram") << QString::number(memory->value())
                          << QStringLiteral("--cpus") << QString::number(cpus->value())
                          << QStringLiteral("--accel") << acceleration->currentData().toString();
                if (!disk->text().isEmpty())
                    arguments << QStringLiteral("--disk") << disk->text();
                if (!firmware->text().isEmpty())
                    arguments << QStringLiteral("--firmware") << firmware->text();
                if (network->isChecked()) arguments << QStringLiteral("--network");
                if (!testMode->isChecked()) arguments << QStringLiteral("--persistent");
            }

            output->clear();
            output->append(QStringLiteral("Starting: dak-vmctl %1").arg(arguments.join(QLatin1Char(' '))).toHtmlEscaped());
            process->setProgram(program);
            process->setArguments(arguments);
            start->setEnabled(false);
            stop->setEnabled(true);
            process->start();
        });

    QObject::connect(stop, &QPushButton::clicked, dialog, [process, appendOutput] {
        if (process->state() == QProcess::NotRunning) return;
        appendOutput(QStringLiteral("Stopping VM controller…"));
        process->terminate();
        QTimer::singleShot(2500, process, [process] {
            if (process->state() != QProcess::NotRunning) process->kill();
        });
    });

    QObject::connect(guest, QOverload<int>::of(&QComboBox::currentIndexChanged), dialog,
        [guest, avd, iso, isoButton, firmware, firmwareButton, memory, cpus, acceleration, testMode, network, wipeAvd, persistentAvd, createDiskButton](int) {
            const bool androidMode = guest->currentData().toString() == QStringLiteral("android");
            avd->setEnabled(androidMode);
            iso->setEnabled(!androidMode);
            isoButton->setEnabled(!androidMode);
            firmware->setEnabled(!androidMode);
            firmwareButton->setEnabled(!androidMode);
            memory->setEnabled(!androidMode);
            cpus->setEnabled(!androidMode);
            acceleration->setEnabled(!androidMode);
            testMode->setEnabled(!androidMode);
            network->setEnabled(!androidMode);
            wipeAvd->setEnabled(androidMode);
            persistentAvd->setEnabled(androidMode && !wipeAvd->isChecked());
            createDiskButton->setEnabled(!androidMode);
        });

    QObject::connect(isoButton, &QPushButton::clicked, dialog,
        [iso, dialog] { chooseImage(iso, dialog, QStringLiteral("Выбрать bootable ISO"), QStringLiteral("ISO images (*.iso);;All files (*)")); });
    QObject::connect(firmwareButton, &QPushButton::clicked, dialog,
        [firmware, dialog] { chooseImage(firmware, dialog, QStringLiteral("Выбрать UEFI firmware"), QStringLiteral("Firmware images (*.fd *.bin *.rom);;All files (*)")); });
    QObject::connect(diskButton, &QPushButton::clicked, dialog,
        [disk, dialog] { chooseImage(disk, dialog, QStringLiteral("Выбрать QCOW2 disk image"), QStringLiteral("QCOW2 images (*.qcow2);;All files (*)")); });

    QObject::connect(createDiskButton, &QPushButton::clicked, dialog,
        [disk, dialog, controller, appendOutput] {
            const QString path = QFileDialog::getSaveFileName(dialog,
                QStringLiteral("Создать новый виртуальный диск"), QDir::homePath(),
                QStringLiteral("QCOW2 images (*.qcow2)"));
            if (path.isEmpty()) return;
            bool accepted = false;
            const QString size = QInputDialog::getText(dialog,
                QStringLiteral("Размер виртуального диска"),
                QStringLiteral("Размер (например, 32G или 51200M):"),
                QLineEdit::Normal, QStringLiteral("32G"), &accepted).trimmed();
            if (!accepted) return;
            static const QRegularExpression validSize(QStringLiteral("^[1-9][0-9]{0,3}[MmGgTt]$"));
            if (!validSize.match(size).hasMatch()) {
                QMessageBox::warning(dialog, QStringLiteral("QCOW2"),
                    QStringLiteral("Укажи размер вида 32G, 51200M или 1T."));
                return;
            }
            const QString program = controller();
            if (program.isEmpty()) return;
            const int status = QProcess::execute(program, {
                QStringLiteral("create-disk"), QStringLiteral("--path"), QFileInfo(path).absoluteFilePath(),
                QStringLiteral("--size"), size
            });
            if (status != 0) {
                QMessageBox::warning(dialog, QStringLiteral("QCOW2"),
                    QStringLiteral("Не удалось создать диск. Проверь наличие qemu-img и путь назначения."));
                return;
            }
            disk->setText(QFileInfo(path).absoluteFilePath());
            appendOutput(QStringLiteral("Создан новый виртуальный диск: %1 (%2).").arg(path, size));
        });

    QObject::connect(wipeAvd, &QCheckBox::toggled, dialog,
        [persistentAvd](bool wipe) { persistentAvd->setEnabled(!wipe); });
    const bool androidMode = guest->currentData().toString() == QStringLiteral("android");
    avd->setEnabled(androidMode);
    wipeAvd->setEnabled(androidMode);
    persistentAvd->setEnabled(false);
    createDiskButton->setEnabled(!androidMode);
    dialog->show();
}
