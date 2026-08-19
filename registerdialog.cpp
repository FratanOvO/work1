#include "registerdialog.h"
#include "databasemanager.h"
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QFormLayout>
#include <QGroupBox>
#include <QMessageBox>
#include <QMediaDevices>
#include <QDir>
#include <QFile>
#include <QApplication>
#include <QJsonDocument>
#include <QJsonObject>

RegisterDialog::RegisterDialog(DatabaseManager *db, QWidget *parent)
    : QDialog(parent), m_db(db)
{
    setWindowTitle("用户注册");
    setFixedSize(520, 620);
    setupUI();
    startCamera();
}

RegisterDialog::~RegisterDialog()
{
    stopCamera();
}

// ========== UI 构建 ==========
void RegisterDialog::setupUI()
{
    QVBoxLayout *mainLayout = new QVBoxLayout(this);
    mainLayout->setSpacing(12);
    mainLayout->setContentsMargins(25, 20, 25, 20);

    // 标题
    QLabel *titleLabel = new QLabel("新用户注册");
    titleLabel->setAlignment(Qt::AlignCenter);
    titleLabel->setStyleSheet("font-size: 22px; font-weight: bold; color: #1e40af;");
    mainLayout->addWidget(titleLabel);

    // ---- 账号信息区域 ----
    QGroupBox *accountGroup = new QGroupBox("账号信息");
    accountGroup->setStyleSheet("QGroupBox { font-weight: bold; color: #374151; "
                                "border: 1px solid #d1d5db; border-radius: 6px; "
                                "margin-top: 10px; padding-top: 15px; } "
                                "QGroupBox::title { subcontrol-origin: margin; left: 10px; }");
    QFormLayout *formLayout = new QFormLayout(accountGroup);
    QString inputStyle = "padding: 8px; border: 1px solid #d1d5db; border-radius: 6px; font-size: 14px;";

    m_usernameEdit = new QLineEdit;
    m_usernameEdit->setPlaceholderText("请输入用户名");
    m_usernameEdit->setStyleSheet(inputStyle);
    formLayout->addRow("用户名:", m_usernameEdit);

    m_passwordEdit = new QLineEdit;
    m_passwordEdit->setPlaceholderText("请输入密码");
    m_passwordEdit->setEchoMode(QLineEdit::Password);
    m_passwordEdit->setStyleSheet(inputStyle);
    formLayout->addRow("密码:", m_passwordEdit);

    m_confirmPassEdit = new QLineEdit;
    m_confirmPassEdit->setPlaceholderText("请再次输入密码");
    m_confirmPassEdit->setEchoMode(QLineEdit::Password);
    m_confirmPassEdit->setStyleSheet(inputStyle);
    formLayout->addRow("确认密码:", m_confirmPassEdit);

    mainLayout->addWidget(accountGroup);

    // ---- 人脸采集区域 ----
    QGroupBox *faceGroup = new QGroupBox("人脸采集");
    faceGroup->setStyleSheet(accountGroup->styleSheet());
    QVBoxLayout *faceLayout = new QVBoxLayout(faceGroup);

    // 摄像头预览 / 人脸预览
    m_facePreview = new QLabel;
    m_facePreview->setFixedSize(320, 240);
    m_facePreview->setAlignment(Qt::AlignCenter);
    m_facePreview->setStyleSheet("background: #e5e7eb; border: 2px dashed #9ca3af; border-radius: 8px;");
    m_facePreview->setText("摄像头预览");
    faceLayout->addWidget(m_facePreview, 0, Qt::AlignCenter);

    m_captureBtn = new QPushButton("采集人脸");
    m_captureBtn->setFixedSize(140, 36);
    m_captureBtn->setStyleSheet("background: #2563eb; color: white; border-radius: 6px; "
                                "font-size: 14px; font-weight: bold;");
    faceLayout->addWidget(m_captureBtn, 0, Qt::AlignCenter);

    mainLayout->addWidget(faceGroup);

    // ---- 状态标签 ----
    m_statusLabel = new QLabel;
    m_statusLabel->setAlignment(Qt::AlignCenter);
    m_statusLabel->setStyleSheet("color: #6b7280; font-size: 13px;");
    mainLayout->addWidget(m_statusLabel);

    // ---- 按钮区域 ----
    QHBoxLayout *btnLayout = new QHBoxLayout;
    btnLayout->setSpacing(15);

    QPushButton *cancelBtn = new QPushButton("取消");
    cancelBtn->setFixedSize(120, 40);
    cancelBtn->setStyleSheet("background: #e5e7eb; color: #374151; border-radius: 6px; font-size: 14px;");
    connect(cancelBtn, &QPushButton::clicked, this, &QDialog::reject);

    m_registerBtn = new QPushButton("完成注册");
    m_registerBtn->setFixedSize(120, 40);
    m_registerBtn->setStyleSheet("background: #059669; color: white; border-radius: 6px; "
                                 "font-size: 14px; font-weight: bold;");
    m_registerBtn->setEnabled(false);

    btnLayout->addWidget(cancelBtn);
    btnLayout->addWidget(m_registerBtn);
    mainLayout->addLayout(btnLayout);

    // 信号连接
    connect(m_captureBtn, &QPushButton::clicked, this, &RegisterDialog::onCaptureFace);
    connect(m_registerBtn, &QPushButton::clicked, this, &RegisterDialog::onRegister);
}

