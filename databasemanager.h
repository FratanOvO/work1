#ifndef DATABASEMANAGER_H
#define DATABASEMANAGER_H

#include <QString>
#include <QSqlDatabase>
#include <QSqlQuery>
#include <QSqlError>
#include <QDateTime>
#include <QCryptographicHash>
#include <QUuid>
#include <QDebug>

// 数据库管理类：负责所有与 SQLite 数据库的交互操作
class DatabaseManager
{
public:
    explicit DatabaseManager(const QString &dbPath = "login_system.db");
    ~DatabaseManager();

    // 用户管理
    bool registerUser(const QString &username, const QString &password);
    bool verifyPassword(const QString &username, const QString &password);
    bool userExists(const QString &username);
    bool deleteUser(const QString &username);  // 注销账户（删除用户+登录日志）
    QStringList getAllUsernames();              // 获取所有用户名列表

    // 人脸数据管理
    bool saveFaceImagePath(const QString &username, const QString &imagePath);
    QString getFaceImagePath(const QString &username);

    // 登录日志
    void addLoginLog(const QString &username, const QString &method, bool success);
    QList<QStringList> getRecentLogs(int count = 10);

private:
    // 密码加密：使用 SHA-256 算法 + 随机盐值
    QString hashPassword(const QString &password, const QString &salt);

    QSqlDatabase m_db;
    QString m_dbPath;
};

#endif // DATABASEMANAGER_H
