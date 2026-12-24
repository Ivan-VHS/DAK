#include "repository_catalog.hpp"
#include "repository_workspace_window.hpp"

#include <QApplication>
#include <QCoreApplication>
#include <QFile>
#include <QJsonDocument>
#include <QMessageBox>
#include <QStyleFactory>

#include <utility>

int main(int argc, char **argv)
{
    Q_INIT_RESOURCE(repository_workspace);
    QApplication app(argc, argv);
    QCoreApplication::setApplicationName(QStringLiteral("DAK Repository Workspace"));
    QCoreApplication::setOrganizationName(QStringLiteral("Ivan-VHS"));
    QCoreApplication::setApplicationVersion(QStringLiteral(DAK_REPOSITORY_WORKSPACE_VERSION));
    app.setStyle(QStyleFactory::create(QStringLiteral("Fusion")));

    QFile catalogFile(QStringLiteral(":/repository-workspace/repositories.json"));
    if (!catalogFile.open(QIODevice::ReadOnly)) {
        QMessageBox::critical(nullptr, QStringLiteral("Repository Workspace"),
            QStringLiteral("The bundled catalog could not be opened."));
        return 1;
    }
    QVector<RepositoryEntry> repositories;
    QString error;
    if (!RepositoryCatalog::parse(catalogFile.readAll(), &repositories, &error)) {
        QMessageBox::critical(nullptr, QStringLiteral("Repository Workspace"), error);
        return 1;
    }

    QFile tokensFile(QStringLiteral(":/repository-workspace/native-application-2026.tokens.json"));
    if (!tokensFile.open(QIODevice::ReadOnly)) {
        QMessageBox::critical(nullptr, QStringLiteral("Repository Workspace"),
            QStringLiteral("The canonical native design-token contract could not be opened."));
        return 1;
    }
    QJsonParseError parseError;
    const QJsonDocument tokens = QJsonDocument::fromJson(tokensFile.readAll(), &parseError);
    if (parseError.error != QJsonParseError::NoError || !tokens.isObject()) {
        QMessageBox::critical(nullptr, QStringLiteral("Repository Workspace"),
            QStringLiteral("The native design-token file is invalid JSON."));
        return 1;
    }

    RepositoryWorkspaceWindow window(std::move(repositories), tokens.object());
    window.show();
    return app.exec();
}
