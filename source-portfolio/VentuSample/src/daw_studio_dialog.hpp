#pragma once

#include "daw_engine.hpp"

#include <QDialog>
#include <QPoint>
#include <QWidget>

#include <cstdint>
#include <vector>

class QCheckBox;
class QCloseEvent;
class QMouseEvent;
class QPaintEvent;
class QComboBox;
class QDoubleSpinBox;
class QLabel;
class QListWidget;
class QPushButton;
class QScrollArea;

namespace ventu {

class DawTimelineWidget final : public QWidget {
    Q_OBJECT
public:
    explicit DawTimelineWidget(QWidget* parent = nullptr);
    void setProject(daw::Project* project);
    void setSelection(int trackIndex, int clipKind, int clipIndex);
    QSize sizeHint() const override;

signals:
    void selectionChanged(int trackIndex, int clipKind, int clipIndex);
    void editAboutToStart();
    void projectEdited();
    void clipActivated(int trackIndex, int clipKind, int clipIndex);

protected:
    void closeEvent(QCloseEvent* event) override;
    void paintEvent(QPaintEvent* event) override;
    void mousePressEvent(QMouseEvent* event) override;
    void mouseMoveEvent(QMouseEvent* event) override;
    void mouseReleaseEvent(QMouseEvent* event) override;
    void mouseDoubleClickEvent(QMouseEvent* event) override;

private:
    QRect clipRectangle(int trackIndex, int clipKind, int clipIndex) const;
    std::uint64_t clipLengthTicks(int trackIndex, int clipKind, int clipIndex) const;
    std::uint64_t clipStartTick(int trackIndex, int clipKind, int clipIndex) const;
    void moveSelectedClip(std::uint64_t nextTick);

    daw::Project* project_{};
    int selectedTrackIndex_{-1};
    int selectedClipKind_{-1};
    int selectedClipIndex_{-1};
    int dragStartX_{0};
    std::uint64_t dragOriginalTick_{0u};
    bool dragging_{false};
    bool dragChanged_{false};
};

class DawStudioDialog final : public QDialog {
    Q_OBJECT
public:
    explicit DawStudioDialog(QWidget* parent = nullptr);

private:
    void buildUi();
    void rebuildTimeline();
    void updateInspector();
    void updateStatus(const QString& message = {});
    void pushUndoSnapshot();
    void undo();
    void redo();
    void newProject();
    void addTrack(daw::TrackKind kind);
    void importAudio();
    void addMidiClip();
    void editSelectedMidiClip();
    void addEffect();
    void editSelectedEffect();
    void removeSelectedEffect();
    void addAutomationPoint();
    void removeSelection();
    void saveProject();
    void openProject();
    void renderMixdown();
    void exportMidi();
    void chooseTempo();
    void selectClip(int trackIndex, int clipKind, int clipIndex);
    void markChanged(const QString& message);

    daw::Project project_;
    std::vector<daw::Project> undoStack_;
    std::vector<daw::Project> redoStack_;
    DawTimelineWidget* timeline_{};
    QScrollArea* timelineScroll_{};
    QLabel* selectedItemLabel_{};
    QLabel* statusLabel_{};
    QListWidget* insertsList_{};
    QPushButton* editFxButton_{};
    QPushButton* removeFxButton_{};
    QDoubleSpinBox* tempoBox_{};
    QComboBox* sampleRateBox_{};
    QDoubleSpinBox* gainBox_{};
    QDoubleSpinBox* panBox_{};
    QCheckBox* muteCheck_{};
    QCheckBox* soloCheck_{};
    QPushButton* undoButton_{};
    QPushButton* redoButton_{};
    int selectedTrackIndex_{-1};
    int selectedClipKind_{-1};
    int selectedClipIndex_{-1};
    QString projectPath_;
    bool updatingInspector_{false};
    bool dirty_{false};
};

} // namespace ventu
