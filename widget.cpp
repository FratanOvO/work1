#include "widget.h"
#include "databasemanager.h"
#include "registerdialog.h"
#include "facecapturedialog.h"
#include "slidercaptcha.h"
#include "captchadialog.h"
#include "deleteaccountdialog.h"
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QFormLayout>
#include <QTabWidget>
#include <QTableWidget>
#include <QHeaderView>
#include <QMessageBox>
#include <QGroupBox>
#include <QGraphicsDropShadowEffect>
#include <QApplication>
#include <QDesktopServices>
#include <QUrl>

Widget::Widget(QWidget *parent)
    : QWidget(parent)
{
    // 初始化数据库
    m_db = new DatabaseManager(QApplication::applicationDirPath() + "/login_system.db");

    setWindowTitle("智能登录认证系统");
    setFixedSize(500, 700);
    setupUI();
    applyStyles();
    refreshLogTable();
}

Widget::~Widget()
{
    delete m_db;
}

// ========== 界面构建 ==========
void Widget::setupUI()
{
    QVBoxLayout *outerLayout = new QVBoxLayout(this);
    outerLayout->setContentsMargins(30, 20, 30, 15);
    outerLayout->setSpacing(10);

    // ---- 主卡片容器 ----
    QWidget *card = new QWidget;
    card->setObjectName("mainCard");
    card->setFixedWidth(420);
    QVBoxLayout *cardLayout = new QVBoxLayout(card);
    cardLayout->setContentsMargins(25, 20, 25, 15);
    cardLayout->setSpacing(10);

    // 标题
    QLabel *titleLabel = new QLabel("智能登录认证系统");
    titleLabel->setAlignment(Qt::AlignCenter);
    titleLabel->setObjectName("titleLabel");
    cardLayout->addWidget(titleLabel);

    QLabel *subtitleLabel = new QLabel("AI 多模态身份认证平台");
    subtitleLabel->setAlignment(Qt::AlignCenter);
    subtitleLabel->setObjectName("subtitleLabel");
    cardLayout->addWidget(subtitleLabel);
    cardLayout->addSpacing(5);

    // ---- Tab 切换：密码登录 / 人脸登录 ----
    QTabWidget *tabWidget = new QTabWidget;
    tabWidget->setObjectName("loginTabs");

    // ===== Tab 1: 密码登录 =====
    QWidget *pwdTab = new QWidget;
    QVBoxLayout *pwdLayout = new QVBoxLayout(pwdTab);
    pwdLayout->setSpacing(8);

    QString inputStyle = "padding: 10px; border: 1px solid #d1d5db; border-radius: 8px; "
                         "font-size: 14px; background: #f9fafb;";

    m_usernameEdit = new QLineEdit;
    m_usernameEdit->setPlaceholderText("请输入用户名");
    m_usernameEdit->setObjectName("inputField");
    pwdLayout->addWidget(m_usernameEdit);

    m_passwordEdit = new QLineEdit;
    m_passwordEdit->setPlaceholderText("请输入密码");
    m_passwordEdit->setEchoMode(QLineEdit::Password);
    m_passwordEdit->setObjectName("inputField");
    pwdLayout->addWidget(m_passwordEdit);

    // 登录按钮
    m_loginBtn = new QPushButton("登  录");
    m_loginBtn->setFixedHeight(42);
    m_loginBtn->setObjectName("loginBtn");
    pwdLayout->addWidget(m_loginBtn);

    // 状态标签
    m_pwdStatusLabel = new QLabel;
    m_pwdStatusLabel->setAlignment(Qt::AlignCenter);
    m_pwdStatusLabel->setObjectName("statusLabel");
    pwdLayout->addWidget(m_pwdStatusLabel);

    tabWidget->addTab(pwdTab, "密码登录");

    // ===== Tab 2: 人脸登录 =====
    QWidget *faceTab = new QWidget;
    QVBoxLayout *faceLayout = new QVBoxLayout(faceTab);
    faceLayout->setSpacing(15);
    faceLayout->setAlignment(Qt::AlignCenter);

    // 人脸图标（用 emoji 代替）
    QLabel *faceIcon = new QLabel("\U0001F4F7");
    faceIcon->setAlignment(Qt::AlignCenter);
    faceIcon->setStyleSheet("font-size: 64px;");
    faceLayout->addWidget(faceIcon);

    QLabel *faceHint = new QLabel("通过人脸识别快速登录\n无需输入密码，安全便捷");
    faceHint->setAlignment(Qt::AlignCenter);
    faceHint->setStyleSheet("color: #6b7280; font-size: 13px; line-height: 1.5;");
    faceLayout->addWidget(faceHint);

    m_faceLoginBtn = new QPushButton("开始人脸登录");
    m_faceLoginBtn->setFixedHeight(44);
    m_faceLoginBtn->setObjectName("faceLoginBtn");
    faceLayout->addWidget(m_faceLoginBtn);

    m_faceStatusLabel = new QLabel;
    m_faceStatusLabel->setAlignment(Qt::AlignCenter);
    m_faceStatusLabel->setObjectName("statusLabel");
    faceLayout->addWidget(m_faceStatusLabel);

    tabWidget->addTab(faceTab, "人脸登录");

    cardLayout->addWidget(tabWidget);
    cardLayout->addSpacing(5);

    // 注册链接
    QPushButton *registerLink = new QPushButton("没有账号？立即注册");
    registerLink->setObjectName("registerLink");
    registerLink->setCursor(Qt::PointingHandCursor);
    cardLayout->addWidget(registerLink, 0, Qt::AlignCenter);

    // 注销账户链接
    QPushButton *deleteLink = new QPushButton("注销已有账户");
    deleteLink->setObjectName("deleteLink");
    deleteLink->setCursor(Qt::PointingHandCursor);
    cardLayout->addWidget(deleteLink, 0, Qt::AlignCenter);

    // 添加卡片阴影效果
    QGraphicsDropShadowEffect *shadow = new QGraphicsDropShadowEffect;
    shadow->setBlurRadius(20);
    shadow->setOffset(0, 4);
    shadow->setColor(QColor(0, 0, 0, 30));
    card->setGraphicsEffect(shadow);

    outerLayout->addWidget(card, 0, Qt::AlignCenter);

    // ---- 登录日志仪表盘 ----
    QLabel *logTitle = new QLabel("登录日志");
    logTitle->setStyleSheet("color: #374151; font-size: 13px; font-weight: bold;");
    outerLayout->addWidget(logTitle);

    m_logTable = new QTableWidget;
    m_logTable->setColumnCount(4);
    m_logTable->setHorizontalHeaderLabels({"用户", "时间", "方式", "结果"});
    m_logTable->horizontalHeader()->setSectionResizeMode(QHeaderView::Stretch);
    m_logTable->setEditTriggers(QAbstractItemView::NoEditTriggers);
    m_logTable->setSelectionBehavior(QAbstractItemView::SelectRows);
    m_logTable->verticalHeader()->setVisible(false);
    m_logTable->setAlternatingRowColors(true);
    m_logTable->setMaximumHeight(150);
    outerLayout->addWidget(m_logTable);

    // ---- 信号连接 ----
    connect(m_loginBtn, &QPushButton::clicked, this, &Widget::onPasswordLogin);
    connect(m_faceLoginBtn, &QPushButton::clicked, this, &Widget::onFaceLogin);
    connect(registerLink, &QPushButton::clicked, this, &Widget::onRegister);
    connect(deleteLink, &QPushButton::clicked, this, &Widget::onAccountDelete);
}

