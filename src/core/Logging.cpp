#include "core/Logging.h"

#include "core/AppPaths.h"

#include <QDateTime>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QLoggingCategory>
#include <QMutex>
#include <QMutexLocker>
#include <QRegularExpression>

#include <cstdio>

namespace laurel::logging {
namespace {

constexpr qint64 kMaxFileSize = 5 * 1024 * 1024;
constexpr int kMaxRotatedFiles = 3;
// TEST ONLY: Windows 平台插件（QPA）日志用于排查窗口渲染问题。
constexpr char kWindowsPlatformCategoryPrefix[] = "qt.qpa.";

QMutex g_mutex;
QFile *g_file = nullptr;
QString g_path;
Level g_minimum = Level::Info;
QtMessageHandler g_previousHandler = nullptr;

Level levelForMessageType(QtMsgType type)
{
    switch (type) {
    case QtDebugMsg:
        return Level::Debug;
    case QtInfoMsg:
        return Level::Info;
    case QtWarningMsg:
        return Level::Warning;
    case QtCriticalMsg:
    case QtFatalMsg:
        return Level::Critical;
    }
    return Level::Info;
}

void rotateIfNeeded()
{
    if (!g_file || !g_file->isOpen() || g_file->size() < kMaxFileSize)
        return;

    g_file->close();
    QFile::remove(QStringLiteral("%1.%2").arg(g_path).arg(kMaxRotatedFiles));
    for (int index = kMaxRotatedFiles - 1; index >= 1; --index) {
        const QString from = QStringLiteral("%1.%2").arg(g_path).arg(index);
        const QString to = QStringLiteral("%1.%2").arg(g_path).arg(index + 1);
        if (QFile::exists(from)) {
            QFile::remove(to);
            QFile::rename(from, to);
        }
    }
    QFile::rename(g_path, g_path + QStringLiteral(".1"));
    g_file->open(QIODevice::WriteOnly | QIODevice::Append | QIODevice::Text);
}

bool isWindowsPlatformLog(const QMessageLogContext &context)
{
    return context.category != nullptr
        && qstrncmp(context.category, kWindowsPlatformCategoryPrefix,
                    sizeof(kWindowsPlatformCategoryPrefix) - 1) == 0;
}

void messageHandler(QtMsgType type, const QMessageLogContext &context, const QString &message)
{
    const Level level = levelForMessageType(type);
    const bool platformLog = isWindowsPlatformLog(context);

    // TEST ONLY: qt.qpa.* 的调试日志不受日志级别过滤，始终写入文件供日志页查看。
    if (level >= g_minimum || platformLog) {
        QString location;
        if (context.file) {
            location = QStringLiteral(" (%1:%2)").arg(QFileInfo(context.file).fileName()).arg(context.line);
        }
        const QString text = platformLog
            ? QStringLiteral("[%1] %2").arg(QString::fromLatin1(context.category), message)
            : message;
        const QString line = QStringLiteral("%1 [%2] %3%4")
                                 .arg(QDateTime::currentDateTime().toString(
                                          QStringLiteral("yyyy-MM-dd HH:mm:ss.zzz")),
                                      levelName(level), text, location);

        QMutexLocker locker(&g_mutex);
        if (g_file && g_file->isOpen()) {
            rotateIfNeeded();
            g_file->write(line.toUtf8());
            g_file->write("\n");
            g_file->flush();
        }
    }

    if (g_previousHandler) {
        g_previousHandler(type, context, message);
        return;
    }
    fprintf(stderr, "%s\n", qPrintable(message));
    fflush(stderr);
}

} // namespace

void init()
{
    QMutexLocker locker(&g_mutex);
    if (g_file)
        return;

    const QString directory = AppPaths::logDirectory();
    if (!QDir().mkpath(directory)) {
        fprintf(stderr, "laurel: cannot create log directory %s\n", qPrintable(directory));
        return;
    }

    g_path = AppPaths::logFile();
    g_file = new QFile(g_path);
    if (!g_file->open(QIODevice::WriteOnly | QIODevice::Append | QIODevice::Text)) {
        delete g_file;
        g_file = nullptr;
        fprintf(stderr, "laurel: cannot open log file %s\n", qPrintable(g_path));
        return;
    }

    g_previousHandler = qInstallMessageHandler(messageHandler);

    // TEST ONLY: 打开 Windows 平台插件的窗口/渲染相关调试输出，便于在日志页排查渲染问题。
    QLoggingCategory::setFilterRules(QStringLiteral(
        "qt.qpa.window.debug=true\n"
        "qt.qpa.backingstore.debug=true\n"
        "qt.qpa.events.debug=true\n"
        "qt.qpa.screen.debug=true\n"
        "qt.qpa.windowclass.debug=true\n"
        "qt.qpa.theme.debug=true\n"
        "qt.qpa.gl.debug=true"));

    const QString header = QStringLiteral("===== laurel %1 session start =====")
                               .arg(QString::fromLatin1(LAUREL_VERSION));
    g_file->write(header.toUtf8());
    g_file->write("\n");
    g_file->write(QStringLiteral("data dir: %1\n").arg(AppPaths::dataDirectory()).toUtf8());
    g_file->flush();
}

void shutdown()
{
    QMutexLocker locker(&g_mutex);
    if (!g_file)
        return;
    g_previousHandler = qInstallMessageHandler(g_previousHandler);
    g_file->close();
    delete g_file;
    g_file = nullptr;
}

void setMinimumLevel(Level level)
{
    QMutexLocker locker(&g_mutex);
    g_minimum = level;
}

Level minimumLevel()
{
    QMutexLocker locker(&g_mutex);
    return g_minimum;
}

Level levelFromName(const QString &name)
{
    const QString normalized = name.trimmed().toLower();
    if (normalized == QLatin1String("debug"))
        return Level::Debug;
    if (normalized == QLatin1String("warning"))
        return Level::Warning;
    if (normalized == QLatin1String("critical") || normalized == QLatin1String("error"))
        return Level::Critical;
    return Level::Info;
}

QString levelName(Level level)
{
    switch (level) {
    case Level::Debug:
        return QStringLiteral("DEBUG");
    case Level::Info:
        return QStringLiteral("INFO");
    case Level::Warning:
        return QStringLiteral("WARN");
    case Level::Critical:
        return QStringLiteral("ERROR");
    }
    return QStringLiteral("INFO");
}

QString logFilePath()
{
    QMutexLocker locker(&g_mutex);
    return g_path.isEmpty() ? AppPaths::logFile() : g_path;
}

QStringList readTail(int maxLines)
{
    QFile file(logFilePath());
    if (!file.open(QIODevice::ReadOnly | QIODevice::Text))
        return {};

    QStringList incoming;
    const qint64 size = file.size();
    const qint64 maxBytes = 2 * 1024 * 1024;
    if (size > maxBytes)
        file.seek(size - maxBytes);

    const QString text = QString::fromUtf8(file.readAll());
    incoming = text.split(QRegularExpression(QStringLiteral("\r?\n")), Qt::SkipEmptyParts);
    while (incoming.size() > maxLines)
        incoming.removeFirst();
    return incoming;
}

} // namespace laurel::logging
