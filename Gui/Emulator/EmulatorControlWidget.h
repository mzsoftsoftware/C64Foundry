#pragma once

#include <QWidget>
#include <QSharedPointer>

#include "Emulator/EmulatorResponse.h"
#include "Emulator/EmulatorTypes.h"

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

    // Setter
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
    void setupSpeedComboBox();

private:
    Ui::EmulatorControlWidget* ui;

    EmulatorController* m_ptrController = nullptr;    
    EmulatorRequest::RequestId m_loadProgramRequestId = 0;
};
