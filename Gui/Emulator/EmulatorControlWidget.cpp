#include "EmulatorControlWidget.h"
#include "ui_EmulatorControlWidget.h"

#include <QFileDialog>
#include <QMessageBox>
#include <QSettings>
#include <QFileInfo>
#include <QDir>

#include "Emulator/EmulatorController.h"
#include "Storage/PRG/C64PRGFile.h"


EmulatorControlWidget::EmulatorControlWidget(QWidget *parent)
    : QWidget(parent)
    , ui(new Ui::EmulatorControlWidget)
{
    ui->setupUi(this);

    setupSpeedComboBox();
    ui->toolButton_Power->setStyleSheet(QStringLiteral("QPushButton:checked { background-color: #248a39; color: white; }"));
    setState(Emulator::State::PoweredOff);
}

EmulatorControlWidget::~EmulatorControlWidget()
{
    delete ui;
}

void EmulatorControlWidget::setController(EmulatorController* ptrController)
{
    m_ptrController = ptrController;

    connect(m_ptrController, &EmulatorController::stateChanged, this, &EmulatorControlWidget::setState);
    connect(m_ptrController, &EmulatorController::speedChanged, this, &EmulatorControlWidget::onSpeedChanged);
    connect(m_ptrController, &EmulatorController::statisticsChanged, this, &EmulatorControlWidget::onStatisticsChanged);
    connect(m_ptrController, &EmulatorController::requestDone, this, &EmulatorControlWidget::onProgramLoaded);
}


void EmulatorControlWidget::setState(Emulator::State state)
{
    m_emulatorState = state;

    const bool bPoweredOn = state != Emulator::State::PoweredOff;
    const bool bPaused = state == Emulator::State::Paused;

    ui->toolButton_Power->setChecked(bPoweredOn);
    ui->toolButton_Pause->setChecked(bPaused);

    ui->toolButton_Pause->setEnabled(bPoweredOn);
    ui->toolButton_SoftReset->setEnabled(bPoweredOn);
    ui->toolButton_HardReset->setEnabled(bPoweredOn);

    ui->toolButton_LoadPRG->setEnabled(bPoweredOn);
}

void EmulatorControlWidget::setupSpeedComboBox()
{
    ui->comboBox_Speed->addItem(tr("0,5x"), QVariant::fromValue(Emulator::Speed::Half));
    ui->comboBox_Speed->addItem(tr("1x"), QVariant::fromValue(Emulator::Speed::Normal));
    ui->comboBox_Speed->addItem(tr("2x"), QVariant::fromValue(Emulator::Speed::Double));
    ui->comboBox_Speed->addItem(tr("5x"), QVariant::fromValue(Emulator::Speed::Five));
    ui->comboBox_Speed->addItem(tr("Warp"), QVariant::fromValue(Emulator::Speed::Warp));

    ui->comboBox_Speed->setCurrentIndex(1);
}

void EmulatorControlWidget::on_toolButton_Power_clicked()
{
    const bool bPowerOn = ui->toolButton_Power->isChecked();

    ui->toolButton_Power->setChecked(!bPowerOn);

    if (!m_ptrController)
        return;

    if (bPowerOn)
        m_ptrController->powerOn();
    else
        m_ptrController->powerOff();
}

void EmulatorControlWidget::on_toolButton_Pause_clicked()
{
    const bool bPaused = ui->toolButton_Pause->isChecked();

    ui->toolButton_Pause->setChecked(!bPaused);

    if (!m_ptrController)
        return;

    m_ptrController->pause(bPaused);
}

void EmulatorControlWidget::on_toolButton_SoftReset_clicked()
{
    if (!m_ptrController)
        return;

    m_ptrController->softReset();
}

void EmulatorControlWidget::on_toolButton_HardReset_clicked()
{
    if (!m_ptrController)
        return;

    m_ptrController->hardReset();
}


void EmulatorControlWidget::on_comboBox_Speed_currentIndexChanged(int index)
{
    if (!m_ptrController || index < 0)
        return;

    const Emulator::Speed speed =
        ui->comboBox_Speed->itemData(index).value<Emulator::Speed>();

    quint8 registerValue = 0x02;

    switch (speed)
    {
    case Emulator::Speed::Half:
        registerValue = 0x01;
        break;

    case Emulator::Speed::Normal:
        registerValue = 0x02;
        break;

    case Emulator::Speed::Double:
        registerValue = 0x03;
        break;

    case Emulator::Speed::Five:
        registerValue = 0x06;
        break;

    case Emulator::Speed::Warp:
        registerValue = 0x0F;
        break;
    }

    m_ptrController->setSpeed(registerValue);
}

void EmulatorControlWidget::onSpeedChanged(quint8 speed)
{
    QString text;

    switch (speed)
    {
    case 0x01:
        text = tr("0,5x");
        break;

    case 0x02:
        text = tr("1x");
        break;

    case 0x03:
        text = tr("2x");
        break;

    case 0x0F:
        text = tr("Warp");
        break;

    default:
        if (speed >= 0x04 && speed <= 0x0E)
            text = QStringLiteral("%1x").arg(speed - 1);
        else
            text = tr("Unknown");
        break;
    }

    ui->label_CurrentSpeed->setText(text);

    int index = -1;

    switch (speed)
    {
    case 0x01:
        index = 0;
        break;

    case 0x02:
        index = 1;
        break;

    case 0x03:
        index = 2;
        break;

    case 0x06:
        index = 3;
        break;

    case 0x0F:
        index = 4;
        break;
    }

    ui->comboBox_Speed->setCurrentIndex(index);
}

