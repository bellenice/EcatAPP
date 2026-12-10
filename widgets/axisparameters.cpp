#include "axisparameters.h"
#include "ui_AxisParameters.h"

#include <QTableWidgetItem>

AxisParameters::AxisParameters(QWidget *parent)
    : QWidget(parent)
    , ui(new Ui::AxisParameters)
{
    ui->setupUi(this);
    populateDefaults();
}

AxisParameters::~AxisParameters()
{
    delete ui;
}

void AxisParameters::populateDefaults()
{
    const QList<QStringList> rows = {
        {tr("COMMENT"), tr("轴 0")},
        {tr("ATYPE"), tr("1")},
        {tr("UNITS"), tr("100")},
        {tr("ACCEL"), tr("2000")},
        {tr("DECEL"), tr("2000")},
        {tr("SPEED"), tr("200")},
        {tr("CREEP"), tr("100")},
        {tr("DPOS"), tr("0")},
        {tr("MPOS"), tr("0")},
        {tr("FS_LIMIT"), tr("200000000")},
        {tr("RS_LIMIT"), tr("-200000000")},
        {tr("IOLE"), tr("-1")},
        {tr("MSTATE"), tr("IDLE")}
    };

    ui->tableWidget->setRowCount(rows.size());
    for (int row = 0; row < rows.size(); ++row) {
        ui->tableWidget->setItem(row, 0, new QTableWidgetItem(rows[row][0]));
        ui->tableWidget->setItem(row, 1, new QTableWidgetItem(rows[row][1]));
    }
}