// ========== 样式表 ==========
void Widget::applyStyles()
{
    setStyleSheet(
        "Widget { background: qlineargradient(x1:0, y1:0, x2:1, y2:1, "
        "stop:0 #dbeafe, stop:1 #ede9fe); }"
        "#mainCard { background: white; border-radius: 16px; }"
        "#titleLabel { font-size: 24px; font-weight: bold; color: #1e3a5f; }"
        "#subtitleLabel { font-size: 12px; color: #94a3b8; }"
        "#inputField { padding: 10px; border: 1px solid #d1d5db; border-radius: 8px; "
        "  font-size: 14px; background: #f9fafb; }"
        "#inputField:focus { border: 2px solid #3b82f6; background: white; }"
        "#loginBtn { background: qlineargradient(x1:0, y1:0, x2:1, y2:0, "
        "  stop:0 #2563eb, stop:1 #1d4ed8); color: white; border-radius: 8px; "
        "  font-size: 16px; font-weight: bold; }"
        "#loginBtn:hover { background: qlineargradient(x1:0, y1:0, x2:1, y2:0, "
        "  stop:0 #1d4ed8, stop:1 #1e40af); }"
        "#loginBtn:pressed { background: #1e40af; }"
        "#faceLoginBtn { background: qlineargradient(x1:0, y1:0, x2:1, y2:0, "
        "  stop:0 #059669, stop:1 #047857); color: white; border-radius: 8px; "
        "  font-size: 16px; font-weight: bold; }"
        "#faceLoginBtn:hover { background: #047857; }"
        "#registerLink { color: #3b82f6; border: none; font-size: 13px; background: transparent; }"
        "#registerLink:hover { color: #1d4ed8; text-decoration: underline; }"
        "#deleteLink { color: #dc2626; border: none; font-size: 13px; background: transparent; }"
        "#deleteLink:hover { color: #991b1b; text-decoration: underline; }"
        "#statusLabel { color: #6b7280; font-size: 12px; min-height: 18px; }"
        "#loginTabs::pane { border: none; }"
        "#loginTabs::tab-bar { alignment: center; }"
        "#loginTabs QTabBar::tab { padding: 8px 25px; font-size: 14px; "
        "  border-bottom: 2px solid transparent; color: #6b7280; }"
        "#loginTabs QTabBar::tab:selected { color: #2563eb; "
        "  border-bottom: 2px solid #2563eb; font-weight: bold; }"
    );
}