void EmulatorControlWidget::onStatisticsChanged(const quint64 cycles, quint64 currentCyclesPerSecond, quint64 averageCyclesPerSecond)
{
    Q_UNUSED(currentCyclesPerSecond);
    ui->label_Cycles->setText(QString::number(cycles));
    const double dblCycleRate = averageCyclesPerSecond / 985000.0;
    ui->label_CycleRate->setText(QString::number(dblCycleRate, 'f', 2));
}



void EmulatorControlWidget::on_toolButton_LoadPRG_clicked()
{
    if (!m_ptrController || m_loadProgramRequestId != 0)
        return;

    if (m_emulatorState != Emulator::State::Running && m_emulatorState != Emulator::State::Paused)
        return;

    QSettings settings;

    const QString lastDirectory = settings.value(QStringLiteral("FileDialogs/LastPRGDirectory"), QDir::homePath()).toString();

    const QString fileName = QFileDialog::getOpenFileName(this, tr("Load PRG file"), lastDirectory, tr("C64 programs (*.prg);;All files (*)"));

    if (fileName.isEmpty())
        return;

    settings.setValue(QStringLiteral("FileDialogs/LastPRGDirectory"), QFileInfo(fileName).absolutePath());

    C64PRGFile prgFile;

    if (!prgFile.load(fileName))
    {
        QMessageBox::warning(this, tr("Load PRG file"), prgFile.errorString());
        return;
    }

    m_pendingPRGFile = prgFile;
    m_bResumeAfterLoad = m_emulatorState == Emulator::State::Running;
    m_bLoadFailed = false;

    if (m_bResumeAfterLoad)
    {
        m_loadOperation = LoadOperation::PauseBeforeLoad;
        m_loadProgramRequestId = m_ptrController->request(new EmulatorRequestPause(true));
    }
    else
    {
        m_loadOperation = LoadOperation::LoadProgram;
        m_loadProgramRequestId = m_ptrController->request(
            new EmulatorRequestLoadProgram(
                prgFile.loadAddress(),
                prgFile.data(),
                prgFile.isBasicProgram(),
                prgFile.basicEndAddress()));
    }

    if (m_loadProgramRequestId == 0)
    {
        m_loadOperation = LoadOperation::None;
        m_bResumeAfterLoad = false;

        QMessageBox::warning(this, tr("Load PRG file"), tr("The PRG load request could not be submitted."));
    }
}


void EmulatorControlWidget::onProgramLoaded(QSharedPointer<EmulatorResponse> response)
{
    if (response.isNull() || m_loadProgramRequestId == 0)
        return;

    if (response->id() != m_loadProgramRequestId)
        return;

    m_loadProgramRequestId = 0;

    const LoadOperation completedOperation = m_loadOperation;

    if (completedOperation == LoadOperation::PauseBeforeLoad)
    {
        if (!response->success())
        {
            m_loadOperation = LoadOperation::None;
            m_bResumeAfterLoad = false;

            QMessageBox::warning(this, tr("Load PRG file"), tr("The emulator could not be paused before loading the PRG file."));
            return;
        }

        m_loadOperation = LoadOperation::LoadProgram;
        m_loadProgramRequestId = m_ptrController->request(
            new EmulatorRequestLoadProgram(
                m_pendingPRGFile.loadAddress(),
                m_pendingPRGFile.data(),
                m_pendingPRGFile.isBasicProgram(),
                m_pendingPRGFile.basicEndAddress()));

        if (m_loadProgramRequestId == 0)
        {
            m_bLoadFailed = true;
            m_loadOperation = LoadOperation::ResumeAfterLoad;
            m_loadProgramRequestId = m_ptrController->request(new EmulatorRequestPause(false));

            if (m_loadProgramRequestId == 0)
            {
                m_loadOperation = LoadOperation::None;
                m_bResumeAfterLoad = false;

                QMessageBox::warning(this, tr("Load PRG file"), tr("The PRG load request could not be submitted."));
            }
        }

        return;
    }

    if (completedOperation == LoadOperation::LoadProgram)
    {
        m_bLoadFailed = !response->success();

        if (m_bResumeAfterLoad)
        {
            m_loadOperation = LoadOperation::ResumeAfterLoad;
            m_loadProgramRequestId = m_ptrController->request(new EmulatorRequestPause(false));

            if (m_loadProgramRequestId == 0)
            {
                m_loadOperation = LoadOperation::None;
                m_bResumeAfterLoad = false;

                QMessageBox::warning(this, tr("Load PRG file"), tr("The emulator could not be resumed after loading the PRG file."));
            }

            return;
        }

        m_loadOperation = LoadOperation::None;

        if (m_bLoadFailed)
            QMessageBox::warning(this, tr("Load PRG file"), tr("The PRG file could not be loaded into C64 memory."));

        return;
    }

    if (completedOperation == LoadOperation::ResumeAfterLoad)
    {
        const bool bResumeFailed = !response->success();

        m_loadOperation = LoadOperation::None;
        m_bResumeAfterLoad = false;

        if (m_bLoadFailed || bResumeFailed)
            QMessageBox::warning(this, tr("Load PRG file"), tr("The PRG file could not be loaded into C64 memory or the emulator could not be resumed."));
    }
}
