// 全局日志总线：任何线程都可以写，界面按行接收。
#pragma once

#include <QObject>
#include <QString>
#include <QMutex>
#include <QStringList>

namespace ac {

class Log : public QObject {
    Q_OBJECT
public:
    static Log& instance();

    void add(const QString& text);           // 任意线程调用
    QStringList history() const;
    void clear();

    // 日志同时落盘：出问题时可以直接把文件发出来排查（界面上只有内存里的最近记录）
    void enableFileSink(const QString& filePath);  // 传空串关闭
    QString fileSink() const;

signals:
    void line(const QString& text);

private:
    Log() = default;
    void writeFileLine(const QString& line);   // 调用方不要持锁
    mutable QMutex m_mu;
    QStringList m_lines;

    mutable QMutex m_fmu;
    QString m_filePath;
    qint64 m_fileBytes = 0;
};

inline void logLine(const QString& t) { Log::instance().add(t); }

}  // namespace ac
