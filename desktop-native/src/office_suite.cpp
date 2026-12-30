#include "office_suite.hpp"

#include <QAbstractItemView>
#include <QByteArray>
#include <QDesktopServices>
#include <QCloseEvent>
#include <QDialog>
#include <QDir>
#include <QFile>
#include <QFileDialog>
#include <QFileInfo>
#include <QFont>
#include <QHeaderView>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QLabel>
#include <QMessageBox>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QSaveFile>
#include <QTabWidget>
#include <QTableWidget>
#include <QTableWidgetItem>
#include <QUrl>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QWidget>

#include <algorithm>
#include <functional>
#include <memory>
#include <utility>

namespace {

constexpr qint64 kMaximumFileBytes = 4 * 1024 * 1024;
constexpr qsizetype kMaximumCsvCells = 10000;
constexpr qsizetype kMaximumCsvFieldCharacters = 256 * 1024;
constexpr qsizetype kMaximumDeckSlides = 200;
constexpr qsizetype kMaximumDeckCharacters = 256 * 1024;

QString normalizedExtension(const QString &extension)
{
    QString value = extension.trimmed().toLower();
    if (value.startsWith(QLatin1Char('.'))) value.remove(0, 1);
    return value;
}

bool readBoundedFile(const QString &path, QByteArray *bytes, QString *error)
{
    const QFileInfo info(path);
    if (!info.exists() || !info.isFile()) {
        if (error) *error = QStringLiteral("The selected path is not a regular file.");
        return false;
    }
    if (info.isSymLink()) {
        if (error) *error = QStringLiteral("Symbolic-link files are not accepted.");
        return false;
    }
    if (info.size() < 0 || info.size() > kMaximumFileBytes) {
        if (error) *error = QStringLiteral("The file exceeds the 4 MiB workspace limit.");
        return false;
    }

    QFile file(path);
    if (!file.open(QIODevice::ReadOnly)) {
        if (error) *error = file.errorString();
        return false;
    }
    const QByteArray payload = file.read(kMaximumFileBytes + 1);
    if (file.error() != QFileDevice::NoError || payload.size() > kMaximumFileBytes) {
        if (error) *error = QStringLiteral("The file could not be read within the configured limit.");
        return false;
    }
    *bytes = payload;
    return true;
}

bool writeAtomicFile(const QString &path, const QByteArray &bytes, QString *error)
{
    if (bytes.size() > kMaximumFileBytes) {
        if (error) *error = QStringLiteral("The output exceeds the 4 MiB workspace limit.");
        return false;
    }
    const QFileInfo info(path);
    if (info.isSymLink()) {
        if (error) *error = QStringLiteral("Refusing to replace a symbolic-link file.");
        return false;
    }
    if (!info.absoluteDir().exists()) {
        if (error) *error = QStringLiteral("The destination directory does not exist.");
        return false;
    }

    QSaveFile file(path);
    file.setDirectWriteFallback(false);
    if (!file.open(QIODevice::WriteOnly)) {
        if (error) *error = file.errorString();
        return false;
    }
    if (file.write(bytes) != bytes.size()) {
        if (error) *error = file.errorString();
        file.cancelWriting();
        return false;
    }
    if (!file.commit()) {
        if (error) *error = file.errorString();
        return false;
    }
    return true;
}

bool decodeUtf8(const QByteArray &bytes, QString *text, QString *error)
{
    QString decoded = QString::fromUtf8(bytes.constData(), bytes.size());
    if (decoded.toUtf8() != bytes) {
        if (error) *error = QStringLiteral("The file is not valid UTF-8 text.");
        return false;
    }
    if (decoded.startsWith(QChar(0xFEFF))) decoded.remove(0, 1);
    *text = decoded;
    return true;
}

QString csvCell(const QTableWidget *table, int row, int column)
{
    const QTableWidgetItem *item = table->item(row, column);
    return item ? item->text() : QString();
}

QVector<QStringList> tableRows(const QTableWidget *table)
{
    int lastRow = table->rowCount() - 1;
    int lastColumn = table->columnCount() - 1;
    while (lastRow >= 0) {
        bool empty = true;
        for (int column = 0; column < table->columnCount(); ++column) {
            if (!csvCell(table, lastRow, column).isEmpty()) {
                empty = false;
                break;
            }
        }
        if (!empty) break;
        --lastRow;
    }
    while (lastColumn >= 0) {
        bool empty = true;
        for (int row = 0; row <= lastRow; ++row) {
            if (!csvCell(table, row, lastColumn).isEmpty()) {
                empty = false;
                break;
            }
        }
        if (!empty) break;
        --lastColumn;
    }

    QVector<QStringList> rows;
    if (lastRow < 0 || lastColumn < 0) return rows;
    rows.reserve(lastRow + 1);
    for (int row = 0; row <= lastRow; ++row) {
        QStringList cells;
        cells.reserve(lastColumn + 1);
        for (int column = 0; column <= lastColumn; ++column) {
            cells.push_back(csvCell(table, row, column));
        }
        rows.push_back(cells);
    }
    return rows;
}

QStringList splitSlides(const QString &text)
{
    QStringList slides;
    QStringList current;
    const QStringList lines = text.split(QLatin1Char('\n'));
    for (const QString &line : lines) {
        if (line.trimmed() == QStringLiteral("---")) {
            slides.push_back(current.join(QLatin1Char('\n')).trimmed());
            current.clear();
        } else {
            current.push_back(line);
        }
    }
    if (!current.isEmpty() || slides.isEmpty()) {
        slides.push_back(current.join(QLatin1Char('\n')).trimmed());
    }
    while (slides.size() > 1 && slides.last().isEmpty()) slides.removeLast();
    return slides;
}

QString expectedSuffix(int index)
{
    switch (index) {
    case 1: return QStringLiteral("csv");
    case 2: return QStringLiteral("json");
    default: return QStringLiteral("md");
    }
}

QString openFilter(int index)
{
    switch (index) {
    case 0: return QStringLiteral("Writer files (*.txt *.md)");
    case 1: return QStringLiteral("CSV workbooks (*.csv)");
    case 2: return QStringLiteral("Mora Office decks (*.json)");
    default: return QStringLiteral("PDF documents (*.pdf)");
    }
}

QString saveFilter(int index)
{
    switch (index) {
    case 0: return QStringLiteral("Markdown (*.md);;Text (*.txt)");
    case 1: return QStringLiteral("CSV (*.csv)");
    case 2: return QStringLiteral("Mora Office deck (*.json)");
    default: return QString();
    }
}

struct OfficeWorkspaceState {
    QString paths[3];
    bool dirty[3] = {false, false, false};
};

class OfficeDialog final : public QDialog {
public:
    explicit OfficeDialog(QWidget *parent) : QDialog(parent) {}

