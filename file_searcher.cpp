#include "file_searcher.h"

    /* ЧЕРНЫЙ СПИСОК ПАПОК
        * Сюда вписаны папки, которые гарантированно являются системными.
        * Даже если у нас есть к ним доступ, заходить в них нет смысла,
    * так как там хранятся только служебные данные ОС.
            */
        const vector<string> GLOBAL_BLACKLIST = {
        "Qt",
        "System Volume Information", // Информация о точках восстановления (доступ запрещен)
        "Recovery",                  // Файлы восстановления системы
        "PerfLogs",                  // Системные журналы производительности
        "Local Settings",            // Устаревшие ссылки на папки настроек
        "Boot",                      // Файлы загрузчика Windows
        "EFI"                        // Раздел загрузки UEFI
};



    /* ФУНКЦИЯ ФИЛЬТРАЦИИ
        * Проверяет, является ли файл/папка "опасной" или системной.
                                         */
        bool is_strictly_system(const fs::path& p) {
    try {
        // 1. Извлекаем имя файла или папки (например, "Windows")
        string name = p.filename().string();
        if (name.empty()) return false;

        // 2. Сравниваем с черным списком (без учета регистра букв)
        for (const auto& entry : GLOBAL_BLACKLIST) {
            if (_stricmp(name.c_str(), entry.c_str()) == 0) return true;
        }

        // 3. Низкоуровневая проверка атрибутов через Windows API
        // Нам нужно отсечь то, что скрыто самой операционной системой
        DWORD attr = GetFileAttributesW(p.c_str());
        if (attr != INVALID_FILE_ATTRIBUTES) {

                /* FILE_ATTRIBUTE_SYSTEM: Пометка "Системный файл"
                * FILE_ATTRIBUTE_HIDDEN: Пометка "Скрытый файл"
                                          * FILE_ATTRIBUTE_REPARSE_POINT: Ссылки (Symlinks).
                                                                               * Если не пропускать ссылки, программа может зациклиться.
                        */
                    if (attr & (FILE_ATTRIBUTE_SYSTEM | FILE_ATTRIBUTE_HIDDEN | FILE_ATTRIBUTE_REPARSE_POINT)) {
                return true;
            }
        }
    } catch (...) {
        // Если не удалось даже прочитать атрибуты — считаем объект системным от греха подальше
        return true;
    }
    return false;
}


    /* ФУНКЦИЯ ПОИСКА ДИСКОВ
         * Находит все "живые" носители данных (HDD, SSD, USB).
                 */
    vector<string> get_safe_drives() {
    vector<string> drives;
    char buffer[256];
    // Получаем строку вида "C:\<null>D:\<null><null>"
    DWORD res = GetLogicalDriveStringsA(sizeof(buffer), buffer);

    if (res > 0 && res < sizeof(buffer)) {
        char* drive = buffer;
        while (*drive) {
            UINT type = GetDriveTypeA(drive);
            // Берем только фиксированные диски (HDD/SSD) и съемные (флешки)
            if (type == DRIVE_FIXED || type == DRIVE_REMOVABLE) {
                drives.push_back(drive);
            }
            drive += strlen(drive) + 1; // Переходим к следующей букве диска
        }
    }
    return drives;
}

static QString resolvePythonScriptPath() {
    QStringList candidates;
    candidates << QCoreApplication::applicationDirPath() + "/Transformer-model.py";
    candidates << QCoreApplication::applicationDirPath() + "/../Transformer-model.py";
    candidates << QCoreApplication::applicationDirPath() + "/../../Transformer-model.py";
    candidates << QDir::currentPath() + "/Transformer-model.py";
    candidates << QDir::currentPath() + "/../Transformer-model.py";
    for (const QString& p : candidates) {
        if (QFile::exists(p)) return QDir::cleanPath(QFileInfo(p).absoluteFilePath());
    }
    return QDir::cleanPath(QCoreApplication::applicationDirPath() + "/Transformer-model.py");
}

static PythonService* getPythonService() {
    static PythonService* service = nullptr;

    if (!service) {
        QString path_py = resolvePythonScriptPath();
        service = new PythonService(path_py);
    }

    return service;
}

