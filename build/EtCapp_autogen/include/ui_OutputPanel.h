/********************************************************************************
** Form generated from reading UI file 'OutputPanel.ui'
**
** Created by: Qt User Interface Compiler version 5.15.3
**
** WARNING! All changes made in this file will be lost when recompiling UI file!
********************************************************************************/

#ifndef UI_OUTPUTPANEL_H
#define UI_OUTPUTPANEL_H

#include <QtCore/QVariant>
#include <QtWidgets/QApplication>
#include <QtWidgets/QPlainTextEdit>
#include <QtWidgets/QVBoxLayout>
#include <QtWidgets/QWidget>

QT_BEGIN_NAMESPACE

class Ui_OutputPanel
{
public:
    QVBoxLayout *verticalLayout;
    QPlainTextEdit *outputEdit;

    void setupUi(QWidget *OutputPanel)
    {
        if (OutputPanel->objectName().isEmpty())
            OutputPanel->setObjectName(QString::fromUtf8("OutputPanel"));
        OutputPanel->resize(640, 220);
        verticalLayout = new QVBoxLayout(OutputPanel);
        verticalLayout->setObjectName(QString::fromUtf8("verticalLayout"));
        verticalLayout->setContentsMargins(4, 4, 4, 4);
        outputEdit = new QPlainTextEdit(OutputPanel);
        outputEdit->setObjectName(QString::fromUtf8("outputEdit"));
        outputEdit->setReadOnly(true);

        verticalLayout->addWidget(outputEdit);


        retranslateUi(OutputPanel);

        QMetaObject::connectSlotsByName(OutputPanel);
    } // setupUi

    void retranslateUi(QWidget *OutputPanel)
    {
        OutputPanel->setWindowTitle(QCoreApplication::translate("OutputPanel", "\350\276\223\345\207\272", nullptr));
        outputEdit->setPlainText(QCoreApplication::translate("OutputPanel", "EtCapp \345\267\245\344\270\232\345\271\263\345\217\260\345\267\262\345\220\257\345\212\250\343\200\202\n"
"\347\255\211\345\276\205\346\216\247\345\210\266\345\231\250\350\277\236\346\216\245...\n"
"\345\217\257\350\247\206\345\214\226\357\274\232\344\273\216\345\267\246\344\276\247\346\213\226\345\212\237\350\203\275\345\235\227\345\210\260\347\224\273\345\270\203\357\274\214\344\273\216\350\276\223\345\207\272\345\234\206\347\202\271\346\213\226\345\210\260\344\270\213\344\270\200\350\212\202\347\202\271\350\276\223\345\205\245\345\234\206\347\202\271\345\256\214\346\210\220\350\277\236\347\272\277\343\200\202", nullptr));
    } // retranslateUi

};

namespace Ui {
    class OutputPanel: public Ui_OutputPanel {};
} // namespace Ui

QT_END_NAMESPACE

#endif // UI_OUTPUTPANEL_H
