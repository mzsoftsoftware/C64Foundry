#pragma once

#include <QWidget>
#include <QSharedPointer>

#include "Emulator/EmulatorResponse.h"
#include "Emulator/EmulatorTypes.h"
#include "Storage/PRG/C64PRGFile.h"

class EmulatorController;

namespace Ui {
class EmulatorControlWidget;
}


class EmulatorControlWidget : public QWidget
{
    Q_OBJECT

public:
    explicit EmulatorControlWidget(QWidget* parent = nullptr);
    ~EmulatorControlWidget();

    void setController(EmulatorController* ptrController);

private slots:
    void on_toolButton_Power_clicked();
    void on_toolButton_Pause_clicked();
    void on_toolButton_SoftReset_clicked();
    void on_toolButton_HardReset_clicked();
    void on_comboBox_Speed_currentIndexChanged(int index);
    void onSpeedChanged(quint8 speed);

    void setState(Emulator::State state);
    void onStatisticsChanged(quint64 cycles, quint64 currentCyclesPerSecond, quint64 averageCyclesPerSecond);

    void on_toolButton_LoadPRG_clicked();
    void onProgramLoaded(QSharedPointer<EmulatorResponse> response);

private:
    enum class LoadOperation
    {
        None,
        PauseBeforeLoad,
        LoadProgram,
        ResumeAfterLoad
    };

    void setupSpeedComboBox();

private:
    Ui::EmulatorControlWidget* ui;

    EmulatorController* m_ptrController = nullptr;
    Emulator::State m_emulatorState = Emulator::State::PoweredOff;

    EmulatorRequest::RequestId m_loadProgramRequestId = 0;
    LoadOperation m_loadOperation = LoadOperation::None;

    bool m_bResumeAfterLoad = false;
    bool m_bLoadFailed = false;
    C64PRGFile m_pendingPRGFile;
};
