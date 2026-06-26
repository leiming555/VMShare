#ifndef CAMERA_PROCESS_H
#define CAMERA_PROCESS_H

// 后台相机采集子进程入口函数。
// 根据编译环境自动选择 V4L2、OpenCV 或 Qt Multimedia 后端采集摄像头画面。
int runCameraProcess(int argc, char *argv[]);

#if defined(USE_OPENCV_CAMERA)
// OpenCV 摄像头索引探测子进程入口函数。
// 用独立进程测试指定摄像头索引是否能正常打开，避免主界面卡顿。
int runOpenCvProbeProcess(int argc, char *argv[]);
#endif

#endif // CAMERA_PROCESS_H
