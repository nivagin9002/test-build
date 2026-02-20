#ifndef PYTHONSERVICE_H
#define PYTHONSERVICE_H

#include <QObject>
#include <QProcess>
#include <QString>

class PythonService : public QObject
{
    Q_OBJECT

public:
    explicit PythonService(const QString& scriptPath, QObject* parent = nullptr);
    ~PythonService();

    float getSimilarity(const QString& a, const QString& b);

private:
    bool startService();
    QProcess* m_process;
    QString m_scriptPath;
    bool m_ready;
};

#endif // PYTHONSERVICE_H
