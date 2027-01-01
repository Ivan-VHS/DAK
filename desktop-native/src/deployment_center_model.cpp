#include "deployment_center_model.hpp"

#include <QDir>
#include <QFileInfo>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QRegularExpression>
#include <QSet>

#include <utility>

namespace dak::deployment {
namespace {

const qsizetype kMaximumBootOutput = 1024 * 1024;
const qsizetype kMaximumPackageCatalog = 2 * 1024 * 1024;
const qsizetype kMaximumPackageCount = 512;

QString normalizedBootId(const QString &value)
{
    return value.trimmed().toUpper();
}

bool boundedText(const QString &value, qsizetype maximum)
{
    return value.size() <= maximum;
}

QString safeText(const QJsonValue &value, qsizetype maximum)
{
    if (!value.isString()) {
        return {};
    }

    const QString result = value.toString().trimmed();
    return boundedText(result, maximum) ? result : QString();
}

bool validPackageId(const QString &id)
{
    static const QRegularExpression expression(
        QStringLiteral("^[a-z0-9][a-z0-9._-]{0,63}$"));
    return expression.match(id).hasMatch();
}

} // namespace

bool isValidEfiBootId(const QString &id)
{
    static const QRegularExpression expression(QStringLiteral("^[0-9A-Fa-f]{4}$"));
    return expression.match(id.trimmed()).hasMatch();
}

BootInventory parseEfiBootManagerOutput(
    const QString &output,
    bool commandAvailable,
    bool uefiSession)
{
    BootInventory inventory;
    inventory.supported = commandAvailable;
    inventory.uefi = uefiSession;

    if (!commandAvailable) {
        inventory.error = QStringLiteral("efibootmgr is not installed.");
        return inventory;
    }
    if (!uefiSession) {
        inventory.error = QStringLiteral("The current session was not started through UEFI.");
        return inventory;
    }
    if (!boundedText(output, kMaximumBootOutput)) {
        inventory.error = QStringLiteral("Boot inventory exceeded the one-megabyte safety limit.");
        return inventory;
    }

    static const QRegularExpression currentExpression(
        QStringLiteral("^BootCurrent:\\s*([0-9A-Fa-f]{4})\\s*$"));
    static const QRegularExpression nextExpression(
        QStringLiteral("^BootNext:\\s*([0-9A-Fa-f]{4})\\s*$"));
    static const QRegularExpression orderExpression(
        QStringLiteral("^BootOrder:\\s*([0-9A-Fa-f,]+)\\s*$"));
    static const QRegularExpression entryExpression(
        QStringLiteral("^Boot([0-9A-Fa-f]{4})(\\*)?\\s+(.+?)\\s*$"));

    QSet<QString> seenIds;
    const QStringList lines = output.split(QLatin1Char('\n'), Qt::SkipEmptyParts);
    if (lines.size() > 4096) {
        inventory.error = QStringLiteral("Boot inventory contains too many lines.");
        return inventory;
    }

    for (const QString &rawLine : lines) {
        const QString line = rawLine.trimmed();
        if (line.isEmpty()) {
            continue;
        }

        auto currentMatch = currentExpression.match(line);
        if (currentMatch.hasMatch()) {
            inventory.bootCurrent = normalizedBootId(currentMatch.captured(1));
            continue;
        }

        auto nextMatch = nextExpression.match(line);
        if (nextMatch.hasMatch()) {
            inventory.bootNext = normalizedBootId(nextMatch.captured(1));
            continue;
        }

        auto orderMatch = orderExpression.match(line);
        if (orderMatch.hasMatch()) {
            const QStringList rawIds = orderMatch.captured(1).split(QLatin1Char(','));
            QStringList accepted;
            for (const QString &rawId : rawIds) {
                const QString id = normalizedBootId(rawId);
                if (isValidEfiBootId(id) && !accepted.contains(id)) {
                    accepted.push_back(id);
                }
            }
            inventory.bootOrder = accepted;
            continue;
        }

        const auto entryMatch = entryExpression.match(line);
        if (!entryMatch.hasMatch()) {
            continue;
        }

        const QString id = normalizedBootId(entryMatch.captured(1));
        const QString label = entryMatch.captured(3).trimmed();
        if (!isValidEfiBootId(id) || label.isEmpty()
            || !boundedText(label, 512) || seenIds.contains(id)) {
            continue;
        }

        seenIds.insert(id);
        inventory.entries.push_back({
            id,
            label,
            !entryMatch.captured(2).isEmpty()
        });
    }

    inventory.validOutput = !inventory.entries.isEmpty();
    if (!inventory.validOutput) {
        inventory.error = QStringLiteral(
            "efibootmgr returned no usable Boot#### entries. No firmware setting can be changed.");
    }
    return inventory;
}

bool canSelectNextBoot(const BootInventory &inventory, const QString &id)
{
    if (!inventory.supported || !inventory.uefi || !inventory.validOutput
        || !isValidEfiBootId(id)) {
        return false;
    }

    const QString normalized = normalizedBootId(id);
    for (const BootEntry &entry : inventory.entries) {
        if (entry.id == normalized && !entry.label.isEmpty()) {
            return true;
        }
    }
    return false;
}

QStringList argumentsForNextBoot(const QString &id)
{
    if (!isValidEfiBootId(id)) {
        return {};
    }
    return {
        QStringLiteral("--bootnext"),
        normalizedBootId(id)
    };
}

bool isSafeRepositoryRelativePath(const QString &path)
{
    const QString normalized = QDir::fromNativeSeparators(path.trimmed());
    if (normalized.isEmpty() || normalized.size() > 512
        || normalized.startsWith(QLatin1Char('/'))
        || normalized.contains(QLatin1Char(':'))
        || QDir::isAbsolutePath(normalized)) {
        return false;
    }

    const QStringList segments = normalized.split(QLatin1Char('/'), Qt::SkipEmptyParts);
    if (segments.isEmpty()) {
        return normalized == QStringLiteral(".");
    }
    for (const QString &segment : segments) {
        if (segment == QStringLiteral("..")
            || (segment == QStringLiteral(".") && segments.size() > 1)
            || segment.contains(QChar::Null)) {
            return false;
        }
    }
    return true;
}

QVector<PackageInfo> parsePackageCatalog(const QByteArray &json, QString *error)
{
    if (error != nullptr) {
        error->clear();
    }
    if (json.isEmpty() || json.size() > kMaximumPackageCatalog) {
        if (error != nullptr) {
            *error = QStringLiteral("Package catalog is empty or exceeds two megabytes.");
        }
        return {};
    }

    QJsonParseError parseError;
    const QJsonDocument document = QJsonDocument::fromJson(json, &parseError);
    if (parseError.error != QJsonParseError::NoError || !document.isObject()) {
        if (error != nullptr) {
            *error = QStringLiteral("Package catalog is not a valid JSON object: %1")
                .arg(parseError.errorString());
        }
        return {};
    }

    const QJsonObject root = document.object();
    if (!root.value(QStringLiteral("schema_version")).isDouble()
        || root.value(QStringLiteral("schema_version")).toInt(-1) != 1
        || !root.value(QStringLiteral("packages")).isArray()) {
        if (error != nullptr) {
            *error = QStringLiteral("Unsupported package catalog schema.");
        }
        return {};
    }

    const QJsonArray entries = root.value(QStringLiteral("packages")).toArray();
    if (entries.size() > kMaximumPackageCount) {
        if (error != nullptr) {
            *error = QStringLiteral("Package catalog exceeds the 512-entry limit.");
        }
        return {};
    }

    QVector<PackageInfo> result;
    result.reserve(entries.size());
    QSet<QString> seenIds;

    for (qsizetype index = 0; index < entries.size(); ++index) {
        if (!entries.at(index).isObject()) {
            if (error != nullptr) {
                *error = QStringLiteral("Package entry %1 is not an object.").arg(index);
            }
            return {};
        }

        const QJsonObject object = entries.at(index).toObject();
        PackageInfo package;
        package.id = safeText(object.value(QStringLiteral("id")), 64);
        package.name = safeText(object.value(QStringLiteral("name")), 160);
        package.type = safeText(object.value(QStringLiteral("type")), 48);
        package.description = safeText(object.value(QStringLiteral("description")), 1024);
        package.declaredInstallable =
            object.value(QStringLiteral("installable")).toBool(false);

        if (!validPackageId(package.id) || package.name.isEmpty()
            || package.type.isEmpty() || seenIds.contains(package.id)) {
            if (error != nullptr) {
                *error = QStringLiteral("Package entry %1 has an invalid or duplicate identity.")
                    .arg(index);
            }
            return {};
        }
        seenIds.insert(package.id);

        const QJsonObject build = object.value(QStringLiteral("build")).toObject();
        if (!build.isEmpty()) {
            package.buildSystem = safeText(build.value(QStringLiteral("system")), 48);
            package.buildTarget = safeText(build.value(QStringLiteral("target")), 128);
            package.sourceDirectory = safeText(build.value(QStringLiteral("source_dir")), 256);
            if (!package.sourceDirectory.isEmpty()
                && !isSafeRepositoryRelativePath(package.sourceDirectory)) {
                if (error != nullptr) {
                    *error = QStringLiteral("Package %1 contains an unsafe source path.")
                        .arg(package.id);
                }
                return {};
            }
        }

        // The current catalog contains build recipes, not signed install artifacts.
        // Do not infer installability from the presence of a CMake target.
        const QJsonObject artifact = object.value(QStringLiteral("artifact")).toObject();
        const QString artifactPath = safeText(artifact.value(QStringLiteral("path")), 512);
        const QString artifactHash = safeText(artifact.value(QStringLiteral("sha256")), 64);
        package.hasPublishedArtifact =
            !artifactPath.isEmpty()
            && isSafeRepositoryRelativePath(artifactPath)
            && QRegularExpression(QStringLiteral("^[0-9a-fA-F]{64}$"))
                .match(artifactHash).hasMatch();

        result.push_back(std::move(package));
    }

    return result;
}

QString findInstallerLauncher(const QString &repositoryRoot)
{
    const QStringList candidates = {
        QStringLiteral("/usr/bin/duck-installer"),
        QDir(repositoryRoot).filePath(QStringLiteral("tools/installer/duck-installer"))
    };

    for (const QString &candidate : candidates) {
        const QFileInfo info(candidate);
        if (!info.exists() || !info.isFile() || info.isSymLink()) {
            continue;
        }

        const QString canonical = info.canonicalFilePath();
        if (canonical.isEmpty()) {
            continue;
        }

        if (candidate.startsWith(QDir(repositoryRoot).absolutePath())) {
            const QString relative = QDir(repositoryRoot).relativeFilePath(canonical);
            if (relative == QStringLiteral("..")
                || relative.startsWith(QStringLiteral("../"))
                || QDir::isAbsolutePath(relative)) {
                continue;
            }
        }

        return canonical;
    }

    return {};
}

} // namespace dak::deployment
