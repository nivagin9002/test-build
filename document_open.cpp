#include "document_open.h"

void processDocument(const QString& filePath, QWidget* WelcomeWindow, QStringList filePaths, int currentFileIndex) {
    QString pdfPath = QDir::currentPath() + "/temp_render.pdf";

    QAxObject* word = new QAxObject("Word.Application");
    if (!word || word->isNull()) {
        QMessageBox::critical(nullptr, "Ошибка", "Microsoft Word не установлен!");
        if (WelcomeWindow) WelcomeWindow->show();
        return;
    }

    word->setProperty("Visible", false);
    word->setProperty("DisplayAlerts", 0);

    QAxObject* documents = word->querySubObject("Documents");
    QAxObject* doc = documents->querySubObject("Open(const QString&, bool, bool)",
                                               QDir::toNativeSeparators(filePath), false, true);

    if (doc) {
        if (QFile::exists(pdfPath)) QFile::remove(pdfPath);
        doc->dynamicCall("ExportAsFixedFormat(const QString&, int)", QDir::toNativeSeparators(pdfPath), 17);
        QThread::msleep(1500);
        doc->dynamicCall("Close(bool)", false);
    }
    word->dynamicCall("Quit()");

    QPixmap finalPixmap;
    if (QFile::exists(pdfPath)) {
        QPdfDocument pdfDoc;
        if (pdfDoc.load(pdfPath) == QPdfDocument::Error::None) {
            QImage pageImage = pdfDoc.render(0, QSize(1200, 1600));
            finalPixmap = QPixmap::fromImage(pageImage);
        }
        QFile::remove(pdfPath);
    }

    QWidget* resultWindow = new QWidget();
    resultWindow->setAttribute(Qt::WA_DeleteOnClose);
    resultWindow->setWindowTitle("Результат поиска");
    resultWindow->resize(900, 1000);

    QVBoxLayout* mainLayout = new QVBoxLayout(resultWindow);

    QLabel* imageLabel = new QLabel();
    imageLabel->setAlignment(Qt::AlignCenter);
    if (!finalPixmap.isNull()) {
        imageLabel->setPixmap(finalPixmap.scaled(800, 800, Qt::KeepAspectRatio, Qt::SmoothTransformation));
    } else {
        imageLabel->setText("Не удалось загрузить предпросмотр: " + QFileInfo(filePath).fileName());
    }
    mainLayout->addWidget(imageLabel);

    QLabel* questionLabel = new QLabel("Это тот файл который вы ищете?");
    questionLabel->setAlignment(Qt::AlignCenter);
    mainLayout->addWidget(questionLabel);

    QHBoxLayout* buttonLayout = new QHBoxLayout();
    QPushButton* btnYes = new QPushButton("ДА");
    QPushButton* btnNo = new QPushButton("НЕТ");
    buttonLayout->addWidget(btnYes);
    buttonLayout->addWidget(btnNo);
    mainLayout->addLayout(buttonLayout);

    QLineEdit* pathDisplay = new QLineEdit(QDir::toNativeSeparators(filePath));
    pathDisplay->setReadOnly(true);
    pathDisplay->hide();
    mainLayout->addWidget(pathDisplay);

    QObject::connect(btnYes, &QPushButton::clicked, [=]() {
        pathDisplay->show();
        btnYes->setEnabled(false);
        btnNo->setEnabled(false);
        QMessageBox::information(resultWindow, "Найдено", "Вы можете скопировать путь ниже.");
    });

    QObject::connect(btnNo, &QPushButton::clicked, [=]() mutable {
        resultWindow->close();
        currentFileIndex++;
        if (currentFileIndex < filePaths.size()) {
            processDocument(filePaths[currentFileIndex], WelcomeWindow, filePaths, currentFileIndex);
        } else {
            currentFileIndex = 0;
            QMessageBox::information(nullptr, "Конец списка", "Больше подходящих файлов не найдено.");
            if (WelcomeWindow) WelcomeWindow->show();
        }
    });

    resultWindow->show();
}
