#include "office_suite.hpp"

#include <QCoreApplication>
#include <QVector>

#include <iostream>

namespace {

int fail(const char *message)
{
    std::cerr << message << '\n';
    return 1;
}

} // namespace

int main(int argc, char *argv[])
{
    QCoreApplication app(argc, argv);
    Q_UNUSED(app);

    if (!MoraOffice::supportsFileExtension(QStringLiteral("writer"), QStringLiteral(".md"))
        || !MoraOffice::supportsFileExtension(QStringLiteral("writer"), QStringLiteral("txt"))
        || !MoraOffice::supportsFileExtension(QStringLiteral("sheets"), QStringLiteral("csv"))
        || !MoraOffice::supportsFileExtension(QStringLiteral("slides"), QStringLiteral("json"))) {
        return fail("Office workspace format allowlist rejected a supported format.");
    }
    for (const auto &entry : {
             qMakePair(QStringLiteral("writer"), QStringLiteral("docx")),
             qMakePair(QStringLiteral("sheets"), QStringLiteral("xlsx")),
             qMakePair(QStringLiteral("slides"), QStringLiteral("pptx")),
             qMakePair(QStringLiteral("writer"), QStringLiteral("exe"))}) {
        if (MoraOffice::supportsFileExtension(entry.first, entry.second)) {
            return fail("Office workspace format allowlist accepted an unsupported format.");
        }
    }

    const QByteArray csv = "name,description,quoted\r\n"
                           "Duck,\"A comma, inside\",\"say \"\"hello\"\"\"\r\n"
                           "note,\"multi-line\ncell\",tail";
    QVector<QStringList> rows;
    QString error;
    if (!MoraOffice::decodeCsv(csv, &rows, &error)) {
        std::cerr << error.toStdString() << '\n';
        return fail("CSV parser rejected valid quoted fields.");
    }
    if (rows.size() != 3 || rows.at(1).at(1) != QStringLiteral("A comma, inside")
        || rows.at(1).at(2) != QStringLiteral("say \"hello\"")
        || rows.at(2).at(1) != QStringLiteral("multi-line\ncell")) {
        return fail("CSV parser changed a field value or row boundary.");
    }

    QVector<QStringList> decodedAgain;
    if (!MoraOffice::decodeCsv(MoraOffice::encodeCsv(rows), &decodedAgain, &error)
        || decodedAgain != rows) {
        return fail("CSV export/import round trip was not deterministic.");
    }

    if (MoraOffice::decodeCsv(QByteArray("a,\"unterminated"), &decodedAgain, &error)) {
        return fail("CSV parser accepted an unterminated quoted field.");
    }
    if (MoraOffice::decodeCsv(QByteArray("a\"b,c"), &decodedAgain, &error)) {
        return fail("CSV parser accepted a quote in an unquoted field.");
    }

    QByteArray excessiveCsv;
    excessiveCsv.fill(',', 10000);
    if (MoraOffice::decodeCsv(excessiveCsv, &decodedAgain, &error)) {
        return fail("CSV parser accepted more than 10,000 cells.");
    }
    if (MoraOffice::decodeCsv(QByteArray::fromHex("fffe"), &decodedAgain, &error)) {
        return fail("CSV parser accepted invalid UTF-8 input.");
    }

    const QStringList slides{QStringLiteral("Title\nFirst section"),
                             QStringLiteral("Second slide\nNotes")};
    QStringList restoredSlides;
    if (!MoraOffice::decodeDeck(MoraOffice::encodeDeck(slides), &restoredSlides, &error)
        || restoredSlides != slides) {
        return fail("Mora Office deck JSON round trip failed.");
    }
    if (MoraOffice::decodeDeck(QByteArray("{\"schema\":\"unknown\",\"slides\":[]}"),
                               &restoredSlides, &error)) {
        return fail("Deck parser accepted an unknown schema.");
    }

    std::cout << "Mora Office native workspace contracts passed.\n";
    return 0;
}
