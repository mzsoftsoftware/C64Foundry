#include "GeoRAMSettingsDialog.h"
#include "ui_GeoRAMSettingsDialog.h"

GeoRAMSettingsDialog::GeoRAMSettingsDialog(QWidget *parent)
    : QDialog(parent)
    , ui(new Ui::GeoRAMSettingsDialog)
{
    ui->setupUi(this);
}

GeoRAMSettingsDialog::~GeoRAMSettingsDialog()
{
    delete ui;
}
