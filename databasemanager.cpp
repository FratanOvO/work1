#include "databasemanager.h"

// 构造函数：打开数据库连接并创建数据表
DatabaseManager::DatabaseManager(const QString &dbPath)
    : m_dbPath(dbPath)
{
    // 使用 SQLite 驱动创建数据库连接
    m_db = QSqlDatabase::addDatabase("QSQLITE");
    m_db.setDatabaseName(m_dbPath);

    if (!m_db.open()) {
        qCritical() << "无法打开数据库:" << m_db.lastError().text();
        return;
    }

    // 创建用户表：存储用户名、密码哈希、盐值、人脸图片路径
    QSqlQuery query;
    query.exec("CREATE TABLE IF NOT EXISTS users ("
               "username TEXT PRIMARY KEY,"
               "password_hash TEXT NOT NULL,"
               "salt TEXT NOT NULL,"
               "face_image_path TEXT)");

    // 创建登录日志表：记录每次登录的详细信息
    query.exec("CREATE TABLE IF NOT EXISTS login_history ("
               "id INTEGER PRIMARY KEY AUTOINCREMENT,"
               "username TEXT,"
               "login_time TEXT,"
               "login_method TEXT,"
               "success INTEGER)");

    qDebug() << "数据库初始化成功";
}

DatabaseManager::~DatabaseManager()
{
    if (m_db.isOpen())
        m_db.close();
}

// SHA-256 密码哈希：盐值 + 密码 组合后计算哈希，防止彩虹表攻击
QString DatabaseManager::hashPassword(const QString &password, const QString &salt)
{
    QString combined = salt + password;
    QByteArray hash = QCryptographicHash::hash(
        combined.toUtf8(), QCryptographicHash::Sha256);
    return hash.toHex();
}

// 用户注册：生成随机盐值，计算密码哈希，存入数据库
bool DatabaseManager::registerUser(const QString &username, const QString &password)
{
    if (userExists(username)) {
        qWarning() << "用户已存在:" << username;
        return false;
    }

    // 生成随机盐值（每次注册的盐值都不同，增加安全性）
    QString salt = QUuid::createUuid().toString(QUuid::WithoutBraces);
    QString hash = hashPassword(password, salt);

    QSqlQuery query;
    query.prepare("INSERT INTO users (username, password_hash, salt) "
                  "VALUES (?, ?, ?)");
    query.addBindValue(username);
    query.addBindValue(hash);
    query.addBindValue(salt);

    if (!query.exec()) {
        qWarning() << "注册失败:" << query.lastError().text();
        return false;
    }

    qDebug() << "用户注册成功:" << username;
    return true;
}

// 密码验证：取出该用户的盐值，重新计算哈希并比对
bool DatabaseManager::verifyPassword(const QString &username, const QString &password)
{
    QSqlQuery query;
    query.prepare("SELECT password_hash, salt FROM users WHERE username = ?");
    query.addBindValue(username);

    if (!query.exec() || !query.next())
        return false;

    QString storedHash = query.value(0).toString();
    QString salt = query.value(1).toString();
    QString inputHash = hashPassword(password, salt);

    return storedHash == inputHash;
}

// 检查用户是否已注册
bool DatabaseManager::userExists(const QString &username)
{
    QSqlQuery query;
    query.prepare("SELECT COUNT(*) FROM users WHERE username = ?");
    query.addBindValue(username);

    if (query.exec() && query.next())
        return query.value(0).toInt() > 0;
    return false;
}

// 注销账户：删除用户及其所有登录日志
bool DatabaseManager::deleteUser(const QString &username)
{
    QSqlQuery query;

    // 先删除登录日志
    query.prepare("DELETE FROM login_history WHERE username = ?");
    query.addBindValue(username);
    if (!query.exec()) {
        qWarning() << "删除登录日志失败:" << query.lastError().text();
        return false;
    }

    // 再删除用户
    query.prepare("DELETE FROM users WHERE username = ?");
    query.addBindValue(username);
    if (!query.exec()) {
        qWarning() << "删除用户失败:" << query.lastError().text();
        return false;
    }

    return true;
}

// 获取所有用户名列表
QStringList DatabaseManager::getAllUsernames()
{
    QStringList usernames;
    QSqlQuery query("SELECT username FROM users ORDER BY username");
    while (query.next()) {
        usernames.append(query.value(0).toString());
    }
    return usernames;
}

// 保存用户人脸图片路径到数据库
bool DatabaseManager::saveFaceImagePath(const QString &username, const QString &imagePath)
{
    QSqlQuery query;
    query.prepare("UPDATE users SET face_image_path = ? WHERE username = ?");
    query.addBindValue(imagePath);
    query.addBindValue(username);

    if (!query.exec()) {
        qWarning() << "保存人脸路径失败:" << query.lastError().text();
        return false;
    }
    return true;
}

// 获取用户注册时的人脸图片路径
QString DatabaseManager::getFaceImagePath(const QString &username)
{
    QSqlQuery query;
    query.prepare("SELECT face_image_path FROM users WHERE username = ?");
    query.addBindValue(username);

    if (query.exec() && query.next())
        return query.value(0).toString();
    return "";
}

// 记录登录日志（用于登录日志仪表盘展示）
void DatabaseManager::addLoginLog(const QString &username, const QString &method, bool success)
{
    QSqlQuery query;
    query.prepare("INSERT INTO login_history (username, login_time, login_method, success) "
                  "VALUES (?, ?, ?, ?)");
    query.addBindValue(username);
    query.addBindValue(QDateTime::currentDateTime().toString("yyyy-MM-dd hh:mm:ss"));
    query.addBindValue(method);
    query.addBindValue(success ? 1 : 0);
    query.exec();
}

// 获取最近的登录日志（按时间倒序）
QList<QStringList> DatabaseManager::getRecentLogs(int count)
{
    QList<QStringList> logs;
    QSqlQuery query;
    query.prepare("SELECT username, login_time, login_method, success "
                  "FROM login_history ORDER BY id DESC LIMIT ?");
    query.addBindValue(count);

    if (query.exec()) {
        while (query.next()) {
            QStringList row;
            row << query.value(0).toString()   // 用户名
                << query.value(1).toString()   // 登录时间
                << query.value(2).toString()   // 登录方式
                << (query.value(3).toInt() ? "成功" : "失败");  // 结果
            logs.append(row);
        }
    }
    return logs;
}