// ========== 密码登录 ==========
void Widget::onPasswordLogin()
{
    QString username = m_usernameEdit->text().trimmed();
    QString password = m_passwordEdit->text();

    if (username.isEmpty() || password.isEmpty()) {
        m_pwdStatusLabel->setText("请输入用户名和密码");
        m_pwdStatusLabel->setStyleSheet("color: #dc2626; font-size: 12px;");
        return;
    }

    // 弹出滑块验证码对话框
    CaptchaDialog captchaDlg(this);
    if (captchaDlg.exec() != QDialog::Accepted) {
        return;  // 用户取消或关闭了验证码对话框
    }

    // 验证码通过，验证密码
    if (m_db->verifyPassword(username, password)) {
        m_db->addLoginLog(username, "密码登录", true);
        refreshLogTable();
        showLoginSuccess(username);
    } else {
        m_db->addLoginLog(username, "密码登录", false);
        refreshLogTable();
        showLoginFail("用户名或密码错误");
    }
}

// ========== 人脸登录 ==========
void Widget::onFaceLogin()
{
    FaceCaptureDialog *faceDlg = new FaceCaptureDialog(m_db, this);
    if (faceDlg->exec() == QDialog::Accepted) {
        QString user = faceDlg->recognizedUser();
        if (!user.isEmpty()) {
            m_db->addLoginLog(user, "人脸登录", true);
            refreshLogTable();
            showLoginSuccess(user);
        }
    }
    faceDlg->deleteLater();
}

// ========== 注册 ==========
void Widget::onRegister()
{
    RegisterDialog *regDlg = new RegisterDialog(m_db, this);
    regDlg->exec();
    regDlg->deleteLater();
}

// ========== 注销账户 ==========
void Widget::onAccountDelete()
{
    DeleteAccountDialog *delDlg = new DeleteAccountDialog(m_db, this);
    delDlg->exec();
    delDlg->deleteLater();
    refreshLogTable();  // 刷新日志表
}

// ========== 登录成功 ==========
void Widget::showLoginSuccess(const QString &username)
{
    QMessageBox::information(this, "登录成功",
        QString("欢迎回来，%1！\n\n登录方式已记录到日志。").arg(username));
}

// ========== 登录失败 ==========
void Widget::showLoginFail(const QString &reason)
{
    m_pwdStatusLabel->setText(reason);
    m_pwdStatusLabel->setStyleSheet("color: #dc2626; font-size: 12px;");
}

// ========== 刷新日志表 ==========
void Widget::refreshLogTable()
{
    auto logs = m_db->getRecentLogs(8);
    m_logTable->setRowCount(logs.size());

    for (int i = 0; i < logs.size(); i++) {
        for (int j = 0; j < 4; j++) {
            QTableWidgetItem *item = new QTableWidgetItem(logs[i][j]);
            item->setTextAlignment(Qt::AlignCenter);

            // 成功/失败用颜色区分
            if (j == 3) {
                if (logs[i][j] == "成功")
                    item->setForeground(QColor("#059669"));
                else
                    item->setForeground(QColor("#dc2626"));
            }
            m_logTable->setItem(i, j, item);
        }
    }
}
