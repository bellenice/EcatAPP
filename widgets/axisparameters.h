#ifndef AXISPARAMETERS_H
#define AXISPARAMETERS_H

#include <QWidget>

namespace Ui {
class AxisParameters;
}

class AxisParameters : public QWidget
{
    Q_OBJECT

public:
    explicit AxisParameters(QWidget *parent = nullptr);
    ~AxisParameters() override;

private:
    Ui::AxisParameters *ui;
    void populateDefaults();
};

#endif // AXISPARAMETERS_H
