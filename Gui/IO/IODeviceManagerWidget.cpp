#include "IODeviceManagerWidget.h"
#include "ui_IODeviceManagerWidget.h"

#include <QDebug>
#include <QTreeWidget>
#include <QTreeWidgetItem>
#include <QToolButton>

#include "Emulator/EmulatorController.h"

#include "C64/IO/C64IODeviceSystemRequest.h"
#include "C64/IO/C64IODeviceSystemResponse.h"
#include "C64/IO/FoundryControlConfiguration.h"
#include "C64/IO/GeoRAMConfiguration.h"

#include "IODeviceRowWidget.h"
#include "FoundryControlRowWidget.h"
#include "GeoRAMRowWidget.h"
#include "GeoRAMSettingsDialog.h"


IODeviceManagerWidget::IODeviceManagerWidget(QWidget* parent)
    : QWidget(parent)
    , ui(new Ui::IODeviceManagerWidget)
{
    ui->setupUi(this);

    ui->treeWidget_Devices->setSelectionMode(QAbstractItemView::NoSelection);
    ui->treeWidget_Devices->setFocusPolicy(Qt::NoFocus);
}


IODeviceManagerWidget::~IODeviceManagerWidget()
{
    delete ui;
}


void IODeviceManagerWidget::setController(EmulatorController* ptrController)
{
    if (m_ptrController == ptrController)
        return;

    if (m_ptrController != nullptr)
        disconnect(m_ptrController, nullptr, this, nullptr);

    m_ptrController = ptrController;
    m_configurationRequestId = 0;

    if (m_ptrController == nullptr)
    {
        clearDeviceRows();
        ui->widget_OperationStatus->setState(
            IECOperationStatusWidget::State::Idle);
        return;
    }

    connect(m_ptrController, &EmulatorController::ioDeviceRequestDone,
            this, &IODeviceManagerWidget::onIODeviceRequestDone);

    connect(m_ptrController, &EmulatorController::ioDeviceEventsChanged,
            this, &IODeviceManagerWidget::onIODeviceEventsChanged);

    connect(m_ptrController, &EmulatorController::ioDeviceConfigurationsChanged,
            this, &IODeviceManagerWidget::onIODeviceConfigurationsChanged);

    refreshDeviceRows();
    requestConfigurations();
}


void IODeviceManagerWidget::setConfigurations(
    const QList<QSharedPointer<C64IODeviceConfiguration>>& configurations)
{
    m_configurations.clear();

    for (const QSharedPointer<C64IODeviceConfiguration>& ptrConfiguration : configurations)
    {
        if (ptrConfiguration.isNull())
            continue;

        C64IODeviceConfiguration* ptrCopy = ptrConfiguration->clone();

        if (ptrCopy != nullptr)
            m_configurations.append(
                QSharedPointer<C64IODeviceConfiguration>(ptrCopy));
    }

    if (findConfiguration(C64IODeviceType::FoundryControl) == nullptr)
    {
        m_configurations.append(
            QSharedPointer<C64IODeviceConfiguration>(
                new FoundryControlConfiguration()));
    }

    if (findConfiguration(C64IODeviceType::GeoRAM) == nullptr)
    {
        m_configurations.append(
            QSharedPointer<C64IODeviceConfiguration>(
                new GeoRAMConfiguration()));
    }

    refreshDeviceRows();
}


QList<QSharedPointer<C64IODeviceConfiguration>>
IODeviceManagerWidget::configurations() const
{
    QList<QSharedPointer<C64IODeviceConfiguration>> result;

    for (const QSharedPointer<C64IODeviceConfiguration>& ptrConfiguration : m_configurations)
    {
        if (ptrConfiguration.isNull())
            continue;

        C64IODeviceConfiguration* ptrCopy = ptrConfiguration->clone();

        if (ptrCopy != nullptr)
            result.append(QSharedPointer<C64IODeviceConfiguration>(ptrCopy));
    }

    return result;
}


void IODeviceManagerWidget::on_toolButton_Refresh_clicked()
{
    requestConfigurations();
}


