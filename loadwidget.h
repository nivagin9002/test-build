#ifndef LOADWIDGET_H
#define LOADWIDGET_H

#include <QWidget>
#include <QLabel>
#include <QVBoxLayout>

class LoadWidget : public QWidget {
    Q_OBJECT

public:
    explicit LoadWidget(QWidget *parent = nullptr);

    // Методы для изменения текста в метках снаружи
    void setUpperText(const QString &text);
    void setLowerText(const QString &text);

private:
    QLabel *upperLabel;
    QLabel *lowerLabel;
    QVBoxLayout *mainLayout;
};

#endif // LOADWIDGET_H
