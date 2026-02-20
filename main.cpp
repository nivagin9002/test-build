#include "Libraries.h"
#include "document_open.h"
#include "file_searcher.h"
#include "loadWidget.h"

void showTop5Results(const SearchResults& results, QWidget* WelcomeWindow) {
    QWidget* resultsWindow = new QWidget();
    resultsWindow->setAttribute(Qt::WA_DeleteOnClose);
    resultsWindow->setWindowTitle("Результаты поиска");
    resultsWindow->setFixedSize(480, 320);

    QVBoxLayout* mainLayout = new QVBoxLayout(resultsWindow);

    // Запрос — одна строка
    QLabel* queryLabel = new QLabel("Ищем: " + results.query);
    queryLabel->setStyleSheet("font-weight: bold;");
    mainLayout->addWidget(queryLabel);

    // Список файлов (название и вес в одну строку)
    QListWidget* filesList = new QListWidget();

    for (const auto& file : results.topFiles) {
        QString itemText = QString("%1  —  %2").arg(file.fileName).arg(file.weight, 0, 'f', 2);
        QListWidgetItem* item = new QListWidgetItem(itemText);
        item->setData(Qt::UserRole, file.filePath);
        item->setData(Qt::UserRole + 1, file.fileName);
        filesList->addItem(item);
    }

    mainLayout->addWidget(filesList);

    // Выбранный файл — крупно и читаемо
    QLabel* selectedLabel = new QLabel("Выбран:");
    selectedLabel->setStyleSheet("font-size: 11px; color: #555;");
    mainLayout->addWidget(selectedLabel);

    QLineEdit* selectedFileDisplay = new QLineEdit();
    selectedFileDisplay->setReadOnly(true);
    selectedFileDisplay->setStyleSheet("font-size: 13px; padding: 6px; background: #f5f5f5;");
    selectedFileDisplay->setPlaceholderText("Выберите файл в списке");
    mainLayout->addWidget(selectedFileDisplay);

    auto updateSelected = [filesList, selectedFileDisplay]() {
        QListWidgetItem* cur = filesList->currentItem();
        if (cur) {
            selectedFileDisplay->setText(cur->data(Qt::UserRole + 1).toString());
        } else {
            selectedFileDisplay->clear();
        }
    };

    QObject::connect(filesList, &QListWidget::currentItemChanged, updateSelected);

    // Кнопки
    QHBoxLayout* buttonLayout = new QHBoxLayout();
    QPushButton* btnOpen = new QPushButton("Открыть");
    QPushButton* btnCancel = new QPushButton("Отмена");
    buttonLayout->addWidget(btnOpen);
    buttonLayout->addWidget(btnCancel);
    mainLayout->addLayout(buttonLayout);

    QObject::connect(btnOpen, &QPushButton::clicked, [=]() mutable {
        QListWidgetItem* currentItem = filesList->currentItem();
        if (currentItem) {
            QString filePath = currentItem->data(Qt::UserRole).toString();
            resultsWindow->close();
            QStringList filePaths;
            for (const auto& file : results.topFiles) {
                filePaths << file.filePath;
            }
            int index = 0;
            for (int i = 0; i < results.topFiles.size(); ++i) {
                if (results.topFiles[i].filePath == filePath) {
                    index = i;
                    break;
                }
            }
            processDocument(filePath, WelcomeWindow, filePaths, index);
        } else {
            QMessageBox::warning(resultsWindow, "Внимание", "Выберите файл из списка.");
        }
    });

    QObject::connect(btnCancel, &QPushButton::clicked, [=]() {
        resultsWindow->close();
        if (WelcomeWindow) WelcomeWindow->show();
    });

    if (filesList->count() > 0) {
        filesList->setCurrentRow(0);
        updateSelected();
    }

    resultsWindow->show();
}

int main(int argc, char *argv[]) {
    QApplication a(argc, argv);

    QWidget* WelcomeWindow = nullptr;
    QStringList filePaths;
    int currentFileIndex = 0;

    WelcomeWindow = new QWidget();
    WelcomeWindow->setWindowTitle("Поиск документа");
    WelcomeWindow->setFixedSize(450, 250);

    QVBoxLayout* layout = new QVBoxLayout(WelcomeWindow);
    QLabel* instructionLabel = new QLabel("Введите параметры поиска:");
    instructionLabel->setStyleSheet("font-size: 16px; font-weight: bold; color: #333;");
    instructionLabel->setAlignment(Qt::AlignCenter);

    QLineEdit* inputField = new QLineEdit();
    inputField->setPlaceholderText("Название файла...");

    QLineEdit* extensionField = new QLineEdit();
    extensionField->setPlaceholderText("Расширение (например: docx)...");

    QPushButton* startButton = new QPushButton("Начать поиск");

    layout->addWidget(instructionLabel);
    layout->addWidget(inputField);
    layout->addWidget(extensionField);
    layout->addWidget(startButton);

    // Добавлен mutable для возможности изменения currentFileIndex
    QObject::connect(startButton, &QPushButton::clicked, [=]() mutable {
        QString name = inputField->text().trimmed();
        QString ext = extensionField->text().trimmed().remove('.');


        if (name.isEmpty()) {
            QMessageBox::warning(WelcomeWindow, "Внимание", "Введите название!");
            return;
        }
        else if (ext.isEmpty()) {
            QMessageBox::warning(WelcomeWindow, "Внимание", "Введите расширение!");
            return;
        }

        // Сохраняем расширение в переменную (для будущей логики поиска)
        QString targetExtension = ext;
        qDebug() << "Поиск файла:" << name << "с расширением:" << targetExtension;
        WelcomeWindow->hide();
        LoadWidget loader;
        loader.show();

        // Позволяем Qt отрисовать виджет сразу
        QCoreApplication::processEvents();
        // Выполняем поиск
        filePaths = main_file_searcher(ext, name);
        
        // Получаем топ-5 результатов для отображения
        SearchResults top5Results = getTop5Results(ext, name);

        currentFileIndex = 0;
        if (!filePaths.isEmpty()) {
            loader.hide();
            // Показываем окно с топ-5 результатами
            if (!top5Results.topFiles.isEmpty()) {
                showTop5Results(top5Results, WelcomeWindow);
            } else {
                // Если топ-5 пуст, открываем первый файл как раньше
                processDocument(filePaths[currentFileIndex], WelcomeWindow, filePaths, currentFileIndex);
            }
        } else {
            loader.hide();
            QMessageBox::information(WelcomeWindow, "Результаты поиска", "Файлы не найдены.");
            WelcomeWindow->show();
        }
    });

    WelcomeWindow->show();
    return a.exec();
}
