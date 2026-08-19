#include "facecapturedialog.h"
#include "registerdialog.h"  // for FrameGrabber
#include "databasemanager.h"
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QMessageBox>
#include <QMediaDevices>
#include <QDir>
#include <QFile>
#include <QApplication>
#include <QJsonDocument>
#include <QJsonObject>
#include <QTimer>

FaceCaptureDialog::FaceCaptureDialog(DatabaseManager *db, QWidget *parent)
    : QDialog(parent), m_db(db)
{
    setWindowTitle("人脸识别登录");
    setFixedSize(440, 480);
    setupUI();
    startCamera();
}

FaceCaptureDialog::~FaceCaptureDialog()
{
    stopCamera();
}

void FaceCaptureDialog::setupUI()
{
    QVBoxLayout *mainLayout = new QVBoxLayout(this);
    mainLayout->setSpacing(15);
    mainLayout->setContentsMargins(25, 20, 25, 20);

    // 标题
    QLabel *titleLabel = new QLabel("人脸识别登录");
    titleLabel->setAlignment(Qt::AlignCenter);
    titleLabel->setStyleSheet("font-size: 22px; font-weight: bold; color: #1e40af;");
    mainLayout->addWidget(titleLabel);

    // 摄像头预览区域
    m_previewLabel = new QLabel;
    m_previewLabel->setFixedSize(360, 270);
    m_previewLabel->setAlignment(Qt::AlignCenter);
    m_previewLabel->setStyleSheet("background: #1e293b; border-radius: 10px;");
    m_previewLabel->setText("摄像头预览");
    m_previewLabel->setStyleSheet("background: #e5e7eb; border: 2px solid #3b82f6; "
                                  "border-radius: 10px; color: #6b7280; font-size: 16px;");
    mainLayout->addWidget(m_previewLabel, 0, Qt::AlignCenter);

    // 识别按钮
    m_recognizeBtn = new QPushButton("开始识别");
    m_recognizeBtn->setFixedSize(180, 44);
    m_recognizeBtn->setStyleSheet("background: #2563eb; color: white; border-radius: 8px; "
                                  "font-size: 16px; font-weight: bold;");
    mainLayout->addWidget(m_recognizeBtn, 0, Qt::AlignCenter);

    // 状态标签
    m_statusLabel = new QLabel("请正对摄像头，然后点击\"开始识别\"");
    m_statusLabel->setAlignment(Qt::AlignCenter);
    m_statusLabel->setStyleSheet("color: #6b7280; font-size: 13px;");
    mainLayout->addWidget(m_statusLabel);

    // 取消按钮
    QPushButton *cancelBtn = new QPushButton("取消");
    cancelBtn->setFixedSize(100, 36);
    cancelBtn->setStyleSheet("background: #e5e7eb; color: #374151; border-radius: 6px; font-size: 14px;");
    connect(cancelBtn, &QPushButton::clicked, this, &QDialog::reject);
    mainLayout->addWidget(cancelBtn, 0, Qt::AlignCenter);

    // 信号连接
    connect(m_recognizeBtn, &QPushButton::clicked, this, &FaceCaptureDialog::onStartRecognize);
}

void FaceCaptureDialog::startCamera()
{
    auto devices = QMediaDevices::videoInputs();
    if (devices.isEmpty()) {
        m_previewLabel->setText("未检测到摄像头");
        m_recognizeBtn->setEnabled(false);
        return;
    }

    m_camera = new QCamera(devices.first(), this);
    m_frameGrabber = new FrameGrabber(this);

    connect(m_frameGrabber, &QVideoSink::videoFrameChanged,
            m_frameGrabber, &FrameGrabber::onVideoFrame);

    auto format = m_camera->cameraDevice().videoFormats();
    if (!format.isEmpty())
        m_camera->setCameraFormat(format.first());

    auto *session = new QMediaCaptureSession(this);
    session->setCamera(m_camera);
    session->setVideoSink(m_frameGrabber);

    m_camera->start();

    // 启动定时器，每 100ms 刷新一次预览画面
    m_previewTimer = new QTimer(this);
    connect(m_previewTimer, &QTimer::timeout, this, &FaceCaptureDialog::updatePreview);
    m_previewTimer->start(100);
}

