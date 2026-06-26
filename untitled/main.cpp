#include "mainwindow.h" // 引入主窗口类的声明。
#include "processes/camera_process.h" // 引入相机子进程入口函数声明。
#include "processes/worker_process.h" // 引入工作子进程入口函数声明。
#include <QApplication> // 引入 Qt 图形应用程序类。
#include <QString> // 引入 Qt 字符串类。

int main(int argc, char *argv[]) // 程序入口函数，argc 和 argv 保存启动参数。
{
#if defined(USE_OPENCV_CAMERA) // 如果当前目标板启用了 OpenCV 相机后端。
    if (argc > 1 && QString::fromLatin1(argv[1]) == QStringLiteral("--opencv-probe")) { // 如果带有 "--opencv-probe" 参数，就进入 OpenCV 摄像头索引探测模式。
        return runOpenCvProbeProcess(argc, argv); // 运行 OpenCV 摄像头索引探测子进程，并返回探测结果。
    } // OpenCV 摄像头索引探测模式判断结束。
#endif // OpenCV 探测模式入口结束。
    if (argc > 1 && QString::fromLatin1(argv[1]) == QStringLiteral("--camera")) { // 如果带有 "--camera" 参数，就进入独立相机子进程模式。
        return runCameraProcess(argc, argv); // 运行相机子进程界面和拍照功能，并返回执行结果。
    } // 相机子进程模式判断结束。
    if (argc > 1 && QString::fromLatin1(argv[1]) == QStringLiteral("--worker")) { // 如果带有 "--worker" 参数，就进入文件统计子进程模式。
        return runWorkerProcess(argc, argv); // 运行子进程文件统计功能，并返回执行结果。
    } // 子进程模式判断结束。
    QApplication a(argc, argv); // 创建 Qt 图形应用程序对象，主进程用它来显示界面和处理事件。
    MainWindow w; // 创建主窗口对象。
#ifdef Q_OS_LINUX // 如果编译运行在 Linux 平台，通常就是 i.MX6ULL 目标板环境。
    w.showFullScreen(); // 在 i.MX6ULL 目标板上全屏显示，呈现平板电脑式界面。
#else // 如果不是 Linux 平台，通常是在 Windows 电脑上调试。
    w.show(); // 显示主窗口。
#endif // 平台显示方式判断结束。
    return a.exec(); // 进入主进程事件循环，让界面持续响应用户操作。
}
