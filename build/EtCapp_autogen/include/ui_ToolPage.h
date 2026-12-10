/********************************************************************************
** Form generated from reading UI file 'ToolPage.ui'
**
** Created by: Qt User Interface Compiler version 5.15.3
**
** WARNING! All changes made in this file will be lost when recompiling UI file!
********************************************************************************/

#ifndef UI_TOOLPAGE_H
#define UI_TOOLPAGE_H

#include <QtCore/QVariant>
#include <QtWidgets/QApplication>
#include <QtWidgets/QFrame>
#include <QtWidgets/QHBoxLayout>
#include <QtWidgets/QLabel>
#include <QtWidgets/QPushButton>
#include <QtWidgets/QSpacerItem>
#include <QtWidgets/QVBoxLayout>
#include <QtWidgets/QWidget>

QT_BEGIN_NAMESPACE

class Ui_ToolPage
{
public:
    QVBoxLayout *verticalLayout;
    QLabel *documentTitle;
    QLabel *documentHint;
    QFrame *toolPanel;
    QVBoxLayout *panelLayout;
    QLabel *documentState;
    QHBoxLayout *runButtonRow;
    QPushButton *runButton;
    QSpacerItem *runButtonSpacer;

    void setupUi(QWidget *ToolPage)
    {
        if (ToolPage->objectName().isEmpty())
            ToolPage->setObjectName(QString::fromUtf8("ToolPage"));
        ToolPage->resize(720, 480);
        verticalLayout = new QVBoxLayout(ToolPage);
        verticalLayout->setSpacing(14);
        verticalLayout->setObjectName(QString::fromUtf8("verticalLayout"));
        verticalLayout->setContentsMargins(24, 20, 24, 20);
        documentTitle = new QLabel(ToolPage);
        documentTitle->setObjectName(QString::fromUtf8("documentTitle"));

        verticalLayout->addWidget(documentTitle);

        documentHint = new QLabel(ToolPage);
        documentHint->setObjectName(QString::fromUtf8("documentHint"));
        documentHint->setWordWrap(true);

        verticalLayout->addWidget(documentHint);

        toolPanel = new QFrame(ToolPage);
        toolPanel->setObjectName(QString::fromUtf8("toolPanel"));
        toolPanel->setFrameShape(QFrame::StyledPanel);
        toolPanel->setFrameShadow(QFrame::Plain);
        panelLayout = new QVBoxLayout(toolPanel);
        panelLayout->setObjectName(QString::fromUtf8("panelLayout"));
        documentState = new QLabel(toolPanel);
        documentState->setObjectName(QString::fromUtf8("documentState"));
        documentState->setWordWrap(true);

        panelLayout->addWidget(documentState);

        runButtonRow = new QHBoxLayout();
        runButtonRow->setObjectName(QString::fromUtf8("runButtonRow"));
        runButton = new QPushButton(toolPanel);
        runButton->setObjectName(QString::fromUtf8("runButton"));

        runButtonRow->addWidget(runButton);

        runButtonSpacer = new QSpacerItem(40, 20, QSizePolicy::Expanding, QSizePolicy::Minimum);

        runButtonRow->addItem(runButtonSpacer);


        panelLayout->addLayout(runButtonRow);


        verticalLayout->addWidget(toolPanel);


        retranslateUi(ToolPage);

        QMetaObject::connectSlotsByName(ToolPage);
    } // setupUi

    void retranslateUi(QWidget *ToolPage)
    {
        ToolPage->setWindowTitle(QCoreApplication::translate("ToolPage", "\345\267\245\345\205\267\351\241\265", nullptr));
        documentTitle->setText(QCoreApplication::translate("ToolPage", "\345\267\245\345\205\267\346\240\207\351\242\230", nullptr));
        documentHint->setText(QCoreApplication::translate("ToolPage", "\345\267\245\345\205\267\350\257\264\346\230\216", nullptr));
        documentState->setText(QCoreApplication::translate("ToolPage", "\345\267\245\345\205\267\351\241\265\351\235\242\345\267\262\346\211\223\345\274\200\357\274\214\345\217\257\345\260\206\347\234\237\345\256\236\347\232\204\350\256\276\345\244\207\351\200\232\344\277\241\343\200\201\346\233\262\347\272\277\346\210\226\347\274\226\350\276\221\345\231\250\346\216\247\344\273\266\346\224\276\345\205\245\346\255\244\346\226\207\346\241\243\351\241\265\343\200\202", nullptr));
        runButton->setText(QCoreApplication::translate("ToolPage", "\346\211\247\350\241\214\344\270\200\346\254\241", nullptr));
    } // retranslateUi

};

namespace Ui {
    class ToolPage: public Ui_ToolPage {};
} // namespace Ui

QT_END_NAMESPACE

#endif // UI_TOOLPAGE_H
