#ifndef REGISTERDIALOG_H
#define REGISTERDIALOG_H

#include <QDialog>
#include <QLineEdit>
#include <QPushButton>
#include <QLabel>
#include <QCamera>
#include <QVideoSink>
#include <QVideoFrame>
#include <QMediaCaptureSession>
#include <QImage>
#include <QProcess>
#include <QTimer>

class DatabaseManager;

// 帧抓取器：从摄像头视频流中捕获最新一帧
class FrameGrabber : public QVideoSink
{
    Q_OBJECT
public:
    explicit FrameGrabber(QObject *parent = nullptr) : QVideoSink(parent) {}
    QImage currentImage() const { return m_image; }

public slots:
    void onVideoFrame(const QVideoFrame &frame) {
        QVideoFrame f(frame);
        f.map(QVideoFrame::ReadOnly);
        m_image = f.toImage();
        f.unmap();
    }
private:
    QImage m_image;
};

// 注册对话框：用户注册 + 人脸采集
class RegisterDialog : public QDialog
{
    Q_OBJECT
public:
    explicit RegisterDialog(DatabaseManager *db, QWidget *parent = nullptr);
    ~RegisterDialog();

private slots:
    void onCaptureFace();      // 采集人脸
    void onRegister();         // 执行注册
    void onFaceDetected();     // Python 人脸检测完成
    void updatePreview();      // 更新摄像头预览画面

private:
    void setupUI();
    void startCamera();
    void stopCamera();

    DatabaseManager *m_db;
    QCamera *m_camera = nullptr;
    FrameGrabber *m_frameGrabber = nullptr;
    QProcess *m_pythonProcess = nullptr;
    QTimer *m_previewTimer = nullptr;  // 定时刷新预览画面

    QLineEdit *m_usernameEdit;
    QLineEdit *m_passwordEdit;
    QLineEdit *m_confirmPassEdit;
    QLabel *m_facePreview;
    QPushButton *m_captureBtn;
    QPushButton *m_registerBtn;
    QLabel *m_statusLabel;

    QString m_faceImagePath;   // 检测到的人脸图片路径
    bool m_faceCaptured = false;
};

#endif // REGISTERDIALOG_H
