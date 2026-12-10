#ifndef TOOLPAGE_H
#define TOOLPAGE_H

#include <QWidget>

namespace Ui {
class ToolPage;
}

class ToolPage : public QWidget
{
    Q_OBJECT

public:
    explicit ToolPage(const QString &title, const QString &description,
                      QWidget *parent = nullptr);
    ~ToolPage() override;

private:
    Ui::ToolPage *ui;
};

#endif // TOOLPAGE_H
