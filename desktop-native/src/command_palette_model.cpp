#include "command_palette_model.hpp"

#include <QRegularExpression>
#include <QStringList>

#include <algorithm>

namespace {
QString normalizeText(const QString &value)
{
    return value.normalized(QString::NormalizationForm_KC).toCaseFolded().trimmed();
}

int scoreField(
    const QString &field,
    const QString &needle,
    int exactScore,
    int prefixScore,
    int containsScore,
    int fuzzyScore)
{
    if (field.isEmpty() || needle.isEmpty()) return -1;
    if (field == needle) return exactScore;
    if (field.startsWith(needle)) return prefixScore;

    const qsizetype position = field.indexOf(needle);
    if (position >= 0) {
        const int offsetPenalty = static_cast<int>(std::min<qsizetype>(position, 60));
        return containsScore - offsetPenalty * 2;
    }

    if (needle.size() < 3) return -1;

    qsizetype cursor = 0;
    qsizetype firstMatch = -1;
    int gaps = 0;
    for (const QChar character : needle) {
        const qsizetype found = field.indexOf(character, cursor);
        if (found < 0) return -1;
        if (firstMatch < 0) firstMatch = found;
        if (found > cursor) {
            gaps += static_cast<int>(found - cursor);
        }
        cursor = found + 1;
    }

    const int gapPenalty = std::min(gaps, 40);
    const int startPenalty = static_cast<int>(std::min<qsizetype>(firstMatch, 10)) * 2;
    return fuzzyScore - gapPenalty - startPenalty;
}

int bestTokenScore(const CommandPaletteEntry &entry, const QString &token)
{
    const QString title = normalizeText(entry.title);
    const QString category = normalizeText(entry.category);
    const QString keywords = normalizeText(entry.keywords);
    const QString description = normalizeText(entry.description);
    const QString id = normalizeText(entry.id).replace(QLatin1Char('.'), QLatin1Char(' '));

    return std::max({
        scoreField(title, token, 1400, 1080, 820, 190),
        scoreField(keywords, token, 680, 560, 450, 100),
        scoreField(id, token, 520, 380, 270, 70),
        scoreField(category, token, 430, 340, 260, 45),
        scoreField(description, token, 230, 170, 120, 20)
    });
}
}

QVector<CommandPaletteMatch> searchCommandPalette(
    const QVector<CommandPaletteEntry> &entries,
    const QString &query,
    int limit)
{
    QVector<CommandPaletteMatch> matches;
    if (limit <= 0) return matches;

    const QString normalizedQuery = normalizeText(query);
    const QStringList tokens = normalizedQuery.split(
        QRegularExpression(QStringLiteral("\\s+")),
        Qt::SkipEmptyParts);

    for (const CommandPaletteEntry &entry : entries) {
        int totalScore = 0;
        bool matchesEveryToken = true;

        for (const QString &token : tokens) {
            const int tokenScore = bestTokenScore(entry, token);
            if (tokenScore < 0) {
                matchesEveryToken = false;
                break;
            }
            totalScore += tokenScore;
        }

        if (matchesEveryToken) {
            matches.push_back({entry, totalScore});
        }
    }

    if (!tokens.isEmpty()) {
        std::stable_sort(matches.begin(), matches.end(),
            [](const CommandPaletteMatch &left, const CommandPaletteMatch &right) {
                return left.score > right.score;
            });
    }

    if (matches.size() > limit) matches.resize(limit);
    return matches;
}
