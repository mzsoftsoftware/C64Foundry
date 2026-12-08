#include "IODeviceManagerWidget.h"
#include "ui_IODeviceManagerWidget.h"

#include <QDebug>
#include <QTreeWidget>
#include <QTreeWidgetItem>
#include <QToolButton>

#include "Emulator/EmulatorController.h"

#include "C64/IO/FoundryControlConfiguration.h"
#include "C64/IO/GeoRAMConfiguration.h"

#include "IODeviceRowWidget.h"
#include "FoundryControlRowWidget.h"
#include "GeoRAMRowWidget.h"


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

    m_ptrController = ptrController;

    refreshDeviceRows();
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
    refreshDeviceRows();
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

        if (m_ptrController != nullptr)
            ptrRow->setController(m_ptrController);

        connect(ptrRow, &IODeviceRowWidget::enabledChanged,
                this, &IODeviceManagerWidget::onDeviceEnabledChanged);

        GeoRAMRowWidget* ptrGeoRAMRow =
            dynamic_cast<GeoRAMRowWidget*>(ptrRow);

        if (ptrGeoRAMRow != nullptr)
        {
            connect(ptrGeoRAMRow, &GeoRAMRowWidget::settingsRequested,
                    this, &IODeviceManagerWidget::onGeoRAMSettingsRequested);
        }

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


IODeviceRowWidget* IODeviceManagerWidget::createDeviceRow(
    Emulator::IODevice device)
{
    IODeviceRowWidget* ptrRow = nullptr;

    switch (device)
    {
    case Emulator::IODevice::FoundryControl:
        ptrRow = new FoundryControlRowWidget();
        break;

    case Emulator::IODevice::GeoRAM:
        ptrRow = new GeoRAMRowWidget();
        break;
    }

    return ptrRow;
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
    emit geoRAMSettingsRequested();
}
