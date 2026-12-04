#include "app/MainWindow.h"
#include "app/Theme.h"
#include "core/AppPaths.h"
#include "core/Logging.h"
#include "storage/Database.h"
#include "storage/SettingsRepository.h"

#include <QApplication>
#include <QMessageBox>

int main(int argc, char *argv[])
{
    laurel::theme::applyHighDpiPolicy();

    QApplication app(argc, argv);
    QCoreApplication::setOrganizationName(QStringLiteral("laurel"));
    QCoreApplication::setOrganizationDomain(QStringLiteral("laurel.local"));
    QCoreApplication::setApplicationName(QStringLiteral("laurel"));
    QCoreApplication::setApplicationVersion(QStringLiteral(LAUREL_VERSION));

    laurel::logging::init();
    laurel::theme::apply(app);

    qInfo().noquote() << QStringLiteral("laurel %1 启动，数据目录：%2")
                             .arg(QStringLiteral(LAUREL_VERSION),
                                  laurel::AppPaths::dataDirectory());

    laurel::AppPaths::ensureDataDirectory();

    laurel::Database database;
    auto opened = database.open(laurel::AppPaths::databaseFile());
    if (!opened) {
        qCritical().noquote() << QStringLiteral("打开数据库失败：%1").arg(opened.errorMessage());
        QMessageBox::critical(nullptr, QStringLiteral("启动失败"),
                              QStringLiteral("无法打开数据库：\n%1\n\n数据目录：\n%2")
                                  .arg(opened.errorMessage(), laurel::AppPaths::dataDirectory()));
        return 1;
    }

    auto migrated = database.migrate();
    if (!migrated) {
        qCritical().noquote() << QStringLiteral("数据库迁移失败：%1").arg(migrated.errorMessage());
        QMessageBox::critical(nullptr, QStringLiteral("启动失败"),
                              QStringLiteral("数据库结构初始化失败：\n%1")
                                  .arg(migrated.errorMessage()));
        return 2;
    }

    laurel::SettingsRepository settings(database);
    const auto level = settings.value(QLatin1String(laurel::settings::kLogLevel),
                                      QStringLiteral("info"));
    laurel::logging::setMinimumLevel(
        laurel::logging::levelFromName(level.ok() ? level.value() : QStringLiteral("info")));

    laurel::MainWindow window(database, settings);
    window.show();

    const int exitCode = app.exec();
    qInfo().noquote() << QStringLiteral("laurel 退出，代码 %1").arg(exitCode);
    laurel::logging::shutdown();
    return exitCode;
}
