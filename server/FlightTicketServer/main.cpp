#include <QCoreApplication>
#include <QLocale>
#include <QTranslator>
#include "DatabaseManager.h"

int main(int argc, char *argv[])
{
    QCoreApplication a(argc, argv);

    QTranslator translator;
    const QStringList uiLanguages = QLocale::system().uiLanguages();
    for (const QString &locale : uiLanguages) {
        const QString baseName = "FlightTicketServer_" + QLocale(locale).name();
        if (translator.load(":/i18n/" + baseName)) {
            a.installTranslator(&translator);
            break;
        }
    }

    // 初始化数据库
    if (DatabaseManager::instance().connect("flight_system.db")) {
        qDebug() << "数据库初始化成功。";
    } else {
        qCritical() << "数据库初始化失败。";
        return -1;
    }

    return a.exec();
}
