#include "GeoRAMSettingsDialog.h"
#include "ui_GeoRAMSettingsDialog.h"

#include <QComboBox>


GeoRAMSettingsDialog::GeoRAMSettingsDialog(QWidget* parent)
    : QDialog(parent)
    , ui(new Ui::GeoRAMSettingsDialog)
{
    ui->setupUi(this);

    ui->comboBox_Size->addItem(
        tr("512 KB"), static_cast<int>(GeoRAMConfiguration::Size512KB));

    ui->comboBox_Size->addItem(
        tr("1 MB"), static_cast<int>(GeoRAMConfiguration::Size1MB));

    ui->comboBox_Size->addItem(
        tr("2 MB"), static_cast<int>(GeoRAMConfiguration::Size2MB));

    ui->comboBox_Size->addItem(
        tr("4 MB"), static_cast<int>(GeoRAMConfiguration::Size4MB));
}


GeoRAMSettingsDialog::~GeoRAMSettingsDialog()
{
    delete ui;
}


void GeoRAMSettingsDialog::setConfiguration(
    const GeoRAMConfiguration& configuration)
{
    m_configuration = configuration;

    const int index =
        ui->comboBox_Size->findData(
            static_cast<int>(configuration.sizeKB()));

    if (index >= 0)
        ui->comboBox_Size->setCurrentIndex(index);
}


GeoRAMConfiguration GeoRAMSettingsDialog::configuration() const
{
    GeoRAMConfiguration result = m_configuration;

    if (ui->comboBox_Size->currentIndex() >= 0)
    {
        result.setSizeKB(
            static_cast<quint32>(ui->comboBox_Size->currentData().toUInt()));
    }

    return result;
}
