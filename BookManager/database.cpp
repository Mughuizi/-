#include "database.h"

QSqlDatabase Database::db;

bool Database::connect()
{
    // 只测试驱动，不实际连接
    qDebug() << "=== 检查 MySQL 驱动 ===";
    qDebug() << "可用驱动列表:" << QSqlDatabase::drivers();

    // 检查是否有 QMYSQL
    if (QSqlDatabase::isDriverAvailable("QMYSQL")) {
        qDebug() << "✅ MySQL 驱动可用！";
    } else {
        qDebug() << "❌ MySQL 驱动不可用，需要编译";
    }

    return false;  // 暂时返回 false，不继续连接
}

void Database::initTables()
{
    qDebug() << "初始化表";
}

QSqlQuery Database::executeQuery(const QString& sql, const QVariantList& params)
{
    QSqlQuery query;
    return query;
}
