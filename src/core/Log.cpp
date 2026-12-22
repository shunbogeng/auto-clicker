#include "core/Log.h"

#include <QDateTime>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QTextStream>

namespace ac {

Log& Log::instance() {
    static Log inst;
    return inst;
}

void Log::add(const QString& text) {
    const QDateTime now = QDateTime::currentDateTime();
    const QString line = QString("[%1] %2").arg(now.toString("HH:mm:ss"), text);
    {
        QMutexLocker lock(&m_mu);
        m_lines.append(line);
        if (m_lines.size() > 20000) m_lines.removeFirst();
    }
    writeFileLine(QString("[%1] %2").arg(now.toString("yyyy-MM-dd HH:mm:ss.zzz"), text));
    emit this->line(line);
}

void Log::enableFileSink(const QString& filePath) {
    QMutexLocker lock(&m_fmu);
    m_filePath = filePath;
    m_fileBytes = 0;
    if (!m_filePath.isEmpty()) {
        QDir().mkpath(QFileInfo(m_filePath).absolutePath());
        m_fileBytes = QFileInfo(m_filePath).size();
    }
}

QString Log::fileSink() const {
    QMutexLocker lock(&m_fmu);
    return m_filePath;
}

// 单文件超过 2MB 就滚到 .1（只保留一份历史），避免长跑把磁盘写满
void Log::writeFileLine(const QString& line) {
    QMutexLocker lock(&m_fmu);
    if (m_filePath.isEmpty()) return;
    constexpr qint64 kMaxBytes = 2 * 1024 * 1024;
    if (m_fileBytes > kMaxBytes) {
        const QString old = m_filePath + ".1";
        QFile::remove(old);
        QFile::rename(m_filePath, old);
        m_fileBytes = 0;
    }
    QFile f(m_filePath);
    if (!f.open(QIODevice::WriteOnly | QIODevice::Append)) return;
    const QByteArray data = (line + "\n").toUtf8();
    f.write(data);
    f.close();
    m_fileBytes += data.size();
}

QStringList Log::history() const {
    QMutexLocker lock(&m_mu);
    return m_lines;
}

void Log::clear() {
    QMutexLocker lock(&m_mu);
    m_lines.clear();
}

}  // namespace ac
