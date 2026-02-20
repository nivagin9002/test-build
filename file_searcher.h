#ifndef FILE_SEARCHER_H
#define FILE_SEARCHER_H
#include "Libraries.h"
#include "pythonservice.h"
using namespace std;
namespace fs = filesystem; // Сокращение для удобства (C++17 и выше)

struct FileResult {
    QString fileName;
    QString filePath;
    float weight;
};

struct SearchResults {
    QString query;
    QList<FileResult> topFiles;
};

bool is_strictly_system(const fs::path& p);
vector<string> get_safe_drives();
QStringList main_file_searcher(const QString ext,const QString search);
SearchResults getTop5Results(const QString ext, const QString search);

#endif // FILE_SEARCHER_H
