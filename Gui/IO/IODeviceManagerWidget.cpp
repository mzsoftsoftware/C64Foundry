#include "IODeviceManagerWidget.h"
#include "ui_IODeviceManagerWidget.h"

#include "Emulator/EmulatorController.h"

#include "C64/IO/FoundryControlConfiguration.h"
#include "C64/IO/GeoRAMConfiguration.h"

#include "FoundryControlRowWidget.h"
#include "GeoRAMRowWidget.h"


IODeviceManagerWidget::IODeviceManagerWidget(QWidget* parent)
    : QWidget(parent)
    , ui(new Ui::IODeviceManagerWidget)
{
    ui->setupUi(this);

    connect(ui->widget_FoundryControl, &IODeviceRowWidget::enabledChanged,
            this, &IODeviceManagerWidget::onDeviceEnabledChanged);

    connect(ui->widget_GeoRAM, &IODeviceRowWidget::enabledChanged,
            this, &IODeviceManagerWidget::onDeviceEnabledChanged);

    connect(ui->widget_GeoRAM, &GeoRAMRowWidget::settingsRequested,
            this, &IODeviceManagerWidget::onGeoRAMSettingsRequested);
}


IODeviceManagerWidget::~IODeviceManagerWidget()
{
    delete ui;
}


void IODeviceManagerWidget::setController(EmulatorController* ptrController)
{
    if (m_ptrController == ptrController)
        return;

    m_ptrController = ptrController;

    ui->widget_FoundryControl->setController(ptrController);
    ui->widget_GeoRAM->setController(ptrController);
}


void IODeviceManagerWidget::setConfigurations(
    const QList<QSharedPointer<C64IODeviceConfiguration>>& configurations)
{
    m_configurations.clear();

    for (const QSharedPointer<C64IODeviceConfiguration>& ptrConfiguration : configurations)
    {
        if (ptrConfiguration.isNull())
            continue;

        m_configurations.append(
            QSharedPointer<C64IODeviceConfiguration>(ptrConfiguration->clone()));
    }

    FoundryControlConfiguration defaultFoundryControlConfiguration;
    GeoRAMConfiguration defaultGeoRAMConfiguration;

    const C64IODeviceConfiguration* ptrFoundryConfiguration = nullptr;
    const C64IODeviceConfiguration* ptrGeoRAMConfiguration = nullptr;

    for (const QSharedPointer<C64IODeviceConfiguration>& ptrConfiguration : m_configurations)
    {
        if (ptrConfiguration.isNull())
            continue;

        if (ptrConfiguration->type() == C64IODeviceType::FoundryControl)
            ptrFoundryConfiguration = ptrConfiguration.data();

        if (ptrConfiguration->type() == C64IODeviceType::GeoRAM)
            ptrGeoRAMConfiguration = ptrConfiguration.data();
    }

    if (ptrFoundryConfiguration == nullptr)
    {
        m_configurations.append(
            QSharedPointer<C64IODeviceConfiguration>(
                defaultFoundryControlConfiguration.clone()));

        ptrFoundryConfiguration = m_configurations.last().data();
    }

    if (ptrGeoRAMConfiguration == nullptr)
    {
        m_configurations.append(
            QSharedPointer<C64IODeviceConfiguration>(
                defaultGeoRAMConfiguration.clone()));

        ptrGeoRAMConfiguration = m_configurations.last().data();
    }

    ui->widget_FoundryControl->setConfiguration(*ptrFoundryConfiguration);
    ui->widget_GeoRAM->setConfiguration(*ptrGeoRAMConfiguration);
}


QList<QSharedPointer<C64IODeviceConfiguration>>
IODeviceManagerWidget::configurations() const
{
    QList<QSharedPointer<C64IODeviceConfiguration>> result;

    for (const QSharedPointer<C64IODeviceConfiguration>& ptrConfiguration : m_configurations)
    {
        if (ptrConfiguration.isNull())
            continue;

        result.append(
            QSharedPointer<C64IODeviceConfiguration>(ptrConfiguration->clone()));
    }

    return result;
}


void IODeviceManagerWidget::onDeviceEnabledChanged(
    Emulator::IODevice device, bool enabled)
{
    updateConfiguration(device, enabled);
    emit configurationsChanged();
}


void IODeviceManagerWidget::updateConfiguration(
    Emulator::IODevice device, bool enabled)
{
    C64IODeviceType type;

    switch (device)
    {
    case Emulator::IODevice::FoundryControl:
        type = C64IODeviceType::FoundryControl;
        break;

    case Emulator::IODevice::GeoRAM:
        type = C64IODeviceType::GeoRAM;
        break;

    default:
        return;
    }

    for (const QSharedPointer<C64IODeviceConfiguration>& ptrConfiguration : m_configurations)
    {
        if (ptrConfiguration.isNull() || ptrConfiguration->type() != type)
            continue;

        ptrConfiguration->setEnabled(enabled);
        return;
    }
}


void IODeviceManagerWidget::onGeoRAMSettingsRequested()
{
    emit geoRAMSettingsRequested();
}
