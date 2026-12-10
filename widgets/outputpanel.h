#ifndef OUTPUTPANEL_H
#define OUTPUTPANEL_H

#include <QWidget>

namespace Ui {
class OutputPanel;
}

class OutputPanel : public QWidget
{
    Q_OBJECT

public:
    explicit OutputPanel(QWidget *parent = nullptr);
    ~OutputPanel() override;

    void appendLine(const QString &text);
    void clear();
    void scrollToLatest();

private:
    Ui::OutputPanel *ui;
};

#endif // OUTPUTPANEL_H
