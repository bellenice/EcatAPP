/********************************************************************************
** Form generated from reading UI file 'AxisParameters.ui'
**
** Created by: Qt User Interface Compiler version 5.15.3
**
** WARNING! All changes made in this file will be lost when recompiling UI file!
********************************************************************************/

#ifndef UI_AXISPARAMETERS_H
#define UI_AXISPARAMETERS_H

#include <QtCore/QVariant>
#include <QtWidgets/QApplication>
#include <QtWidgets/QHeaderView>
#include <QtWidgets/QTableWidget>
#include <QtWidgets/QVBoxLayout>
#include <QtWidgets/QWidget>

QT_BEGIN_NAMESPACE

class Ui_AxisParameters
{
public:
    QVBoxLayout *verticalLayout;
    QTableWidget *tableWidget;

    void setupUi(QWidget *AxisParameters)
    {
        if (AxisParameters->objectName().isEmpty())
            AxisParameters->setObjectName(QString::fromUtf8("AxisParameters"));
        AxisParameters->resize(280, 480);
        verticalLayout = new QVBoxLayout(AxisParameters);
        verticalLayout->setSpacing(0);
        verticalLayout->setObjectName(QString::fromUtf8("verticalLayout"));
        verticalLayout->setContentsMargins(0, 0, 0, 0);
        tableWidget = new QTableWidget(AxisParameters);
        if (tableWidget->columnCount() < 2)
            tableWidget->setColumnCount(2);
        QTableWidgetItem *__qtablewidgetitem = new QTableWidgetItem();
        tableWidget->setHorizontalHeaderItem(0, __qtablewidgetitem);
        QTableWidgetItem *__qtablewidgetitem1 = new QTableWidgetItem();
        tableWidget->setHorizontalHeaderItem(1, __qtablewidgetitem1);
        tableWidget->setObjectName(QString::fromUtf8("tableWidget"));
        tableWidget->setAlternatingRowColors(true);
        tableWidget->setColumnCount(2);
        tableWidget->horizontalHeader()->setStretchLastSection(true);
        tableWidget->verticalHeader()->setVisible(false);

        verticalLayout->addWidget(tableWidget);


        retranslateUi(AxisParameters);

        QMetaObject::connectSlotsByName(AxisParameters);
    } // setupUi

    void retranslateUi(QWidget *AxisParameters)
    {
        AxisParameters->setWindowTitle(QCoreApplication::translate("AxisParameters", "\350\275\264\345\217\202\346\225\260", nullptr));
        QTableWidgetItem *___qtablewidgetitem = tableWidget->horizontalHeaderItem(0);
        ___qtablewidgetitem->setText(QCoreApplication::translate("AxisParameters", "\345\217\202\346\225\260", nullptr));
        QTableWidgetItem *___qtablewidgetitem1 = tableWidget->horizontalHeaderItem(1);
        ___qtablewidgetitem1->setText(QCoreApplication::translate("AxisParameters", "\345\200\274", nullptr));
    } // retranslateUi

};

namespace Ui {
    class AxisParameters: public Ui_AxisParameters {};
} // namespace Ui

QT_END_NAMESPACE

#endif // UI_AXISPARAMETERS_H