    void setCloseGuard(std::function<bool()> guard)
    {
        closeGuard_ = std::move(guard);
    }

protected:
    void closeEvent(QCloseEvent *event) override
    {
        if (closeGuard_ && !closeGuard_()) {
            event->ignore();
            return;
        }
        QDialog::closeEvent(event);
    }

private:
    std::function<bool()> closeGuard_;
};

OfficeDialog *makeOfficeWindow(QWidget *parent)
{
    auto *dialog = new OfficeDialog(parent);
    dialog->setAttribute(Qt::WA_DeleteOnClose);
    dialog->setWindowTitle(QStringLiteral("Mora Office"));
    dialog->resize(1180, 790);
    dialog->setMinimumSize(820, 600);
    dialog->setStyleSheet(QStringLiteral(
        "QDialog{background:#090b0b;color:#f7f7f2;}"
        "QLabel{color:#f7f7f2;}"
        "QLabel#officeEyebrow{color:#ffd400;font-size:10px;font-weight:800;letter-spacing:2px;}"
        "QLabel#officeMuted{color:#aeb4b2;}"
        "QTabWidget::pane{border:1px solid #343a38;background:#0f1211;}"
        "QTabBar::tab{background:#171b19;color:#d8dedb;padding:11px 18px;border:1px solid #343a38;}"
        "QTabBar::tab:selected{background:#28250f;color:#ffe36b;border-bottom:2px solid #ffd400;}"
        "QPlainTextEdit,QTableWidget{background:#101413;color:#f7f7f2;border:1px solid #414947;"
        "selection-background-color:#66560b;gridline-color:#303734;}"
        "QHeaderView::section{background:#1b211f;color:#e9ece9;padding:7px;border:0;}"
        "QPushButton{background:#222725;color:#f7f7f2;border:1px solid #4e5753;"
        "padding:9px 16px;min-height:18px;font-weight:700;}"
        "QPushButton:hover{border-color:#ffd400;background:#2c312e;}"
        "QPushButton#officePrimary{background:#ffd400;color:#16150d;border-color:#ffd400;}"
        "QPushButton#officePrimary:hover{background:#ffe36b;}"
        "QPushButton:disabled{color:#737b77;background:#171b19;border-color:#303734;}"
    ));
    return dialog;
}

} // namespace