void IODeviceManagerWidget::refreshDeviceRows()
{
    clearDeviceRows();

    const Emulator::IODevice devices[] =
        {
            Emulator::IODevice::FoundryControl,
            Emulator::IODevice::GeoRAM
        };

    for (Emulator::IODevice device : devices)
    {
        IODeviceRowWidget* ptrRow = createDeviceRow(device);

        if (ptrRow == nullptr)
            continue;

        const C64IODeviceConfiguration* ptrConfiguration = nullptr;

        if (device == Emulator::IODevice::FoundryControl)
            ptrConfiguration = findConfiguration(C64IODeviceType::FoundryControl);
        else if (device == Emulator::IODevice::GeoRAM)
            ptrConfiguration = findConfiguration(C64IODeviceType::GeoRAM);

        if (ptrConfiguration == nullptr)
        {
            delete ptrRow;
            continue;
        }

        ptrRow->setConfiguration(*ptrConfiguration);

        connect(ptrRow, &IODeviceRowWidget::powerRequestRequested,
                this, &IODeviceManagerWidget::submitPowerRequest);

        connect(ptrRow, &IODeviceRowWidget::enabledChanged,
                this, &IODeviceManagerWidget::onDeviceEnabledChanged);

        GeoRAMRowWidget* ptrGeoRAMRow =
            dynamic_cast<GeoRAMRowWidget*>(ptrRow);

        if (ptrGeoRAMRow != nullptr)
        {
            connect(ptrGeoRAMRow, &GeoRAMRowWidget::settingsRequested,
                    this, &IODeviceManagerWidget::onGeoRAMSettingsRequested);
        }

        m_rows.append(ptrRow);

        QTreeWidgetItem* ptrItem = new QTreeWidgetItem();

        ui->treeWidget_Devices->addTopLevelItem(ptrItem);
        ui->treeWidget_Devices->setItemWidget(ptrItem, 0, ptrRow);

        ptrItem->setSizeHint(0, ptrRow->sizeHint());
    }

    ui->widget_OperationStatus->setState(
        IECOperationStatusWidget::State::Idle);
}


void IODeviceManagerWidget::clearDeviceRows()
{
    m_rows.clear();

    while (ui->treeWidget_Devices->topLevelItemCount() > 0)
    {
        QTreeWidgetItem* ptrItem =
            ui->treeWidget_Devices->takeTopLevelItem(0);

        QWidget* ptrWidget =
            ui->treeWidget_Devices->itemWidget(ptrItem, 0);

        ui->treeWidget_Devices->removeItemWidget(ptrItem, 0);

        delete ptrWidget;
        delete ptrItem;
    }
}


void IODeviceManagerWidget::requestConfigurations()
{
    if (m_ptrController == nullptr)
        return;

    if (m_configurationRequestId != 0)
        return;

    ui->widget_OperationStatus->setState(
        IECOperationStatusWidget::State::Pending);

    m_configurationRequestId =
        m_ptrController->request(new C64IODeviceGetConfigurationsRequest());

    if (m_configurationRequestId == 0)
    {
        ui->widget_OperationStatus->setState(
            IECOperationStatusWidget::State::Failed,
            tr("Could not request I/O device configurations"));
    }
}


void IODeviceManagerWidget::submitPowerRequest(
    Emulator::IODevice device, bool enabled)
{
    IODeviceRowWidget* ptrRow = findRow(device);

    if (ptrRow == nullptr || m_ptrController == nullptr)
        return;

    const C64IODeviceRequest::RequestId requestId =
        m_ptrController->request(
            new C64IODeviceSetEnabledRequest(device, enabled));

    if (requestId == 0)
    {
        ptrRow->requestSubmissionFailed();
        return;
    }

    ptrRow->setRequestId(requestId);
}


IODeviceRowWidget* IODeviceManagerWidget::createDeviceRow(
    Emulator::IODevice device)
{
    switch (device)
    {
    case Emulator::IODevice::FoundryControl:
        return new FoundryControlRowWidget();

    case Emulator::IODevice::GeoRAM:
        return new GeoRAMRowWidget();
    }

    return nullptr;
}


IODeviceRowWidget* IODeviceManagerWidget::findRow(
    Emulator::IODevice device) const
{
    for (IODeviceRowWidget* ptrRow : m_rows)
    {
        if (ptrRow != nullptr && ptrRow->device() == device)
            return ptrRow;
    }

    return nullptr;
}


