#ifndef FACECAPTUREDIALOG_H
#define FACECAPTUREDIALOG_H

#include <QDialog>
#include <QLabel>
#include <QPushButton>
#include <QCamera>
#include <QVideoSink>
#include <QVideoFrame>
#include <QImage>
#include <QProcess>
#include <QTimer>

class DatabaseManager;
class FrameGrabber;

// 人脸识别登录对话框
class FaceCaptureDialog : public QDialog
{
    Q_OBJECT
public:
    explicit FaceCaptureDialog(DatabaseManager *db, QWidget *parent = nullptr);
    ~FaceCaptureDialog();

    // 返回识别成功的用户名
    QString recognizedUser() const { return m_recognizedUser; }

private slots:
    void onStartRecognize();   // 开始识别
    void onRecognizeDone();    // Python 识别完成
    void updatePreview();      // 更新摄像头预览画面

private:
    void setupUI();
    void startCamera();
    void stopCamera();

    DatabaseManager *m_db;
    QCamera *m_camera = nullptr;
    FrameGrabber *m_frameGrabber = nullptr;
    QProcess *m_pythonProcess = nullptr;
    QTimer *m_previewTimer = nullptr;

    QLabel *m_previewLabel;
    QPushButton *m_recognizeBtn;
    QLabel *m_statusLabel;
    QString m_recognizedUser;
};

#endif // FACECAPTUREDIALOG_H
