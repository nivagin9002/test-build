#include "loadwidget.h"

LoadWidget::LoadWidget(QWidget *parent) : QWidget(parent) {
    // Устанавливаем минимальный размер, чтобы окно не было точкой
    this->setMinimumSize(400, 150);
    this->setWindowTitle("Поиск документа");

    mainLayout = new QVBoxLayout(this);

    upperLabel = new QLabel("Начало поиска файлов", this);
    // Увеличим шрифт, чтобы его было заметно
    upperLabel->setStyleSheet("font-size: 16px; font-weight: bold; color: #333;");
    upperLabel->setAlignment(Qt::AlignCenter);

    lowerLabel = new QLabel("пожалуйста ожидайте", this);
    lowerLabel->setStyleSheet("font-size: 13px; color: #666;");
    lowerLabel->setAlignment(Qt::AlignCenter);

    mainLayout->addWidget(upperLabel);
    mainLayout->addWidget(lowerLabel);

    // Добавим отступы внутри виджета
    mainLayout->setContentsMargins(20, 20, 20, 20);
    mainLayout->setSpacing(10);

    setLayout(mainLayout);
}
