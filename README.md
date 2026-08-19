# 智能登录认证系统

基于 Qt 6 + OpenCV 的智能登录认证系统，支持密码登录、人脸识别登录和 AI 行为式滑块验证码。

## 功能特性

- **密码登录**：SHA-256 加盐哈希加密，SQLite 数据库存储
- **人脸识别登录**：OpenCV Haar 级联检测 + LBPH 特征识别
- **AI 行为式滑块验证码**：拖动滑块完成安全验证
- **登录日志仪表盘**：记录每次登录的时间、方式和结果
- **账户注销**：支持删除用户及其所有数据（含人脸图片）
- **摄像头镜像预览**：符合用户习惯的镜像显示

## 技术栈

| 组件 | 技术 |
|------|------|
| 开发平台 | Qt 6.11.1 + MinGW 13.1.0 |
| AI 框架 | OpenCV 5.0 (Haar + LBPH) |
| 数据库 | SQLite |
| 编程语言 | C++ / Python |
| 架构 | C++/Python 混合架构（QProcess 通信） |

## 项目结构

```
work1fuben/
├── main.cpp                    # 程序入口
├── widget.h / widget.cpp       # 主登录窗口
├── databasemanager.h / .cpp    # 数据库管理（用户、日志）
├── registerdialog.h / .cpp     # 注册对话框（含人脸采集）
├── facecapturedialog.h / .cpp  # 人脸识别登录对话框
── slidercaptcha.h / .cpp      # 滑块验证码组件
├── captchadialog.h / .cpp      # 验证码弹窗对话框
├── deleteaccountdialog.h / .cpp# 注销账户对话框
├── face_ai.py                  # Python AI 脚本（人脸检测/识别）
── work1fuben.pro              # Qt 项目文件
└── .gitignore                  # Git 忽略配置
```

## 环境要求

### 编译环境
- Qt 6.11.1（含 widgets、sql、multimedia 模块）
- MinGW 13.1.0 64-bit 或 MSVC 2019+
- CMake 3.19+

### 运行环境
- Python 3.10+
- opencv-contrib-python（含 LBPH 人脸识别器）
- numpy

## 安装与运行

### 1. 安装 Python 依赖

```bash
pip install opencv-contrib-python numpy
```

> 注意：必须安装 `opencv-contrib-python`（非 `opencv-python`），因为 LBPH 人脸识别器仅在 contrib 版本中提供。

### 2. 下载 Haar 级联文件

`opencv-contrib-python` 不包含 Haar 级联 XML 文件，程序会自动从 GitHub 下载。如果自动下载失败，可手动下载：

```bash
# 下载地址
https://raw.githubusercontent.com/opencv/opencv/master/data/haarcascades/haarcascade_frontalface_default.xml

# 放置到 Python 的 cv2 数据目录
# 通常在：Python安装目录/Lib/site-packages/cv2/data/
```

### 3. 编译运行

**使用 Qt Creator：**
1. 打开 `work1fuben.pro`
2. 选择 Release 模式
3. 点击构建并运行

**使用命令行：**
```bash
mkdir build && cd build
qmake ../work1fuben.pro
mingw32-make -j4
./release/work1fuben.exe
```

### 4. 打包分发

```bash
# 使用 windeployqt 部署 Qt 运行库
windeployqt release/work1fuben.exe

# 复制 face_ai.py 到 exe 同目录
copy ..\face_ai.py release\

# 打包
Compress-Archive -Path "release\*" -DestinationPath "smart-login-system.zip"
```

## 使用说明

1. **注册**：点击"没有账号？立即注册" → 输入用户名密码 → 点击"采集人脸" → 完成注册
2. **密码登录**：输入用户名密码 → 点击"登录" → 完成滑块验证 → 登录成功
3. **人脸登录**：切换到"人脸登录"标签 → 点击"开始识别" → 自动识别并登录
4. **注销账户**：点击"注销已有账户" → 选择用户 → 确认删除

## 注意事项

- 首次使用需先注册用户并采集人脸
- 人脸识别需要摄像头权限
- 人脸图片存储在 `faces/` 目录下，请勿手动删除
- 数据库文件为 `login_system.db`，包含所有用户数据

## 作者

肖汶奇 | 重庆大学 | 20252735
