#pragma once

#include <QDialog>

#include "C64/IO/GeoRAMConfiguration.h"

namespace Ui {
class GeoRAMSettingsDialog;
}

class GeoRAMSettingsDialog : public QDialog
{
    Q_OBJECT

public:
    explicit GeoRAMSettingsDialog(QWidget* parent = nullptr);
    virtual ~GeoRAMSettingsDialog();

    void setConfiguration(const GeoRAMConfiguration& configuration);
    GeoRAMConfiguration configuration() const;

private:
    Ui::GeoRAMSettingsDialog* ui = nullptr;
    GeoRAMConfiguration m_configuration;
};