// ========== 摄像头控制 ==========
void RegisterDialog::startCamera()
{
    auto devices = QMediaDevices::videoInputs();
    if (devices.isEmpty()) {
        m_facePreview->setText("未检测到摄像头\n请连接摄像头后重启");
        m_captureBtn->setEnabled(false);
        return;
    }

    m_camera = new QCamera(devices.first(), this);
    m_frameGrabber = new FrameGrabber(this);

    // 连接帧信号：每收到一帧就更新 m_frameGrabber 中的图像
    connect(m_frameGrabber, &QVideoSink::videoFrameChanged,
            m_frameGrabber, &FrameGrabber::onVideoFrame);

    // 设置摄像头参数
    auto format = m_camera->cameraDevice().videoFormats();
    if (!format.isEmpty())
        m_camera->setCameraFormat(format.first());

    // 创建媒体会话并连接摄像头输出
    auto *session = new QMediaCaptureSession(this);
    session->setCamera(m_camera);
    session->setVideoSink(m_frameGrabber);

    m_camera->start();

    // 启动定时器，每 100ms 刷新一次预览画面
    m_previewTimer = new QTimer(this);
    connect(m_previewTimer, &QTimer::timeout, this, &RegisterDialog::updatePreview);
    m_previewTimer->start(100);

    m_statusLabel->setText("摄像头已启动，请点击\"采集人脸\"");
}

void RegisterDialog::stopCamera()
{
    if (m_camera) {
        m_camera->stop();
    }
    if (m_previewTimer) {
        m_previewTimer->stop();
    }
}

// ========== 更新摄像头预览画面 ==========
void RegisterDialog::updatePreview()
{
    QImage frame = m_frameGrabber->currentImage();
    if (!frame.isNull()) {
        // 水平镜像翻转（像照镜子一样）
        QImage mirrored = frame.mirrored(true, false);
        QPixmap pixmap = QPixmap::fromImage(mirrored.scaled(
            m_facePreview->size(), Qt::KeepAspectRatio, Qt::SmoothTransformation));
        m_facePreview->setPixmap(pixmap);
    }
}

// ========== 人脸采集 ==========
void RegisterDialog::onCaptureFace()
{
    // 1. 获取当前帧
    QImage frame = m_frameGrabber->currentImage();
    if (frame.isNull()) {
        QMessageBox::warning(this, "提示", "未获取到摄像头画面，请检查摄像头");
        return;
    }

    // 2. 保存为临时文件
    QString appDir = QApplication::applicationDirPath();
    QDir().mkpath(appDir + "/temp");
    QString tempPath = appDir + "/temp/capture_temp.png";

    // 确保图片格式正确（转换为 RGB32 格式以便保存）
    QImage rgbFrame = frame.convertToFormat(QImage::Format_RGB32);
    bool saved = rgbFrame.save(tempPath, "PNG");
    if (!saved) {
        QMessageBox::warning(this, "错误", "图片保存失败，请重试");
        return;
    }

    // 验证文件是否存在
    if (!QFile::exists(tempPath)) {
        QMessageBox::warning(this, "错误", "临时文件未生成，请重试");
        return;
    }

    // 3. 调用 Python 脚本进行人脸检测
    m_pythonProcess = new QProcess(this);
    connect(m_pythonProcess, QOverload<int, QProcess::ExitStatus>::of(&QProcess::finished),
            this, &RegisterDialog::onFaceDetected);

    QString scriptPath = QApplication::applicationDirPath() + "/face_ai.py";

    // 使用 QDir::toNativeSeparators 确保路径格式正确
    QStringList args;
    args << QDir::toNativeSeparators(scriptPath)
         << "detect"
         << QDir::toNativeSeparators(tempPath);

    m_pythonProcess->start("python", args);
    m_captureBtn->setEnabled(false);
    m_statusLabel->setText("正在进行人脸检测...");
}

