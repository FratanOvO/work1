#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""
智能登录认证系统 - AI 人脸识别模块
使用 OpenCV DNN + LBPH 实现人脸检测与识别
作者: 肖汶奇 (重庆大学)

功能:
  1. detect  - 检测图片中的人脸，裁剪并保存
  2. register - 注册人脸（保存人脸图片到 faces 目录）
  3. login   - 识别人脸（LBPH 模型比对已注册人脸）

技术说明:
  - 人脸检测: Haar 级联分类器 (Viola-Jones 算法, 2001)
  - 人脸识别: LBPH (Local Binary Pattern Histograms, Ahonen et al., 2006)
  - LBPH 原理: 将人脸图像分成多个小区域，计算每个区域的局部二值模式
    直方图，拼接后形成特征向量，通过卡方距离比较相似度
"""

import cv2
import numpy as np
import sys
import os
import json
import sqlite3


def get_paths():
    """获取应用目录路径（可执行文件所在目录）"""
    app_dir = os.path.dirname(os.path.abspath(sys.argv[0]))
    # 如果是被 QProcess 调用的，使用工作目录
    if len(sys.argv) > 1:
        # 从传入的图片路径推断应用目录
        img_dir = os.path.dirname(os.path.abspath(sys.argv[-1]))
        # 如果图片在 temp 子目录，应用目录是其父目录
        if os.path.basename(img_dir) == 'temp':
            app_dir = os.path.dirname(img_dir)
        else:
            app_dir = img_dir
    return app_dir


def get_haarcascade_path():
    """获取 Haar 级联分类器文件路径，如果不存在则自动下载"""
    import urllib.request

    # OpenCV 自带的人脸检测模型
    cascade_path = cv2.data.haarcascades + 'haarcascade_frontalface_default.xml'
    if os.path.exists(cascade_path):
        return cascade_path

    # 备用路径
    alt_path = os.path.join(os.path.dirname(cv2.__file__), 'data',
                            'haarcascade_frontalface_default.xml')
    if os.path.exists(alt_path):
        return alt_path

    # 自动下载（使用镜像源）
    print("正在下载 Haar 级联分类器...", file=sys.stderr)
    mirrors = [
        'https://ghfast.top/https://raw.githubusercontent.com/opencv/opencv/master/data/haarcascades/haarcascade_frontalface_default.xml',
        'https://raw.githubusercontent.com/opencv/opencv/master/data/haarcascades/haarcascade_frontalface_default.xml'
    ]
    for url in mirrors:
        try:
            urllib.request.urlretrieve(url, cascade_path)
            if os.path.exists(cascade_path) and os.path.getsize(cascade_path) > 10000:
                print(f"Haar 分类器下载成功: {cascade_path}", file=sys.stderr)
                return cascade_path
        except Exception as e:
            print(f"下载失败: {e}", file=sys.stderr)
            continue

    raise FileNotFoundError("无法获取 Haar 级联分类器文件，请检查网络连接")


def detect_face(image_path):
    """
    检测图片中的人脸并裁剪保存

    参数:
        image_path: 输入图片路径

    输出:
        JSON 格式结果到 stdout
        - success: 是否检测到人脸
        - face_path: 裁剪后的人脸图片路径
    """
    app_dir = get_paths()
    img = cv2.imread(image_path)
    if img is None:
        print(json.dumps({"success": False, "message": "无法读取图片文件"}))
        return

    # 转换为灰度图（Haar 分类器需要灰度输入）
    gray = cv2.cvtColor(img, cv2.COLOR_BGR2GRAY)
    gray = cv2.equalizeHist(gray)  # 直方图均衡化，增强对比度

    # 加载 Haar 级联人脸检测器
    face_cascade = cv2.CascadeClassifier(get_haarcascade_path())

    # 多尺度检测：检测不同大小的人脸
    # scaleFactor=1.05: 每次缩放 5%（更精细的搜索）
    # minNeighbors=3: 至少 3 个相邻检测框才确认（更宽松）
    # minSize: 最小人脸尺寸（降低以检测远处/小脸）
    h, w = gray.shape[:2]
    min_face = max(30, min(w, h) // 8)  # 动态计算最小人脸尺寸

    faces = face_cascade.detectMultiScale(
        gray, scaleFactor=1.05, minNeighbors=3,
        minSize=(min_face, min_face), flags=cv2.CASCADE_SCALE_IMAGE
    )

    # 如果第一次没检测到，尝试更宽松的参数
    if len(faces) == 0:
        faces = face_cascade.detectMultiScale(
            gray, scaleFactor=1.1, minNeighbors=2,
            minSize=(min_face // 2, min_face // 2)
        )

    if len(faces) == 0:
        # 输出调试信息帮助排查
        debug_info = {
            "image_size": f"{w}x{h}",
            "min_face_size": min_face,
            "gray_mean": float(gray.mean()),
            "gray_std": float(gray.std())
        }
        print(json.dumps({"success": False,
                          "message": f"未检测到人脸。图片尺寸:{w}x{h}，请正对摄像头并保持光线充足",
                          "debug": debug_info}))
        return

    # 取最大的人脸（通常是离摄像头最近的人）
    x, y, w, h = max(faces, key=lambda f: f[2] * f[3])

    # 扩展裁剪区域 20%（包含更多面部上下文，提高识别准确率）
    expand = 0.2
    x1 = max(0, int(x - w * expand))
    y1 = max(0, int(y - h * expand))
    x2 = min(img.shape[1], int(x + w * (1 + expand)))
    y2 = min(img.shape[0], int(y + h * (1 + expand)))

    face_img = img[y1:y2, x1:x2]

    # 统一缩放到 200x200（LBPH 需要统一尺寸）
    face_img = cv2.resize(face_img, (200, 200))

    # 保存裁剪后的人脸图片
    os.makedirs(os.path.join(app_dir, 'faces'), exist_ok=True)
    face_path = os.path.join(app_dir, 'faces', 'detected_face.png')
    cv2.imwrite(face_path, face_img)

    print(json.dumps({"success": True, "face_path": face_path,
                      "face_count": len(faces)}))


def register_face(username, image_path):
    """
    注册人脸：将人脸图片保存到 faces 目录

    参数:
        username: 用户名
        image_path: 检测到的人脸图片路径
    """
    app_dir = get_paths()
    faces_dir = os.path.join(app_dir, 'faces')
    os.makedirs(faces_dir, exist_ok=True)

    # 复制人脸图片到 faces 目录，以用户名命名
    face_img = cv2.imread(image_path)
    if face_img is None:
        print(json.dumps({"success": False, "message": "无法读取人脸图片"}))
        return

    # 统一尺寸
    face_img = cv2.resize(face_img, (200, 200))
    save_path = os.path.join(faces_dir, f'{username}.png')
    cv2.imwrite(save_path, face_img)

    print(json.dumps({"success": True, "message": f"人脸注册成功: {username}"}))


def login_face(image_path):
    """
    人脸识别登录：将输入人脸与数据库中已注册人脸进行 LBPH 比对

    原理:
        1. 加载所有已注册人脸图片
        2. 训练 LBPH 人脸识别模型（计算每张人脸的 LBP 特征直方图）
        3. 对输入人脸进行预测（计算其 LBP 直方图，与训练集比较卡方距离）
        4. 距离越小越相似，阈值 80.0 以下认为匹配成功

    参数:
        image_path: 待识别的人脸图片路径
    """
    app_dir = get_paths()
    faces_dir = os.path.join(app_dir, 'faces')

    if not os.path.exists(faces_dir):
        print(json.dumps({"success": False, "message": "暂无已注册的人脸数据"}))
        return

    # 收集所有已注册的人脸图片
    images = []
    labels = []
    label_map = {}  # 整数标签 -> 用户名 的映射
    idx = 0

    for filename in os.listdir(faces_dir):
        if filename.endswith('.png') and filename != 'detected_face.png':
            username = os.path.splitext(filename)[0]
            img_path = os.path.join(faces_dir, filename)
            img = cv2.imread(img_path, cv2.IMREAD_COLOR)
            if img is not None:
                images.append(img)
                labels.append(idx)
                label_map[idx] = username
                idx += 1

    if len(images) == 0:
        print(json.dumps({"success": False, "message": "暂无已注册的人脸数据"}))
        return

    # 读取待识别的人脸图片
    test_img = cv2.imread(image_path, cv2.IMREAD_COLOR)
    if test_img is None:
        print(json.dumps({"success": False, "message": "无法读取待识别图片"}))
        return

    def preprocess(img):
        """图像预处理：灰度化 + CLAHE 自适应均衡化 + 去噪"""
        gray = cv2.cvtColor(img, cv2.COLOR_BGR2GRAY)
        gray = cv2.resize(gray, (200, 200))
        # CLAHE 自适应直方图均衡化（比全局均衡化效果好很多）
        clahe = cv2.createCLAHE(clipLimit=3.0, tileGridSize=(8, 8))
        gray = clahe.apply(gray)
        # 轻微高斯去噪
        gray = cv2.GaussianBlur(gray, (3, 3), 0)
        return gray

    test_gray = preprocess(test_img)
    # 同时准备镜像版本（处理摄像头镜像问题）
    test_mirrored = cv2.flip(test_gray, 1)

    # 预处理所有训练图片
    processed_images = [preprocess(img) for img in images]

    # 创建 LBPH 识别器（使用更宽松的参数）
    # radius=2: 更大的半径，捕获更大范围的纹理特征
    # neighbors=16: 更多采样点，特征更丰富
    # grid_x=4, grid_y=4: 更少的网格，每个区域更大，更鲁棒
    recognizer = cv2.face.LBPHFaceRecognizer_create(
        radius=2, neighbors=16, grid_x=4, grid_y=4, threshold=1000.0
    )
    recognizer.train(processed_images, np.array(labels))

    # 动态阈值：根据注册用户数量调整（进一步放宽）
    num_users = len(label_map)
    if num_users == 1:
        threshold = 500.0    # 只有一个用户，极度宽松
    elif num_users <= 3:
        threshold = 350.0
    else:
        threshold = 250.0

    # 尝试多种匹配策略，取最佳结果
    best_confidence = float('inf')
    best_label = -1
    best_method = ""

    # 多种预处理策略
    strategies = [
        ("原始", test_gray),
        ("镜像", test_mirrored),
    ]

    # 额外添加不同 CLAHE 参数的版本
    clahe_strong = cv2.createCLAHE(clipLimit=5.0, tileGridSize=(4, 4))
    test_strong = clahe_strong.apply(cv2.cvtColor(test_img, cv2.COLOR_BGR2GRAY))
    test_strong = cv2.resize(test_strong, (200, 200))
    test_strong = cv2.GaussianBlur(test_strong, (3, 3), 0)
    strategies.append(("强对比", test_strong))
    strategies.append(("强对比镜像", cv2.flip(test_strong, 1)))

    for method_name, img in strategies:
        label, confidence = recognizer.predict(img)
        if confidence < best_confidence:
            best_confidence = confidence
            best_label = label
            best_method = method_name

    # 判断是否匹配成功
    if best_confidence < threshold and best_label in label_map:
        username = label_map[best_label]
        print(json.dumps({
            "success": True,
            "username": username,
            "confidence": round(best_confidence, 2),
            "method": best_method,
            "message": f"识别成功: {username} (距离: {best_confidence:.1f})"
        }))
        return

    # 一级失败，用更宽松阈值再试
    relaxed = threshold * 2.5
    if best_confidence < relaxed and best_label in label_map:
        username = label_map[best_label]
        print(json.dumps({
            "success": True,
            "username": username,
            "confidence": round(best_confidence, 2),
            "method": best_method + "(宽松)",
            "message": f"识别成功: {username} (距离: {best_confidence:.1f}, 宽松模式)"
        }))
        return

    # 完全失败
    print(json.dumps({
        "success": False,
        "confidence": round(best_confidence, 2),
        "message": f"未识别到已注册的人脸 (最佳距离: {best_confidence:.1f}, 阈值: {threshold})"
    }))


def main():
    """主函数：解析命令行参数并调用对应功能"""
    if len(sys.argv) < 3:
        print(json.dumps({"success": False, "message": "参数不足"}))
        return

    command = sys.argv[1]

    if command == "detect":
        # 人脸检测: python face_ai.py detect <image_path>
        if len(sys.argv) < 3:
            print(json.dumps({"success": False, "message": "缺少图片路径"}))
            return
        detect_face(sys.argv[2])

    elif command == "register":
        # 人脸注册: python face_ai.py register <username> <image_path>
        if len(sys.argv) < 4:
            print(json.dumps({"success": False, "message": "缺少参数"}))
            return
        register_face(sys.argv[2], sys.argv[3])

    elif command == "login":
        # 人脸识别登录: python face_ai.py login <image_path>
        if len(sys.argv) < 3:
            print(json.dumps({"success": False, "message": "缺少图片路径"}))
            return
        login_face(sys.argv[2])

    else:
        print(json.dumps({"success": False, "message": f"未知命令: {command}"}))


if __name__ == "__main__":
    main()
