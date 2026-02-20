// pythonservice.cpp
#include "pythonservice.h"
#include <QDebug>
#include <QElapsedTimer>
#include <QByteArray>

PythonService::PythonService(const QString& scriptPath, QObject* parent)
    : QObject(parent),
    m_process(new QProcess(this)),
    m_scriptPath(scriptPath),
    m_ready(false)
{
    startService();
}

PythonService::~PythonService()
{
    if (m_process && m_process->state() != QProcess::NotRunning) {
        m_process->write("exit\n");
        m_process->waitForBytesWritten(1000);
        m_process->terminate();
        m_process->waitForFinished(2000);
    }
}

bool PythonService::startService()
{
    if (!m_process) return false;

    // separate channels: stderr -> logs, stdout -> responses
    m_process->setProcessChannelMode(QProcess::SeparateChannels);

    // Start python with -u (unbuffered); ensures stdout is flushed
    QStringList args;
    args << "-u" << m_scriptPath;
    m_process->start("python", args);

    if (!m_process->waitForStarted(10000)) {
        qDebug() << "Failed to start Python process.";
        return false;
    }

    // Wait up to 60s for READY (model loading can be slow)
    QByteArray stdoutBuf;
    QElapsedTimer timer;
    timer.start();
    const qint64 READY_TIMEOUT_MS = 60000; // <- можно увеличить при медленном диске/сети

    while (timer.elapsed() < READY_TIMEOUT_MS) {
        // read stderr (logs) and print immediately
        if (m_process->waitForReadyRead(500)) {
            QByteArray err = m_process->readAllStandardError();
            if (!err.isEmpty()) {
                qDebug().noquote() << "Python ERR:" << QString::fromUtf8(err);
            }
            QByteArray out = m_process->readAllStandardOutput();
            if (!out.isEmpty()) {
                stdoutBuf += out;
                // check for READY in accumulated stdout
                if (stdoutBuf.contains("READY")) {
                    qDebug() << "Python READY received.";
                    m_ready = true;
                    return true;
                }
            }
        } else {
            // still waiting; loop
        }
    }

    // Timeout
    qDebug() << "Python did not respond (READY timeout). Collected stdout:";
    qDebug().noquote() << QString::fromUtf8(stdoutBuf);
    QByteArray errLeft = m_process->readAllStandardError();
    if (!errLeft.isEmpty()) qDebug().noquote() << "Python ERR leftover:" << QString::fromUtf8(errLeft);
    return false;
}

float PythonService::getSimilarity(const QString& a, const QString& b)
{
    if (!m_ready) {
        qDebug() << "PythonService not ready; returning 0.0";
        return 0.0f;
    }

    // Формируем команду: a|||b\n
    QByteArray request = a.toUtf8() + "|||" + b.toUtf8() + "\n";
    // Для отладки можно раскомментировать:
    // qDebug() << "SEND_HEX:" << request.toHex();

    qint64 bytesWritten = m_process->write(request);
    if (bytesWritten == -1) {
        qDebug() << "Failed to write to Python process.";
        return 0.0f;
    }
    if (!m_process->waitForBytesWritten(5000)) {
        qDebug() << "Timeout writing to python.";
        return 0.0f;
    }

    // Ожидаем ответ — аккумулируем stdout и ищем первую строку, содержащую число
    QByteArray stdoutBuf;
    QElapsedTimer timer;
    timer.start();
    const qint64 RESPONSE_TIMEOUT_MS = 15000; // <- можно увеличить если модель работает медленно

    while (timer.elapsed() < RESPONSE_TIMEOUT_MS) {
        if (m_process->waitForReadyRead(200)) {
            QByteArray err = m_process->readAllStandardError();
            if (!err.isEmpty()) {
                qDebug().noquote() << "Python ERR:" << QString::fromUtf8(err);
            }

            QByteArray out = m_process->readAllStandardOutput();
            if (!out.isEmpty()) {
                stdoutBuf += out;
                // Разбиваем на строки и ищем первую валидную числовую строку
                QList<QByteArray> lines = stdoutBuf.split('\n');
                for (const QByteArray &ln : lines) {
                    QString s = QString::fromUtf8(ln).trimmed();
                    if (s.isEmpty()) continue;
                    bool ok = false;
                    float v = s.toFloat(&ok);
                    if (ok) {
                        return v;
                    } else {
                        // нечисловая строка — логируем и продолжаем искать
                        qDebug().noquote() << "Python stdout (non-numeric):" << s;
                    }
                }
                // если не нашли, продолжаем ждать (возможно ответ придёт в следующих чанках)
            }
        }
    }

    qDebug() << "Timeout waiting for Python response. Collected stdout:" << QString::fromUtf8(stdoutBuf);
    return 0.0f;
}
