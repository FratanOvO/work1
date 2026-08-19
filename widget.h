#ifndef WIDGET_H
#define WIDGET_H

#include <QWidget>
#include <QLineEdit>
#include <QPushButton>
#include <QLabel>
#include <QTabWidget>
#include <QTableWidget>
#include <QStackedWidget>

class DatabaseManager;

// 主登录窗口：集成密码登录、人脸登录、登录日志
class Widget : public QWidget
{
    Q_OBJECT
public:
    explicit Widget(QWidget *parent = nullptr);
    ~Widget() override;

private slots:
    void onPasswordLogin();     // 密码登录
    void onFaceLogin();         // 打开人脸识别对话框
    void onRegister();          // 打开注册对话框
    void onAccountDelete();     // 打开注销账户对话框
    void refreshLogTable();     // 刷新登录日志表

private:
    void setupUI();             // 构建界面
    void applyStyles();         // 应用样式表
    void showLoginSuccess(const QString &username);  // 登录成功处理
    void showLoginFail(const QString &reason);       // 登录失败处理

    DatabaseManager *m_db;

    // 密码登录组件
    QLineEdit *m_usernameEdit;
    QLineEdit *m_passwordEdit;
    QPushButton *m_loginBtn;
    QLabel *m_pwdStatusLabel;

    // 人脸登录组件
    QPushButton *m_faceLoginBtn;
    QLabel *m_faceStatusLabel;

    // 登录日志
    QTableWidget *m_logTable;
};

#endif // WIDGET_H
