#ifndef DATABASE_H
#define DATABASE_H

#include <QSqlDatabase>
#include <QSqlQuery>
#include <QSqlError>
#include <QDebug>
#include <QVariantList>

class Database
{
public:
    static bool connect();
    static void initTables();
    static QSqlQuery executeQuery(const QString& sql, const QVariantList& params = {});

private:
    static QSqlDatabase db;
};

#endif // DATABASE_H
