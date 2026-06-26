QT       += core gui network multimedia multimediawidgets # 启用网络、本地通信、多媒体和视频预览模块。

greaterThan(QT_MAJOR_VERSION, 4): QT += widgets

CONFIG += c++11

TARGET_ARCH = $${QT_ARCH} # 保存当前 Qt 套件的目标架构名称。
contains(TARGET_ARCH, arm) { # 如果当前是 i.MX6ULL 这类 ARM 目标板编译环境。
    CONFIG += link_pkgconfig # 启用 pkg-config，让 qmake 能找到目标板上的 OpenCV。
    PKGCONFIG += opencv # 链接目标板 OpenCV，复用 05_opencv_camera 示例的摄像头打开方式。
    DEFINES += USE_OPENCV_CAMERA # 定义 OpenCV 相机后端开关，只在 ARM 目标板启用。
    INCLUDEPATH += /opt/fsl-imx-x11/4.1.15-2.1.0/sysroots/cortexa7hf-neon-poky-linux-gnueabi/usr/include # 加入 i.MX6ULL SDK 里的 OpenCV 头文件路径。
} # ARM 目标板 OpenCV 配置结束。

# The following define makes your compiler emit warnings if you use
# any Qt feature that has been marked deprecated (the exact warnings
# depend on your compiler). Please consult the documentation of the
# deprecated API in order to know how to port your code away from it.
DEFINES += QT_DEPRECATED_WARNINGS

# You can also make your code fail to compile if you use deprecated APIs.
# In order to do so, uncomment the following line.
# You can also select to disable deprecated APIs only up to a certain version of Qt.
#DEFINES += QT_DISABLE_DEPRECATED_BEFORE=0x060000    # disables all the APIs deprecated before Qt 6.0.0

SOURCES += \
    main.cpp \
    mainwindow.cpp \
    pages/mainwindow_home.cpp \
    pages/mainwindow_stats.cpp \
    pages/mainwindow_camera.cpp \
    pages/mainwindow_settings.cpp \
    pages/mainwindow_game.cpp \
    pages/mainwindow_lock.cpp \
    processes/camera_process.cpp \
    processes/worker_process.cpp

HEADERS += \
    mainwindow.h \
    processes/camera_process.h \
    processes/worker_process.h

# Default rules for deployment.
qnx: target.path = /tmp/$${TARGET}/bin
else: unix:!android: target.path = /opt/$${TARGET}/bin
!isEmpty(target.path): INSTALLS += target