// Python 人脸检测完成回调
void RegisterDialog::onFaceDetected()
{
    m_captureBtn->setEnabled(true);
    QString output = m_pythonProcess->readAllStandardOutput();
    QString errOutput = m_pythonProcess->readAllStandardError();

    if (!errOutput.isEmpty())
        qWarning() << "Python stderr:" << errOutput;

    QJsonDocument doc = QJsonDocument::fromJson(output.toUtf8());
    QJsonObject obj = doc.object();

    if (obj["success"].toBool()) {
        // 人脸检测成功，获取裁剪后的人脸图片路径
        m_faceImagePath = obj["face_path"].toString();
        m_faceCaptured = true;

        // 在预览区显示检测到的人脸
        QImage faceImg(m_faceImagePath);
        if (!faceImg.isNull()) {
            m_facePreview->setPixmap(QPixmap::fromImage(faceImg.scaled(
                320, 240, Qt::KeepAspectRatio, Qt::SmoothTransformation)));
        }

        m_statusLabel->setText("人脸采集成功！请填写账号信息后点击\"完成注册\"");
        m_statusLabel->setStyleSheet("color: #059669; font-size: 13px; font-weight: bold;");

        // 检查是否可以注册（用户名+密码+人脸都有了）
        m_registerBtn->setEnabled(true);
    } else {
        // 未检测到人脸
        QString msg = obj["message"].toString("未检测到人脸，请正对摄像头重试");
        m_statusLabel->setText(msg);
        m_statusLabel->setStyleSheet("color: #dc2626; font-size: 13px;");
        QMessageBox::warning(this, "人脸检测失败", msg);
    }

    m_pythonProcess->deleteLater();
}

// ========== 执行注册 ==========
void RegisterDialog::onRegister()
{
    QString username = m_usernameEdit->text().trimmed();
    QString password = m_passwordEdit->text();
    QString confirm  = m_confirmPassEdit->text();

    // 输入验证
    if (username.isEmpty()) {
        QMessageBox::warning(this, "提示", "请输入用户名");
        return;
    }
    if (password.length() < 4) {
        QMessageBox::warning(this, "提示", "密码至少需要4个字符");
        return;
    }
    if (password != confirm) {
        QMessageBox::warning(this, "提示", "两次输入的密码不一致");
        return;
    }
    if (!m_faceCaptured) {
        QMessageBox::warning(this, "提示", "请先采集人脸");
        return;
    }

    // 检查用户名是否已存在
    if (m_db->userExists(username)) {
        QMessageBox::warning(this, "提示", "用户名已存在，请更换");
        return;
    }

    // 注册到数据库
    if (m_db->registerUser(username, password)) {
        // 将检测到的人脸图片复制到 faces/{用户名}.png
        QString appDir = QApplication::applicationDirPath();
        QString facesDir = appDir + "/faces";
        QDir().mkpath(facesDir);
        QString destPath = facesDir + "/" + username + ".png";

        // 如果目标文件已存在，先删除
        if (QFile::exists(destPath))
            QFile::remove(destPath);

        // 复制人脸图片（从 detected_face.png 到 {用户名}.png）
        if (QFile::copy(m_faceImagePath, destPath)) {
            // 保存人脸图片路径到数据库
            m_db->saveFaceImagePath(username, destPath);

            QMessageBox::information(this, "注册成功",
                QString("用户 \"%1\" 注册成功！\n人脸数据已录入。").arg(username));
            accept();  // 关闭对话框
        } else {
            // 复制失败，回滚数据库注册
            QMessageBox::critical(this, "错误", "人脸图片保存失败，请重试");
        }
    } else {
        QMessageBox::critical(this, "错误", "注册失败，请重试");
    }
}
