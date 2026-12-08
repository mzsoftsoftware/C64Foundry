#ifndef GEORAMSETTINGSDIALOG_H
#define GEORAMSETTINGSDIALOG_H

#include <QDialog>

namespace Ui {
class GeoRAMSettingsDialog;
}

class GeoRAMSettingsDialog : public QDialog
{
    Q_OBJECT

public:
    explicit GeoRAMSettingsDialog(QWidget *parent = nullptr);
    ~GeoRAMSettingsDialog();

private:
    Ui::GeoRAMSettingsDialog *ui;
};

#endif // GEORAMSETTINGSDIALOG_H
