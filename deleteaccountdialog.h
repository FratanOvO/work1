#ifndef DELETEACCOUNTDIALOG_H
#define DELETEACCOUNTDIALOG_H

#include <QDialog>
#include <QListWidget>
#include <QPushButton>
#include <QLabel>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QMessageBox>
#include <QFile>
#include <QDir>
#include <QApplication>
#include "databasemanager.h"

// 注销账户对话框：选择并删除已注册用户及其所有数据
class DeleteAccountDialog : public QDialog
{
    Q_OBJECT
public:
    explicit DeleteAccountDialog(DatabaseManager *db, QWidget *parent = nullptr)
        : QDialog(parent), m_db(db)
    {
        setWindowTitle("注销账户");
        setFixedSize(380, 420);
        setModal(true);

        QVBoxLayout *layout = new QVBoxLayout(this);
        layout->setSpacing(12);
        layout->setContentsMargins(20, 20, 20, 20);

        // 标题
        QLabel *titleLabel = new QLabel("选择要注销的账户");
        titleLabel->setAlignment(Qt::AlignCenter);
        titleLabel->setStyleSheet("font-size: 18px; font-weight: bold; color: #1e3a5f;");
        layout->addWidget(titleLabel);

        QLabel *hintLabel = new QLabel("注销后将删除该用户的所有信息\n包括账号、密码和人脸数据");
        hintLabel->setAlignment(Qt::AlignCenter);
        hintLabel->setStyleSheet("color: #dc2626; font-size: 12px; background: #fef2f2; "
                                 "padding: 8px; border-radius: 6px;");
        layout->addWidget(hintLabel);

        // 用户列表
        m_userList = new QListWidget;
        m_userList->setStyleSheet(
            "QListWidget { border: 1px solid #d1d5db; border-radius: 8px; "
            "  font-size: 14px; padding: 4px; }"
            "QListWidget::item { padding: 8px; border-bottom: 1px solid #f3f4f6; }"
            "QListWidget::item:selected { background: #fee2e2; color: #dc2626; }"
            "QListWidget::item:hover { background: #f9fafb; }"
        );
        layout->addWidget(m_userList, 1);

        // 状态标签
        m_statusLabel = new QLabel;
        m_statusLabel->setAlignment(Qt::AlignCenter);
        m_statusLabel->setStyleSheet("color: #6b7280; font-size: 12px; min-height: 18px;");
        layout->addWidget(m_statusLabel);

        // 按钮
        QHBoxLayout *btnLayout = new QHBoxLayout;
        btnLayout->setSpacing(10);

        QPushButton *refreshBtn = new QPushButton("刷新列表");
        refreshBtn->setFixedSize(100, 36);
        refreshBtn->setStyleSheet("background: #e5e7eb; color: #374151; border-radius: 6px; font-size: 13px;");
        connect(refreshBtn, &QPushButton::clicked, this, &DeleteAccountDialog::loadUsers);

        m_deleteBtn = new QPushButton("注销选中账户");
        m_deleteBtn->setFixedSize(120, 36);
        m_deleteBtn->setEnabled(false);
        m_deleteBtn->setStyleSheet("background: #dc2626; color: white; border-radius: 6px; "
                                   "font-size: 13px; font-weight: bold;");
        connect(m_deleteBtn, &QPushButton::clicked, this, &DeleteAccountDialog::onDeleteClicked);

        QPushButton *cancelBtn = new QPushButton("取消");
        cancelBtn->setFixedSize(80, 36);
        cancelBtn->setStyleSheet("background: #f3f4f6; color: #6b7280; border-radius: 6px; font-size: 13px;");
        connect(cancelBtn, &QPushButton::clicked, this, &QDialog::reject);

        btnLayout->addWidget(refreshBtn);
        btnLayout->addWidget(m_deleteBtn);
        btnLayout->addWidget(cancelBtn);
        layout->addLayout(btnLayout);

        // 列表选择信号
        connect(m_userList, &QListWidget::itemSelectionChanged, this, [this]() {
            m_deleteBtn->setEnabled(m_userList->currentItem() != nullptr);
        });

        // 加载用户列表
        loadUsers();
    }

private slots:
    void loadUsers()
    {
        m_userList->clear();
        QStringList users = m_db->getAllUsernames();
        if (users.isEmpty()) {
            m_statusLabel->setText("暂无已注册用户");
            m_statusLabel->setStyleSheet("color: #6b7280; font-size: 12px;");
            m_deleteBtn->setEnabled(false);
        } else {
            m_userList->addItems(users);
            m_statusLabel->setText(QString("共 %1 个已注册用户").arg(users.size()));
            m_statusLabel->setStyleSheet("color: #059669; font-size: 12px;");
        }
    }

    void onDeleteClicked()
    {
        QListWidgetItem *item = m_userList->currentItem();
        if (!item) return;

        QString username = item->text();

        // 二次确认
        int ret = QMessageBox::warning(this, "确认注销",
            QString("确定要注销账户 \"%1\" 吗？\n\n"
                    "此操作将永久删除：\n"
                    "• 账号和密码\n"
                    "• 人脸数据图片\n"
                    "• 所有登录日志\n\n"
                    "此操作不可恢复！")
                .arg(username),
            QMessageBox::Yes | QMessageBox::No, QMessageBox::No);

        if (ret != QMessageBox::Yes) return;

        // 删除人脸图片文件
        QString facePath = m_db->getFaceImagePath(username);
        if (!facePath.isEmpty() && QFile::exists(facePath)) {
            QFile::remove(facePath);
        }

        // 同时删除 faces 目录下以该用户名命名的图片
        QString appDir = QApplication::applicationDirPath();
        QString facesDir = appDir + "/faces";
        QString userFacePath = facesDir + "/" + username + ".png";
        if (QFile::exists(userFacePath)) {
            QFile::remove(userFacePath);
        }

        // 从数据库删除用户
        if (m_db->deleteUser(username)) {
            m_statusLabel->setText(QString("账户 \"%1\" 已成功注销").arg(username));
            m_statusLabel->setStyleSheet("color: #059669; font-size: 12px; font-weight: bold;");
            loadUsers();  // 刷新列表
        } else {
            m_statusLabel->setText("注销失败，请重试");
            m_statusLabel->setStyleSheet("color: #dc2626; font-size: 12px;");
        }
    }

private:
    DatabaseManager *m_db;
    QListWidget *m_userList;
    QPushButton *m_deleteBtn;
    QLabel *m_statusLabel;
};

#endif // DELETEACCOUNTDIALOG_H