QStringList main_file_searcher(QString ext,QString search) {
    SetConsoleOutputCP(CP_UTF8);
    SetConsoleCP(CP_UTF8);

    QString path_py = resolvePythonScriptPath();
    PythonService* m_service = getPythonService();
    QList<QPair<float, QString>> results;

    /*string ext;
    cout << "=== Ultra-Stable File Search 2026 ===" << endl;

    cout << "Введите расширение для поиска (например, txt): ";
    getline(cin, ext);*/

    // Авто-исправление: если пользователь ввел "png", делаем ".png"
    if (ext[0] != '.') ext = "." + ext;

    long long count_py = 0; // Счетчик найденных файлов

    // Проходим циклом по всем найденным дискам
    for (const string& root : get_safe_drives()) {
        //cout << "\n[!] Начинаю сканирование диска: " << root << endl;

        try {

                /* Создаем рекурсивный итератор.
                     * skip_permission_denied — важный флаг: не вылетать, если папка защищена.
                        */
                    auto it = fs::recursive_directory_iterator(root,
                                                   fs::directory_options::skip_permission_denied);

            for (; it != fs::end(it); ++it) {
                try {
                    const auto& path = it->path();

                    // ПРОВЕРКА НА СИСТЕМНОСТЬ
                    if (is_strictly_system(path)) {
                        // Если это папка — запрещаем итератору заходить внутрь (экономим время)
                        if (it->is_directory()) it.disable_recursion_pending();
                        continue;
                    }

                    // ПРОВЕРКА ФАЙЛА
                    if (fs::is_regular_file(path)) {
                        // Сравниваем расширение файла с введенным пользователем
                        if (path.extension().string() == ext) {

                                /* В C++20 u8string() возвращает тип char8_t.
                                     * Чтобы вывести его через обычный cout, копируем данные в простой string.
                                        */
                            // 1. Получаем имя файла без расширения (из std::filesystem::path)
                            auto u8name = path.stem().u8string();
                            std::string std_filename(u8name.begin(), u8name.end());

                            // 2. Получаем полный путь (для хранения в списке результатов)
                            auto u8path = path.u8string();
                            std::string std_full_path(u8path.begin(), u8path.end());

                            // 3. Вычисляем схожесть (передаем имя файла в нейросеть)
                            // Допустим, second - это то, что мы ищем
                            float val = m_service->getSimilarity(QString::fromStdString(std_filename), search);
                            count_py++;
                            qDebug() << count_py << " " << val << " " << QString::fromStdString(std_filename);

                            // 4. Проверяем порог и добавляем в список
                            if (val > 0.5) {
                                // ВАЖНО: Используем QString::fromStdString для конвертации
                                QString qPath = QString::fromStdString(std_full_path);

                                // Добавляем в результаты (пара: оценка и путь)
                                results.append(qMakePair(val, qPath));
                            }


                        }
                    }
                }
                catch (...) {
                    // Ошибка доступа к конкретному файлу — просто идем дальше
                    it.disable_recursion_pending();
                    continue;
                }
            }
        }
        catch (...) {
            // Ошибка доступа к самому корню диска
            continue;
        }
    }

    // cout << "\n" << string(40, '=') << endl;
    // cout << "Поиск завершен успешно!" << endl;
    // cout << "Всего найдено файлов: " << count << endl;

    // 1. Сортируем список по убыванию значения 'val' (первый элемент пары)
    std::sort(results.begin(), results.end(), [](const QPair<float, QString> &a, const QPair<float, QString> &b) {
        return a.first > b.first;
    });

    // 2. Создаем итоговый QStringList и берем максимум 15 лучших
    QStringList filePaths;
    int count = qMin(results.size(), 15);

    for (int i = 0; i < count; ++i) {
        filePaths << results.at(i).second;
        qDebug() << "Топ" << (i + 1) << ":" << results.at(i).second << "с весом" << results.at(i).first;
    }
    //system("pause"); // Чтобы консоль не закрылась сразу
    return filePaths;
}

SearchResults getTop5Results(QString ext, QString search) {
    SetConsoleOutputCP(CP_UTF8);
    SetConsoleCP(CP_UTF8);

    QString path_py = resolvePythonScriptPath();
    PythonService* m_service = getPythonService();
    QList<QPair<float, QString>> results;

    // Авто-исправление: если пользователь ввел "png", делаем ".png"
    if (ext[0] != '.') ext = "." + ext;

    long long count_py = 0;

    // Проходим циклом по всем найденным дискам
    for (const string& root : get_safe_drives()) {
        try {
            auto it = fs::recursive_directory_iterator(root,
                                           fs::directory_options::skip_permission_denied);

            for (; it != fs::end(it); ++it) {
                try {
                    const auto& path = it->path();

                    if (is_strictly_system(path)) {
                        if (it->is_directory()) it.disable_recursion_pending();
                        continue;
                    }

                    if (fs::is_regular_file(path)) {
                        if (path.extension().string() == ext) {
                            auto u8name = path.stem().u8string();
                            std::string std_filename(u8name.begin(), u8name.end());

                            auto u8path = path.u8string();
                            std::string std_full_path(u8path.begin(), u8path.end());

                            float val = m_service->getSimilarity(QString::fromStdString(std_filename), search);
                            count_py++;
                            qDebug() << count_py << " " << val << " " << QString::fromStdString(std_filename);

                            if (val > 0.5) {
                                QString qPath = QString::fromStdString(std_full_path);
                                results.append(qMakePair(val, qPath));
                            }
                        }
                    }
                }
                catch (...) {
                    it.disable_recursion_pending();
                    continue;
                }
            }
        }
        catch (...) {
            continue;
        }
    }

    // Сортируем список по убыванию значения 'val'
    std::sort(results.begin(), results.end(), [](const QPair<float, QString> &a, const QPair<float, QString> &b) {
        return a.first > b.first;
    });

    // Создаем структуру результатов с топ-5 файлами
    SearchResults searchResults;
    searchResults.query = search;
    
    int count = qMin(results.size(), 5);

    for (int i = 0; i < count; ++i) {
        FileResult result;
        result.filePath = results.at(i).second;
        result.fileName = QFileInfo(results.at(i).second).fileName();
        result.weight = results.at(i).first;
        searchResults.topFiles.append(result);
    }

    return searchResults;
}