namespace MoraOffice {

bool supportsFileExtension(const QString &workspace, const QString &extension)
{
    const QString kind = workspace.trimmed().toLower();
    const QString suffix = normalizedExtension(extension);
    if (kind == QStringLiteral("writer")) {
        return suffix == QStringLiteral("txt") || suffix == QStringLiteral("md");
    }
    if (kind == QStringLiteral("sheets")) return suffix == QStringLiteral("csv");
    if (kind == QStringLiteral("slides")) return suffix == QStringLiteral("json");
    if (kind == QStringLiteral("pdf-viewer")) return suffix == QStringLiteral("pdf");
    return false;
}

bool decodeCsv(const QByteArray &bytes, QVector<QStringList> *rows, QString *error)
{
    if (rows == nullptr) {
        if (error) *error = QStringLiteral("CSV output pointer is null.");
        return false;
    }
    rows->clear();
    if (bytes.size() > kMaximumFileBytes) {
        if (error) *error = QStringLiteral("CSV input exceeds 4 MiB.");
        return false;
    }

    QString text;
    if (!decodeUtf8(bytes, &text, error)) return false;
    if (text.isEmpty()) return true;

    QStringList row;
    QString field;
    bool inQuotes = false;
    bool afterQuote = false;
    bool rowTouched = false;
    qsizetype cellCount = 0;

    const auto appendCell = [&]() -> bool {
        if (++cellCount > kMaximumCsvCells) {
            if (error) *error = QStringLiteral("CSV input exceeds 10,000 cells.");
            return false;
        }
        row.push_back(field);
        field.clear();
        rowTouched = true;
        return true;
    };
    const auto appendRow = [&]() -> bool {
        if (!appendCell()) return false;
        rows->push_back(row);
        row.clear();
        rowTouched = false;
        return true;
    };

    for (qsizetype index = 0; index < text.size(); ++index) {
        const QChar character = text.at(index);
        if (inQuotes) {
            if (character == QLatin1Char('"')) {
                if (index + 1 < text.size() && text.at(index + 1) == QLatin1Char('"')) {
                    field.append(QLatin1Char('"'));
                    ++index;
                } else {
                    inQuotes = false;
                    afterQuote = true;
                }
            } else {
                field.append(character);
            }
        } else if (afterQuote) {
            if (character == QLatin1Char(',')) {
                if (!appendCell()) return false;
                afterQuote = false;
            } else if (character == QLatin1Char('\n') || character == QLatin1Char('\r')) {
                if (!appendRow()) return false;
                afterQuote = false;
                if (character == QLatin1Char('\r') && index + 1 < text.size()
                    && text.at(index + 1) == QLatin1Char('\n')) {
                    ++index;
                }
            } else {
                if (error) *error = QStringLiteral("Unexpected character after a quoted CSV field.");
                return false;
            }
        } else if (character == QLatin1Char('"')) {
            if (!field.isEmpty()) {
                if (error) *error = QStringLiteral("A quote may only begin an empty CSV field.");
                return false;
            }
            inQuotes = true;
            rowTouched = true;
        } else if (character == QLatin1Char(',')) {
            if (!appendCell()) return false;
        } else if (character == QLatin1Char('\n') || character == QLatin1Char('\r')) {
            if (!appendRow()) return false;
            if (character == QLatin1Char('\r') && index + 1 < text.size()
                && text.at(index + 1) == QLatin1Char('\n')) {
                ++index;
            }
        } else {
            field.append(character);
            rowTouched = true;
        }

        if (field.size() > kMaximumCsvFieldCharacters) {
            if (error) *error = QStringLiteral("A CSV field exceeds 256 Ki characters.");
            return false;
        }
    }

    if (inQuotes) {
        if (error) *error = QStringLiteral("CSV input ends inside a quoted field.");
        return false;
    }
    if (rowTouched || !row.isEmpty() || !field.isEmpty() || afterQuote) {
        if (!appendCell()) return false;
        rows->push_back(row);
    }
    return true;
}

QByteArray encodeCsv(const QVector<QStringList> &rows)
{
    QStringList encodedRows;
    qsizetype cellCount = 0;
    for (const QStringList &row : rows) {
        QStringList encodedCells;
        for (const QString &value : row) {
            if (++cellCount > kMaximumCsvCells || value.size() > kMaximumCsvFieldCharacters) return {};
            QString escaped = value;
            escaped.replace(QStringLiteral("\""), QStringLiteral("\"\""));
            if (value.contains(QLatin1Char(',')) || value.contains(QLatin1Char('"'))
                || value.contains(QLatin1Char('\r')) || value.contains(QLatin1Char('\n'))) {
                escaped = QLatin1Char('"') + escaped + QLatin1Char('"');
            }
            encodedCells.push_back(escaped);
        }
        encodedRows.push_back(encodedCells.join(QLatin1Char(',')));
    }
    const QByteArray output = encodedRows.join(QStringLiteral("\r\n")).toUtf8();
    if (output.size() > kMaximumFileBytes) return {};
    return output;
}

bool decodeDeck(const QByteArray &bytes, QStringList *slides, QString *error)
{
    if (slides == nullptr) {
        if (error) *error = QStringLiteral("Deck output pointer is null.");
        return false;
    }
    slides->clear();
    if (bytes.size() > kMaximumFileBytes) {
        if (error) *error = QStringLiteral("Deck input exceeds 4 MiB.");
        return false;
    }

    QJsonParseError parseError;
    const QJsonDocument document = QJsonDocument::fromJson(bytes, &parseError);
    if (parseError.error != QJsonParseError::NoError || !document.isObject()) {
        if (error) *error = QStringLiteral("The file is not a valid Mora Office JSON deck.");
        return false;
    }
    const QJsonObject object = document.object();
    if (object.value(QStringLiteral("schema")).toString() != QStringLiteral("mora.office.deck/v1")
        || !object.value(QStringLiteral("slides")).isArray()) {
        if (error) *error = QStringLiteral("Unsupported deck schema. Expected mora.office.deck/v1.");
        return false;
    }
    const QJsonArray entries = object.value(QStringLiteral("slides")).toArray();
    if (entries.isEmpty() || entries.size() > kMaximumDeckSlides) {
        if (error) *error = QStringLiteral("A deck must contain 1 to 200 slides.");
        return false;
    }
    qsizetype totalCharacters = 0;
    for (const QJsonValue &entry : entries) {
        if (!entry.isString()) {
            if (error) *error = QStringLiteral("Every deck slide must be a text string.");
            return false;
        }
        const QString value = entry.toString();
        totalCharacters += value.size();
        if (totalCharacters > kMaximumDeckCharacters) {
            if (error) *error = QStringLiteral("Deck text exceeds the configured size limit.");
            return false;
        }
        slides->push_back(value);
    }
    return true;
}

QByteArray encodeDeck(const QStringList &slides)
{
    if (slides.isEmpty() || slides.size() > kMaximumDeckSlides) return {};
    QJsonArray entries;
    qsizetype totalCharacters = 0;
    for (const QString &slide : slides) {
        totalCharacters += slide.size();
        if (totalCharacters > kMaximumDeckCharacters) return {};
        entries.append(slide);
    }
    QJsonObject object;
    object.insert(QStringLiteral("schema"), QStringLiteral("mora.office.deck/v1"));
    object.insert(QStringLiteral("slides"), entries);
    return QJsonDocument(object).toJson(QJsonDocument::Indented);
}

void open(const QString &repositoryRoot, QWidget *parent)
{
    Q_UNUSED(repositoryRoot);

    auto *dialog = makeOfficeWindow(parent);
    auto *layout = new QVBoxLayout(dialog);

    auto *eyebrow = new QLabel(QStringLiteral("MORA  /  PRODUCTIVITY WORKSPACE"), dialog);
    eyebrow->setObjectName(QStringLiteral("officeEyebrow"));
    layout->addWidget(eyebrow);

    auto *heading = new QLabel(QStringLiteral("Mora Office"), dialog);
    QFont headingFont = heading->font();
    headingFont.setPointSize(22);
    headingFont.setWeight(QFont::DemiBold);
    heading->setFont(headingFont);
    layout->addWidget(heading);

    auto *description = new QLabel(
        QStringLiteral("Local-first writing, structured CSV workbooks and slide outlines. "
                       "Unsupported formats remain untouched; this is the first native host slice, not OOXML parity."),
        dialog);
    description->setObjectName(QStringLiteral("officeMuted"));
    description->setWordWrap(true);
    layout->addWidget(description);

    auto *tabs = new QTabWidget(dialog);
    auto *writer = new QPlainTextEdit(tabs);
    writer->setPlaceholderText(QStringLiteral("Write a document or Markdown note…"));
    writer->setLineWrapMode(QPlainTextEdit::WidgetWidth);
    auto *sheets = new QTableWidget(40, 16, tabs);
    sheets->setAlternatingRowColors(true);
    sheets->setSelectionBehavior(QAbstractItemView::SelectItems);
    sheets->setEditTriggers(QAbstractItemView::DoubleClicked | QAbstractItemView::EditKeyPressed
                            | QAbstractItemView::AnyKeyPressed);
    sheets->horizontalHeader()->setSectionResizeMode(QHeaderView::Interactive);
    sheets->verticalHeader()->setSectionResizeMode(QHeaderView::Interactive);
    auto *slides = new QPlainTextEdit(tabs);
    slides->setPlaceholderText(QStringLiteral("Slide 1 title and notes…\n---\nSlide 2 title and notes…"));
    auto *pdf = new QWidget(tabs);
    auto *pdfLayout = new QVBoxLayout(pdf);
    auto *pdfNotice = new QLabel(
        QStringLiteral("PDF viewing can be handed to the system viewer. Editing, signing and verified redaction "
                       "are not enabled until a qualified PDF engine is integrated."),
        pdf);
    pdfNotice->setWordWrap(true);
    pdfLayout->addWidget(pdfNotice);
    auto *openPdf = new QPushButton(QStringLiteral("Open PDF in system viewer…"), pdf);
    pdfLayout->addWidget(openPdf);
    pdfLayout->addStretch(1);

    tabs->addTab(writer, QStringLiteral("Writer · TXT / Markdown"));
    tabs->addTab(sheets, QStringLiteral("Sheets · CSV"));
    tabs->addTab(slides, QStringLiteral("Slides · outline"));
    tabs->addTab(pdf, QStringLiteral("PDF · external viewer"));
    layout->addWidget(tabs, 1);

    auto *toolbar = new QHBoxLayout;
    auto *newButton = new QPushButton(QStringLiteral("New"), dialog);
    auto *openButton = new QPushButton(QStringLiteral("Open…"), dialog);
    auto *saveButton = new QPushButton(QStringLiteral("Save"), dialog);
    saveButton->setObjectName(QStringLiteral("officePrimary"));
    auto *saveAsButton = new QPushButton(QStringLiteral("Save as…"), dialog);
    auto *addRowButton = new QPushButton(QStringLiteral("Add row"), dialog);
    auto *addColumnButton = new QPushButton(QStringLiteral("Add column"), dialog);
    toolbar->addWidget(newButton);
    toolbar->addWidget(openButton);
    toolbar->addStretch(1);
    toolbar->addWidget(addRowButton);
    toolbar->addWidget(addColumnButton);
    toolbar->addWidget(saveAsButton);
    toolbar->addWidget(saveButton);
    layout->addLayout(toolbar);

    auto *status = new QLabel(QStringLiteral("Offline · local files only · 4 MiB per file"), dialog);
    status->setObjectName(QStringLiteral("officeMuted"));
    layout->addWidget(status);

    auto state = std::make_shared<OfficeWorkspaceState>();
    const auto currentBytes = [writer, sheets, slides](int index, QString *error) -> QByteArray {
        if (index == 0) {
            const QByteArray bytes = writer->toPlainText().toUtf8();
            if (bytes.size() > kMaximumFileBytes && error)
                *error = QStringLiteral("Writer document exceeds 4 MiB.");
            return bytes.size() <= kMaximumFileBytes ? bytes : QByteArray();
        }
        if (index == 1) {
            const QVector<QStringList> rows = tableRows(sheets);
            const QByteArray bytes = encodeCsv(rows);
            if (bytes.isEmpty() && !rows.isEmpty() && error)
                *error = QStringLiteral("Workbook exceeds the CSV limits.");
            return bytes;
        }
        const QByteArray bytes = encodeDeck(splitSlides(slides->toPlainText()));
        if (bytes.isEmpty() && error) *error = QStringLiteral("Deck must contain 1 to 200 bounded slides.");
        return bytes;
    };

    auto saveWorkspace = std::make_shared<std::function<bool(int, bool)>>();
    *saveWorkspace = [dialog, state, writer, sheets, slides, status, currentBytes]
                     (int index, bool choosePath) -> bool {
        if (index < 0 || index > 2) return false;
        QString path = state->paths[index];
        if (choosePath || path.isEmpty()) {
            path = QFileDialog::getSaveFileName(
                dialog, QStringLiteral("Save Mora Office file"), path, saveFilter(index));
            if (path.isEmpty()) return false;
            if (QFileInfo(path).suffix().isEmpty()) {
                path += QLatin1Char('.') + expectedSuffix(index);
            }
        }
        const QString workspace = index == 0 ? QStringLiteral("writer")
                                  : index == 1 ? QStringLiteral("sheets")
                                               : QStringLiteral("slides");
        if (!supportsFileExtension(workspace, QFileInfo(path).suffix())) {
            QMessageBox::warning(dialog, QStringLiteral("Unsupported format"),
                QStringLiteral("This workspace only writes its documented native formats. "
                               "DOCX, XLSX and PPTX are not silently rewritten."));
            return false;
        }
        QString error;
        const QByteArray bytes = currentBytes(index, &error);
        if (!error.isEmpty()) {
            QMessageBox::warning(dialog, QStringLiteral("Cannot save"), error);
            return false;
        }
        if (!writeAtomicFile(path, bytes, &error)) {
            QMessageBox::warning(dialog, QStringLiteral("Cannot save"), error);
            return false;
        }
        state->paths[index] = path;
        state->dirty[index] = false;
        dialog->setWindowModified(state->dirty[0] || state->dirty[1] || state->dirty[2]);
        status->setText(QStringLiteral("Saved locally · %1").arg(QFileInfo(path).fileName()));
        return true;
    };

    const auto confirmDiscard = [dialog, state, saveWorkspace](int index) -> bool {
        if (index < 0 || index > 2 || !state->dirty[index]) return true;
        const QMessageBox::StandardButton choice = QMessageBox::warning(
            dialog, QStringLiteral("Unsaved changes"),
            QStringLiteral("This workspace has unsaved changes."),
            QMessageBox::Save | QMessageBox::Discard | QMessageBox::Cancel,
            QMessageBox::Save);
        if (choice == QMessageBox::Cancel) return false;
        if (choice == QMessageBox::Discard) {
            state->dirty[index] = false;
            return true;
        }
        if (choice == QMessageBox::Save) return (*saveWorkspace)(index, false);
        return false;
    };

    dialog->setCloseGuard([confirmDiscard]() {
        for (int index = 0; index < 3; ++index) {
            if (!confirmDiscard(index)) return false;
        }
        return true;
    });

    const auto setDirty = [dialog, tabs, state]() {
        const int index = std::min(tabs->currentIndex(), 2);
        state->dirty[index] = true;
        dialog->setWindowModified(true);
    };
    QObject::connect(writer, &QPlainTextEdit::textChanged, dialog, setDirty);
    QObject::connect(slides, &QPlainTextEdit::textChanged, dialog, setDirty);
    QObject::connect(sheets, &QTableWidget::itemChanged, dialog,
                     [setDirty](QTableWidgetItem *) { setDirty(); });

    const auto openWorkspace = [dialog, writer, sheets, slides, status, state](int index) {
        if (index == 3) {
            const QString path = QFileDialog::getOpenFileName(
                dialog, QStringLiteral("Open PDF"), QString(), openFilter(index));
            if (path.isEmpty()) return;
            if (!supportsFileExtension(QStringLiteral("pdf-viewer"), QFileInfo(path).suffix())) return;
            const QFileInfo info(path);
            if (!info.isFile() || info.isSymLink()) {
                QMessageBox::warning(dialog, QStringLiteral("Cannot open PDF"),
                    QStringLiteral("Only a regular user-selected PDF file can be opened."));
                return;
            }
            if (!QDesktopServices::openUrl(QUrl::fromLocalFile(path))) {
                QMessageBox::warning(dialog, QStringLiteral("Cannot open PDF"),
                    QStringLiteral("The system PDF viewer did not accept this file."));
            } else {
                status->setText(QStringLiteral("Handed off to the system PDF viewer · no edits made"));
            }
            return;
        }
        if (index < 0 || index > 2) return;
        const QString path = QFileDialog::getOpenFileName(
            dialog, QStringLiteral("Open Mora Office file"), QString(), openFilter(index));
        if (path.isEmpty()) return;
        const QString workspace = index == 0 ? QStringLiteral("writer")
                                  : index == 1 ? QStringLiteral("sheets")
                                               : QStringLiteral("slides");
        if (!supportsFileExtension(workspace, QFileInfo(path).suffix())) {
            QMessageBox::warning(dialog, QStringLiteral("Unsupported format"),
                QStringLiteral("This MVP opens TXT/Markdown, CSV and Mora Office JSON decks only."));
            return;
        }

        QByteArray bytes;
        QString error;
        if (!readBoundedFile(path, &bytes, &error)) {
            QMessageBox::warning(dialog, QStringLiteral("Cannot open file"), error);
            return;
        }
        if (index == 0) {
            QString text;
            if (!decodeUtf8(bytes, &text, &error)) {
                QMessageBox::warning(dialog, QStringLiteral("Cannot open document"), error);
                return;
            }
            writer->setPlainText(text);
        } else if (index == 1) {
            QVector<QStringList> rows;
            if (!decodeCsv(bytes, &rows, &error)) {
                QMessageBox::warning(dialog, QStringLiteral("Cannot open workbook"), error);
                return;
            }
            if (rows.size() > 100 || (!rows.isEmpty() && rows.first().size() > 100)) {
                QMessageBox::warning(dialog, QStringLiteral("Cannot open workbook"),
                    QStringLiteral("The desktop grid is limited to 100 rows and 100 columns."));
                return;
            }
            sheets->blockSignals(true);
            sheets->clearContents();
            sheets->setRowCount(std::max(40, static_cast<int>(rows.size())));
            int columnCount = 16;
            for (const QStringList &row : rows)
                columnCount = std::max(columnCount, static_cast<int>(row.size()));
            sheets->setColumnCount(std::max(16, columnCount));
            for (int row = 0; row < rows.size(); ++row) {
                for (int column = 0; column < rows.at(row).size(); ++column) {
                    sheets->setItem(row, column, new QTableWidgetItem(rows.at(row).at(column)));
                }
            }
            sheets->blockSignals(false);
        } else {
            QStringList values;
            if (!decodeDeck(bytes, &values, &error)) {
                QMessageBox::warning(dialog, QStringLiteral("Cannot open deck"), error);
                return;
            }
            slides->setPlainText(values.join(QStringLiteral("\n---\n")));
        }
        state->paths[index] = path;
        state->dirty[index] = false;
        dialog->setWindowModified(state->dirty[0] || state->dirty[1] || state->dirty[2]);
        status->setText(QStringLiteral("Opened locally · %1").arg(QFileInfo(path).fileName()));
    };

    QObject::connect(addRowButton, &QPushButton::clicked, dialog,
                     [dialog, sheets, state, status]() {
        if (sheets->rowCount() >= 100) {
            status->setText(QStringLiteral("Maximum of 100 rows reached"));
            return;
        }
        sheets->insertRow(sheets->rowCount());
        state->dirty[1] = true;
        dialog->setWindowModified(true);
        status->setText(QStringLiteral("Workbook changed · local CSV draft"));
    });
    QObject::connect(addColumnButton, &QPushButton::clicked, dialog,
                     [dialog, sheets, state, status]() {
        if (sheets->columnCount() >= 100) {
            status->setText(QStringLiteral("Maximum of 100 columns reached"));
            return;
        }
        sheets->insertColumn(sheets->columnCount());
        state->dirty[1] = true;
        dialog->setWindowModified(true);
        status->setText(QStringLiteral("Workbook changed · local CSV draft"));
    });
    QObject::connect(openPdf, &QPushButton::clicked, dialog, [openWorkspace]() { openWorkspace(3); });
    QObject::connect(newButton, &QPushButton::clicked, dialog,
                     [dialog, tabs, writer, sheets, slides, status, state, confirmDiscard]() {
        const int index = tabs->currentIndex();
        if (index < 0 || index > 2 || !confirmDiscard(index)) return;
        if (index == 0) writer->clear();
        else if (index == 1) sheets->clearContents();
        else slides->clear();
        state->paths[index].clear();
        state->dirty[index] = false;
        dialog->setWindowModified(state->dirty[0] || state->dirty[1] || state->dirty[2]);
        status->setText(QStringLiteral("New local workspace"));
    });
    QObject::connect(openButton, &QPushButton::clicked, dialog,
                     [tabs, confirmDiscard, openWorkspace]() {
        const int index = tabs->currentIndex();
        if (index < 0 || (index > 2 && index != 3)) return;
        if (index <= 2 && !confirmDiscard(index)) return;
        openWorkspace(index);
    });
    QObject::connect(saveButton, &QPushButton::clicked, dialog,
                     [tabs, saveWorkspace]() { (*saveWorkspace)(tabs->currentIndex(), false); });
    QObject::connect(saveAsButton, &QPushButton::clicked, dialog,
                     [tabs, saveWorkspace]() { (*saveWorkspace)(tabs->currentIndex(), true); });
    QObject::connect(tabs, &QTabWidget::currentChanged, dialog,
                     [newButton, saveButton, saveAsButton](int index) {
        newButton->setEnabled(index <= 2);
        saveButton->setEnabled(index <= 2);
        saveAsButton->setEnabled(index <= 2);
    });

    dialog->show();
}

} // namespace MoraOffice
