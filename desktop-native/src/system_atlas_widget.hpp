#pragma once

#include <QHash>
#include <QString>
#include <QStringList>
#include <QVector>
#include <QWidget>

class QGraphicsPathItem;
class QGraphicsPolygonItem;
class QGraphicsRectItem;
class QGraphicsScene;
class QGraphicsView;
class QLabel;
class QListWidget;
class QPlainTextEdit;

class SystemAtlasWidget final : public QWidget {
public:
    explicit SystemAtlasWidget(const QString &repositoryRoot, QWidget *parent = nullptr);

    bool isValid() const noexcept;
    QString errorString() const;
    int domainCount() const noexcept;
    int dependencyCount() const noexcept;

private:
    struct Domain {
        int number = 0;
        QString id;
        QString title;
        QString maturity;
        QString currentBoundary;
        QString nextGate;
        QStringList dependencies;
        QStringList evidence;
        QStringList verification;
        QStringList acceptance;
        int depth = 0;
    };

    struct EdgeItem {
        QString from;
        QString to;
        QGraphicsPathItem *path = nullptr;
        QGraphicsPolygonItem *arrow = nullptr;
    };

    bool loadRoadmap();
    bool isSafeRepositoryPath(const QString &path) const;
    void buildUi();
    void buildUnavailableUi();
    void renderGraph();
    void updateSelection();
    void selectDomain(const QString &domainId);
    void updateInspector(const Domain &domain);
    void updateHighlighting(const QString &selectedId);
    void openRepositoryPath(const QString &path);
    QString maturityLabel(const QString &maturity) const;
    const Domain *findDomain(const QString &domainId) const;

    QString repositoryRoot_;
    QString error_;
    QString roadmapUpdated_;
    QVector<Domain> domains_;
    QHash<QString, int> domainIndex_;
    int dependencyCount_ = 0;

    QGraphicsScene *scene_ = nullptr;
    QGraphicsView *graphView_ = nullptr;
    QLabel *summaryLabel_ = nullptr;
    QLabel *domainTitle_ = nullptr;
    QLabel *maturityLabel_ = nullptr;
    QPlainTextEdit *boundaryText_ = nullptr;
    QPlainTextEdit *nextGateText_ = nullptr;
    QPlainTextEdit *acceptanceText_ = nullptr;
    QListWidget *relationsList_ = nullptr;
    QListWidget *evidenceList_ = nullptr;
    QListWidget *verificationList_ = nullptr;

    QHash<QString, QGraphicsRectItem *> nodes_;
    QVector<EdgeItem> edges_;
};