void FaceCaptureDialog::stopCamera()
{
    if (m_camera) m_camera->stop();
    if (m_previewTimer) m_previewTimer->stop();
}

// ========== 更新摄像头预览画面 ==========
void FaceCaptureDialog::updatePreview()
{
    QImage frame = m_frameGrabber->currentImage();
    if (!frame.isNull()) {
        // 水平镜像翻转（像照镜子一样）
        QImage mirrored = frame.mirrored(true, false);
        QPixmap pixmap = QPixmap::fromImage(mirrored.scaled(
            m_previewLabel->size(), Qt::KeepAspectRatio, Qt::SmoothTransformation));
        m_previewLabel->setPixmap(pixmap);
    }
}

// ========== 开始识别 ==========
void FaceCaptureDialog::onStartRecognize()
{
    QImage frame = m_frameGrabber->currentImage();
    if (frame.isNull()) {
        QMessageBox::warning(this, "提示", "未获取到摄像头画面");
        return;
    }

    // 保存当前帧
    QString appDir = QApplication::applicationDirPath();
    QDir().mkpath(appDir + "/temp");
    QString tempPath = appDir + "/temp/login_face.png";

    // 确保图片格式正确（转换为 RGB32 格式以便保存）
    QImage rgbFrame = frame.convertToFormat(QImage::Format_RGB32);
    bool saved = rgbFrame.save(tempPath, "PNG");
    if (!saved) {
        QMessageBox::warning(this, "错误", "图片保存失败，请重试");
        return;
    }

    // 调用 Python 进行人脸识别
    m_pythonProcess = new QProcess(this);
    connect(m_pythonProcess, QOverload<int, QProcess::ExitStatus>::of(&QProcess::finished),
            this, &FaceCaptureDialog::onRecognizeDone);

    QString scriptPath = QApplication::applicationDirPath() + "/face_ai.py";
    QStringList args;
    args << QDir::toNativeSeparators(scriptPath)
         << "login"
         << QDir::toNativeSeparators(tempPath);

    m_pythonProcess->start("python", args);
    m_recognizeBtn->setEnabled(false);
    m_statusLabel->setText("正在识别中，请稍候...");
    m_statusLabel->setStyleSheet("color: #2563eb; font-size: 13px;");
}

// Python 识别完成回调
void FaceCaptureDialog::onRecognizeDone()
{
    m_recognizeBtn->setEnabled(true);
    QString output = m_pythonProcess->readAllStandardOutput();
    QString errOutput = m_pythonProcess->readAllStandardError();

    if (!errOutput.isEmpty())
        qWarning() << "Python stderr:" << errOutput;

    QJsonDocument doc = QJsonDocument::fromJson(output.toUtf8());
    QJsonObject obj = doc.object();

    if (obj["success"].toBool()) {
        m_recognizedUser = obj["username"].toString();
        m_statusLabel->setText("识别成功！欢迎, " + m_recognizedUser);
        m_statusLabel->setStyleSheet("color: #059669; font-size: 14px; font-weight: bold;");

        // 显示识别到的人脸图片
        QString facePath = obj["face_path"].toString();
        if (!facePath.isEmpty()) {
            QImage faceImg(facePath);
            if (!faceImg.isNull()) {
                m_previewLabel->setPixmap(QPixmap::fromImage(faceImg.scaled(
                    360, 270, Qt::KeepAspectRatio, Qt::SmoothTransformation)));
            }
        }

        // 延迟关闭，让用户看到结果
        QTimer::singleShot(1000, this, &QDialog::accept);
    } else {
        QString msg = obj["message"].toString("未识别到已注册的人脸");
        m_statusLabel->setText(msg);
        m_statusLabel->setStyleSheet("color: #dc2626; font-size: 13px;");
    }

    m_pythonProcess->deleteLater();
}
