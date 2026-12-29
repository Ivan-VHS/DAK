#pragma once

#include <QDialog>
#include <QString>

#include "generator.hpp"
#include "one_knob.hpp"

#include <vector>

class QComboBox;
class QDial;
class QDoubleSpinBox;
class QLabel;
class QPushButton;
class QTableWidget;

namespace ventu {

class WaveformView;

class OneKnobDialog final : public QDialog {
public:
    explicit OneKnobDialog(QWidget* parent = nullptr);

private:
    void loadSource();
    void removeSelectedStems();
    void rebuildStemTable();
    bool syncStemControls();
    void processSource();
    void exportProcessed();
    void toggleWaveform();
    void refreshMetrics();
    void setStatus(const QString& text, bool warning = false);
    void invalidateProcessed();

    std::vector<OneKnobStem> stems_;
    AudioBuffer source_;
    AudioBuffer processed_;
    OneKnobReport lastReport_;
    bool hasSource_{false};
    bool hasProcessed_{false};
    bool showOriginal_{true};
    QString sourcePath_;

    QDial* amountDial_{};
    QComboBox* profileBox_{};
    QDoubleSpinBox* targetLufsSpin_{};
    QDoubleSpinBox* ceilingSpin_{};
    QLabel* amountValue_{};
    QLabel* statusLabel_{};
    QLabel* inputLufsLabel_{};
    QLabel* outputLufsLabel_{};
    QLabel* truePeakLabel_{};
    QLabel* gainReductionLabel_{};
    QLabel* stemSummaryLabel_{};
    QTableWidget* stemTable_{};
    QPushButton* removeStemButton_{};
    QPushButton* processButton_{};
    QPushButton* exportButton_{};
    QPushButton* compareButton_{};
    WaveformView* waveformView_{};
};

} // namespace ventu