const C64IODeviceConfiguration* IODeviceManagerWidget::findConfiguration(
    C64IODeviceType type) const
{
    for (const QSharedPointer<C64IODeviceConfiguration>& ptrConfiguration : m_configurations)
    {
        if (ptrConfiguration.isNull() || ptrConfiguration->type() != type)
            continue;

        return ptrConfiguration.data();
    }

    return nullptr;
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
    if (m_ptrController == nullptr)
        return;

    if (m_configurationChangeRequestId != 0)
        return;

    GeoRAMRowWidget* ptrRow =
        dynamic_cast<GeoRAMRowWidget*>(findRow(Emulator::IODevice::GeoRAM));

    if (ptrRow == nullptr || ptrRow->isBusy())
        return;

    const C64IODeviceConfiguration* ptrConfiguration =
        findConfiguration(C64IODeviceType::GeoRAM);

    if (ptrConfiguration == nullptr)
        return;

    const GeoRAMConfiguration* ptrGeoRAMConfiguration =
        dynamic_cast<const GeoRAMConfiguration*>(ptrConfiguration);

    if (ptrGeoRAMConfiguration == nullptr)
        return;

    GeoRAMSettingsDialog dialog(this);
    dialog.setConfiguration(*ptrGeoRAMConfiguration);

    if (dialog.exec() != QDialog::Accepted)
        return;

    GeoRAMConfiguration newConfiguration = dialog.configuration();

    // Der Dialog ändert ausschließlich die Größe.
    // Der Aktivierungszustand muss erhalten bleiben.
    newConfiguration.setEnabled(ptrGeoRAMConfiguration->enabled());

    if (newConfiguration.sizeKB() == ptrGeoRAMConfiguration->sizeKB())
        return;

    ptrRow->setBusy(true);
    ptrRow->setOperationStatus(IECOperationStatusWidget::State::Pending);

    m_configurationChangeRequestId =
        m_ptrController->request(
            new C64IODeviceSetConfigurationRequest(newConfiguration));

    if (m_configurationChangeRequestId == 0)
    {
        ptrRow->setBusy(false);
        ptrRow->setOperationStatus(
            IECOperationStatusWidget::State::Failed,
            tr("Could not submit GeoRAM configuration request"));

        return;
    }
}

void IODeviceManagerWidget::onIODeviceRequestDone(
    QSharedPointer<C64IODeviceResponse> response)
{
    if (response.isNull())
        return;

    if (m_configurationRequestId != 0 &&
        response->requestId() == m_configurationRequestId)
    {
        m_configurationRequestId = 0;

        const C64IODeviceGetConfigurationsResponse* ptrGetResponse =
            dynamic_cast<const C64IODeviceGetConfigurationsResponse*>(response.data());

        if (!response->success() || ptrGetResponse == nullptr)
        {
            ui->widget_OperationStatus->setState(
                IECOperationStatusWidget::State::Failed,
                tr("Could not retrieve I/O device configurations"));
            return;
        }

        setConfigurations(ptrGetResponse->configurations());

        ui->widget_OperationStatus->setState(
            IECOperationStatusWidget::State::Success);

        return;
    }
    if (m_configurationChangeRequestId != 0 &&
        response->requestId() == m_configurationChangeRequestId)
    {
        m_configurationChangeRequestId = 0;

        GeoRAMRowWidget* ptrRow =
            dynamic_cast<GeoRAMRowWidget*>(findRow(Emulator::IODevice::GeoRAM));

        if (ptrRow == nullptr)
            return;

        ptrRow->setBusy(false);

        const C64IODeviceSetConfigurationResponse* ptrSetResponse =
            dynamic_cast<const C64IODeviceSetConfigurationResponse*>(response.data());

        if (!response->success() || ptrSetResponse == nullptr)
        {
            ptrRow->setOperationStatus(
                IECOperationStatusWidget::State::Failed,
                tr("Could not apply GeoRAM settings"));

            return;
        }

        ptrRow->setOperationStatus(
            IECOperationStatusWidget::State::Success);

        return;
    }

    const C64IODeviceSetEnabledResponse* ptrSetResponse =
        dynamic_cast<const C64IODeviceSetEnabledResponse*>(response.data());

    if (ptrSetResponse == nullptr)
        return;

    IODeviceRowWidget* ptrRow = findRow(ptrSetResponse->device());

    if (ptrRow != nullptr)
        ptrRow->handleResponse(response);
}


void IODeviceManagerWidget::onIODeviceEventsChanged(
    EmulatorIODeviceEventList events)
{
    for (const EmulatorIODeviceEvent& event : events)
    {
        IODeviceRowWidget* ptrRow = findRow(event.device);

        if (ptrRow != nullptr)
            ptrRow->processActivityEvent(event);
    }
}

void IODeviceManagerWidget::onIODeviceConfigurationsChanged()
{
    requestConfigurations();
}
