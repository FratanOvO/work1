#ifndef CAPTCHADIALOG_H
#define CAPTCHADIALOG_H

#include <QDialog>
#include <QLabel>
#include <QPushButton>
#include <QVBoxLayout>
#include "slidercaptcha.h"

// 滑块验证码弹窗对话框
// 点击登录后弹出，验证通过才允许登录
class CaptchaDialog : public QDialog
{
    Q_OBJECT
public:
    explicit CaptchaDialog(QWidget *parent = nullptr)
        : QDialog(parent)
    {
        setWindowTitle("安全验证");
        setFixedSize(420, 280);
        setModal(true);  // 模态对话框，必须完成验证才能继续

        QVBoxLayout *layout = new QVBoxLayout(this);
        layout->setSpacing(15);
        layout->setContentsMargins(25, 20, 25, 20);

        // 标题
        QLabel *titleLabel = new QLabel("请完成安全验证");
        titleLabel->setAlignment(Qt::AlignCenter);
        titleLabel->setStyleSheet("font-size: 18px; font-weight: bold; color: #1e3a5f;");
        layout->addWidget(titleLabel);

        QLabel *hintLabel = new QLabel("拖动滑块到红色标记位置");
        hintLabel->setAlignment(Qt::AlignCenter);
        hintLabel->setStyleSheet("color: #6b7280; font-size: 13px;");
        layout->addWidget(hintLabel);

        // 滑块验证码组件
        m_captcha = new SliderCaptcha;
        layout->addWidget(m_captcha, 0, Qt::AlignCenter);

        // 状态标签
        m_statusLabel = new QLabel;
        m_statusLabel->setAlignment(Qt::AlignCenter);
        m_statusLabel->setStyleSheet("color: #6b7280; font-size: 12px; min-height: 18px;");
        layout->addWidget(m_statusLabel);

        // 按钮
        QHBoxLayout *btnLayout = new QHBoxLayout;
        btnLayout->setSpacing(10);

        QPushButton *refreshBtn = new QPushButton("换一张");
        refreshBtn->setFixedSize(100, 36);
        refreshBtn->setStyleSheet("background: #e5e7eb; color: #374151; border-radius: 6px; font-size: 13px;");
        connect(refreshBtn, &QPushButton::clicked, this, [this]() {
            m_captcha->refresh();
            m_statusLabel->clear();
        });

        QPushButton *confirmBtn = new QPushButton("确认");
        confirmBtn->setFixedSize(100, 36);
        confirmBtn->setStyleSheet("background: #2563eb; color: white; border-radius: 6px; "
                                  "font-size: 13px; font-weight: bold;");
        connect(confirmBtn, &QPushButton::clicked, this, [this]() {
            if (m_captcha->isVerified()) {
                accept();  // 验证通过，关闭对话框
            } else {
                m_statusLabel->setText("请先完成滑块验证");
                m_statusLabel->setStyleSheet("color: #dc2626; font-size: 12px;");
            }
        });

        btnLayout->addWidget(refreshBtn);
        btnLayout->addWidget(confirmBtn);
        layout->addLayout(btnLayout);

        // 监听验证结果
        connect(m_captcha, &SliderCaptcha::verified, this, [this](bool success) {
            if (success) {
                m_statusLabel->setText("验证通过！");
                m_statusLabel->setStyleSheet("color: #059669; font-size: 12px; font-weight: bold;");
            } else {
                m_statusLabel->setText("验证失败，请重试");
                m_statusLabel->setStyleSheet("color: #dc2626; font-size: 12px;");
            }
        });
    }

    bool isVerified() const { return m_captcha->isVerified(); }

private:
    SliderCaptcha *m_captcha;
    QLabel *m_statusLabel;
};

#endif // CAPTCHADIALOG_H
