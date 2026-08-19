#ifndef SLIDERCAPTCHA_H
#define SLIDERCAPTCHA_H

#include <QWidget>
#include <QPainter>
#include <QMouseEvent>
#include <QRandomGenerator>
#include <QLabel>
#include <QVBoxLayout>

// AI 行为式滑块验证码组件
// 原理：随机生成目标位置，用户拖动滑块匹配，验证操作行为
class SliderCaptcha : public QWidget
{
    Q_OBJECT
public:
    explicit SliderCaptcha(QWidget *parent = nullptr)
        : QWidget(parent)
    {
        setFixedSize(360, 100);
        generateTarget();
    }

    // 重新生成验证码
    void refresh() {
        generateTarget();
        m_currentPos = 0;
        m_verified = false;
        update();
    }

    // 检查是否验证通过
    bool isVerified() const { return m_verified; }

signals:
    void verified(bool success);

protected:
    // 绘制验证码界面：背景 + 目标标记 + 滑块
    void paintEvent(QPaintEvent *) override
    {
        QPainter painter(this);
        painter.setRenderHint(QPainter::Antialiasing);

        int w = width(), trackH = 40, trackY = 10;

        // 绘制背景渐变
        QLinearGradient bg(0, 0, w, 0);
        bg.setColorAt(0, QColor(218, 234, 252));
        bg.setColorAt(1, QColor(187, 214, 250));
        painter.setPen(Qt::NoPen);
        painter.setBrush(bg);
        painter.drawRoundedRect(0, trackY, w, trackH, 8, 8);

        // 绘制目标位置标记（红色圆圈 + 十字）
        int targetX = m_targetPos;
        painter.setPen(QPen(QColor(239, 68, 68), 2));
        painter.setBrush(QColor(239, 68, 68, 40));
        painter.drawEllipse(targetX - 18, trackY + 2, 36, 36);
        painter.drawLine(targetX - 8, trackY + trackH / 2,
                         targetX + 8, trackY + trackH / 2);
        painter.drawLine(targetX, trackY + trackH / 2 - 8,
                         targetX, trackY + trackH / 2 + 8);

        // 绘制已拖动进度条
        if (m_currentPos > 0) {
            painter.setBrush(QColor(59, 130, 246, 80));
            painter.setPen(Qt::NoPen);
            painter.drawRoundedRect(0, trackY, m_currentPos + 36, trackH, 8, 8);
        }

        // 绘制滑块手柄
        QRect handleRect(m_currentPos, trackY - 2, 40, trackH + 4);
        QLinearGradient handleGrad(handleRect.left(), trackY,
                                    handleRect.left(), trackY + trackH);
        handleGrad.setColorAt(0, QColor(96, 165, 250));
        handleGrad.setColorAt(1, QColor(37, 99, 235));
        painter.setBrush(handleGrad);
        painter.setPen(QPen(Qt::white, 1));
        painter.drawRoundedRect(handleRect, 8, 8);

        // 滑块上的箭头图标
        painter.setPen(QPen(Qt::white, 2));
        int ax = m_currentPos + 14, ay = trackY + trackH / 2;
        painter.drawLine(ax, ay - 5, ax + 5, ay);
        painter.drawLine(ax + 5, ay, ax, ay + 5);
        painter.drawLine(ax + 6, ay - 5, ax + 11, ay);
        painter.drawLine(ax + 11, ay, ax + 6, ay + 5);

        // 底部提示文字
        painter.setPen(QColor(100, 116, 139));
        painter.setFont(QFont("Microsoft YaHei", 9));
        painter.drawText(w / 2 - 80, trackY + trackH + 28,
                         "拖动滑块到红色标记位置完成验证");
    }

    // 鼠标按下：开始拖动
    void mousePressEvent(QMouseEvent *event) override
    {
        QRect handleRect(m_currentPos, 8, 40, 44);
        if (handleRect.contains(event->pos())) {
            m_dragging = true;
            m_dragOffset = event->pos().x() - m_currentPos;
        }
    }

    // 鼠标移动：更新滑块位置
    void mouseMoveEvent(QMouseEvent *event) override
    {
        if (!m_dragging) return;
        int newPos = event->pos().x() - m_dragOffset;
        newPos = qBound(0, newPos, width() - 40);
        m_currentPos = newPos;
        update();
    }

    // 鼠标释放：验证位置
    void mouseReleaseEvent(QMouseEvent *) override
    {
        if (!m_dragging) return;
        m_dragging = false;

        // 容差 15 像素内视为验证通过
        int diff = qAbs(m_currentPos - m_targetPos);
        m_verified = (diff <= 15);

        if (m_verified) {
            // 验证成功：滑块变绿
            update();
        } else {
            // 验证失败：弹回起点，重新生成
            m_currentPos = 0;
            generateTarget();
            update();
        }
        emit verified(m_verified);
    }

private:
    void generateTarget()
    {
        // 目标位置在 80 到 width()-120 之间随机
        m_targetPos = QRandomGenerator::global()->bounded(80, width() - 120);
    }

    int m_targetPos = 100;    // 目标位置 X 坐标
    int m_currentPos = 0;     // 当前滑块位置
    bool m_dragging = false;  // 是否正在拖动
    int m_dragOffset = 0;     // 鼠标偏移量
    bool m_verified = false;  // 是否已验证通过
};

#endif // SLIDERCAPTCHA_H
