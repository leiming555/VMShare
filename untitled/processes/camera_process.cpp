#include "camera_process.h" // 引入相机子进程入口函数声明。

#include <QCoreApplication> // 引入 Qt 非图形应用程序类。
#include <QDateTime> // 引入日期时间类，用来给照片文件名添加时间戳。
#include <QDir> // 引入目录类，用来创建照片保存目录。
#include <QFile> // 引入文件类，用来读写摄像头帧数据。
#include <QImage> // 引入图片类，用来在 Linux V4L2 子进程里保存摄像头画面。
#include <QList> // 引入列表类，用来保存 Qt 枚举到的摄像头设备。
#include <QProcess> // 引入进程管理类，用来给 OpenCV 摄像头索引做超时探测。
#include <QStandardPaths> // 引入标准路径类，用来获取系统图片保存目录。
#include <QString> // 引入 Qt 字符串类。
#include <QStringList> // 引入 Qt 字符串列表类，用来读取程序参数。
#include <QTimer> // 引入定时器类，用来让相机子进程定时采集画面。
#include <QVector> // 引入动态数组类，用来保存多个 Linux V4L2 采集缓冲区。
#include <cerrno> // 引入 errno 错误码，用来判断 Linux 摄像头系统调用失败原因。
#include <cstdio> // 引入 C 标准输出函数，用来让相机子进程给主进程发送文本消息。
#include <cstring> // 引入内存清零函数，用来初始化 Linux V4L2 结构体。
#include <exception> // 引入标准异常类，用来捕获 OpenCV 后端可能抛出的异常。

#if defined(Q_OS_LINUX) // 如果当前编译目标是 Linux。
#include <fcntl.h> // 引入 open 函数和文件打开标志，用来打开 /dev/video*。
#include <linux/videodev2.h> // 引入 Linux V4L2 摄像头接口定义。
#include <signal.h> // 引入 Linux 信号函数，用来给打开摄像头节点设置超时。
#include <sys/ioctl.h> // 引入 ioctl 函数，用来配置 V4L2 摄像头。
#include <sys/mman.h> // 引入 mmap 函数，用来映射摄像头采集缓冲区。
#include <sys/select.h> // 引入 select 函数，用来等待摄像头帧就绪。
#include <unistd.h> // 引入 close 函数，用来关闭 Linux 摄像头设备。
#endif // Linux 头文件引入结束。

#if QT_VERSION >= QT_VERSION_CHECK(6, 0, 0) // 如果当前使用 Qt 6。
#include <QCamera> // 引入 Qt 6 摄像头类。
#include <QCameraDevice> // 引入 Qt 6 摄像头设备类。
#include <QImageCapture> // 引入 Qt 6 拍照类。
#include <QMediaCaptureSession> // 引入 Qt 6 多媒体采集会话类。
#include <QMediaDevices> // 引入 Qt 6 多媒体设备枚举类。
#include <QVideoWidget> // 引入 Qt 6 视频控件类。
#else // 如果当前使用 Qt 5。
#include <QCamera> // 引入 Qt 5 摄像头类。
#include <QCameraImageCapture> // 引入 Qt 5 拍照类。
#include <QCameraInfo> // 引入 Qt 5 摄像头信息类。
#include <QCameraViewfinder> // 引入 Qt 5 摄像头取景器控件。
#include <QCameraViewfinderSettings> // 引入 Qt 5 取景器设置类。
#endif // Qt 版本判断结束。

#if defined(USE_OPENCV_CAMERA) // 如果当前目标板启用了 OpenCV 相机后端。
#include "opencv2/core/core.hpp" // 引入 OpenCV 核心数据结构。
#include "opencv2/highgui/highgui.hpp" // 引入 OpenCV 摄像头和图片接口。
#endif // OpenCV 相机后端头文件引入结束。

// ========== 通用辅助函数 ==========

static QString cameraPhotoSavePath() // 定义相机子进程生成照片保存路径的辅助函数。
{
    QString dirPath = QDir::tempPath() + QStringLiteral("/untitled-camera"); // 使用临时目录保存连续采集帧。
    if (dirPath.isEmpty()) { // 如果临时目录路径异常为空。
        dirPath = QDir::currentPath(); // 使用当前工作目录作为兜底保存目录。
    }
    QDir dir(dirPath); // 创建图片保存目录对象。
    if (!dir.exists()) { // 如果图片保存目录不存在。
        dir.mkpath(QStringLiteral(".")); // 创建图片保存目录。
    }
    const QString fileName = QDateTime::currentDateTime().toString(QStringLiteral("yyyyMMdd_hhmmss_zzz")); // 用当前时间和毫秒生成照片文件名。
    return dir.filePath(QStringLiteral("photo_%1.jpg").arg(fileName)); // 返回完整照片保存路径。
}

static bool sendCameraLine(const QString &line) // 定义相机子进程向主进程发送一行文本消息的辅助函数。
{
    const QByteArray data = (line + '\n').toLocal8Bit(); // 把消息加上换行符并转成本地编码字节。
    const size_t written = std::fwrite(data.constData(), 1, size_t(data.size()), stdout); // 把消息写到标准输出。
    std::fflush(stdout); // 立即刷新标准输出。
    return written == size_t(data.size()); // 返回是否完整写出了整行消息。
}

// ========== Linux V4L2 摄像头采集 ==========

#if defined(Q_OS_LINUX) // 如果当前编译目标是 Linux，就启用直接 V4L2 相机采集。

struct V4l2MappedBuffer // 定义单个 Linux V4L2 mmap 缓冲区结构体。
{
    uchar *data = nullptr; // 保存当前 mmap 缓冲区在子进程里的内存地址。
    size_t length = 0; // 保存当前 mmap 缓冲区的字节长度。
};

struct V4l2CameraState // 定义 Linux V4L2 摄像头运行状态结构体。
{
    int fd = -1; // 保存 /dev/video* 设备文件描述符。
    QVector<V4l2MappedBuffer> buffers; // 保存已经 mmap 映射出来的多个摄像头缓冲区。
    QString devicePath; // 保存当前实际打开的摄像头设备路径。
    int width = 0; // 保存当前摄像头输出宽度。
    int height = 0; // 保存当前摄像头输出高度。
    int bytesPerLine = 0; // 保存当前摄像头每行图像字节数。
    quint32 pixelFormat = 0; // 保存当前摄像头像素格式。
    int waitCount = 0; // 保存连续等待帧就绪的次数。
};

static volatile sig_atomic_t cameraOpenTimedOut = 0; // 保存打开摄像头节点是否已经被超时信号打断。

static void handleCameraOpenAlarm(int signalNumber) // 定义打开摄像头节点超时时的信号处理函数。
{
    Q_UNUSED(signalNumber); // 标记信号编号当前不需要使用。
    cameraOpenTimedOut = 1; // 标记当前打开摄像头节点已经超时。
}

static int retryIoctl(int fd, unsigned long request, void *arg) // 定义自动重试的 ioctl 辅助函数。
{
    int result = -1; // 保存 ioctl 调用结果。
    do { // 开始执行 ioctl，并在被信号打断时重试。
        result = ::ioctl(fd, request, arg); // 调用 Linux ioctl 配置或读取摄像头。
    } while (result == -1 && errno == EINTR); // 如果 ioctl 被信号打断，就重新执行一次。
    return result; // 返回最终 ioctl 调用结果。
}

static QString v4l2ErrorText(const QString &action) // 定义生成 V4L2 错误提示文本的辅助函数。
{
    return action + QString::fromUtf8("失败：") + QString::fromLocal8Bit(::strerror(errno)); // 返回带系统错误原因的中文提示。
}

static int openCameraDeviceWithTimeout(const QString &path, QString &errorText) // 定义带超时保护的摄像头节点打开函数。
{
    const QByteArray localPath = path.toLocal8Bit(); // 把设备路径转换成本地字节编码。
    struct sigaction alarmAction; // 创建新的 SIGALRM 信号处理配置。
    std::memset(&alarmAction, 0, sizeof(alarmAction)); // 清空新的 SIGALRM 信号处理配置。
    alarmAction.sa_handler = handleCameraOpenAlarm; // 设置 SIGALRM 到来时只标记打开超时。
    sigemptyset(&alarmAction.sa_mask); // 清空信号处理期间需要屏蔽的信号集合。
    alarmAction.sa_flags = 0; // 不设置 SA_RESTART，让阻塞的 open 有机会被信号打断。
    struct sigaction oldAction; // 创建旧的 SIGALRM 信号处理配置备份。
    std::memset(&oldAction, 0, sizeof(oldAction)); // 清空旧信号处理配置备份。
    const bool alarmReady = ::sigaction(SIGALRM, &alarmAction, &oldAction) == 0; // 安装新的 SIGALRM 处理函数并记录是否成功。
    cameraOpenTimedOut = 0; // 每次打开前重置超时标记。
    if (alarmReady) { // 如果 SIGALRM 处理函数安装成功。
        ::alarm(2); // 设置 2 秒打开超时。
    }
    const int fd = ::open(localPath.constData(), O_RDWR | O_NONBLOCK, 0); // 打开当前摄像头设备节点。
    const int savedErrno = errno; // 立即保存 open 返回后的 errno。
    if (alarmReady) { // 如果之前安装过 SIGALRM 处理函数。
        ::alarm(0); // 取消尚未触发的打开超时定时器。
        ::sigaction(SIGALRM, &oldAction, nullptr); // 恢复进入函数前的 SIGALRM 处理函数。
    }
    if (fd == -1) { // 如果摄像头节点打开失败。
        if (cameraOpenTimedOut != 0 || savedErrno == EINTR) { // 如果失败原因是超时信号打断。
            errorText = QString::fromUtf8("打开超时，可能不是实际摄像头采集节点"); // 生成打开超时提示。
        } else { // 如果失败原因不是超时。
            errorText = QString::fromLocal8Bit(::strerror(savedErrno)); // 生成系统返回的打开失败原因。
        }
    }
    errno = savedErrno; // 恢复 open 对应的 errno。
    return fd; // 返回打开得到的文件描述符，失败时返回 -1。
}

static QString fourccToString(quint32 format) // 定义把 V4L2 四字符格式转成文本的辅助函数。
{
    char text[5]; // 创建四字符格式文本缓冲区。
    text[0] = char(format & 0xff); // 取出 FOURCC 第 1 个字符。
    text[1] = char((format >> 8) & 0xff); // 取出 FOURCC 第 2 个字符。
    text[2] = char((format >> 16) & 0xff); // 取出 FOURCC 第 3 个字符。
    text[3] = char((format >> 24) & 0xff); // 取出 FOURCC 第 4 个字符。
    text[4] = '\0'; // 给 C 字符串添加结束符。
    return QString::fromLatin1(text); // 返回 Qt 字符串形式的 FOURCC 文本。
}

static int clampColor(int value) // 定义颜色分量限制函数。
{
    if (value < 0) { // 如果颜色值小于 0。
        return 0; // 返回最小颜色值 0。
    }
    if (value > 255) { // 如果颜色值大于 255。
        return 255; // 返回最大颜色值 255。
    }
    return value; // 返回合法范围内的颜色值。
}

static void writeYuvPixel(uchar *line, int x, int yValue, int uValue, int vValue) // 定义把一个 YUV 像素写成 RGB 像素的辅助函数。
{
    const int c = yValue - 16; // 计算 YUV 转 RGB 使用的亮度分量。
    const int d = uValue - 128; // 计算 YUV 转 RGB 使用的蓝色色差分量。
    const int e = vValue - 128; // 计算 YUV 转 RGB 使用的红色色差分量。
    line[x * 3 + 0] = uchar(clampColor((298 * c + 409 * e + 128) >> 8)); // 写入 RGB 像素的红色分量。
    line[x * 3 + 1] = uchar(clampColor((298 * c - 100 * d - 208 * e + 128) >> 8)); // 写入 RGB 像素的绿色分量。
    line[x * 3 + 2] = uchar(clampColor((298 * c + 516 * d + 128) >> 8)); // 写入 RGB 像素的蓝色分量。
}

static QImage yuyvToImage(const uchar *data, int width, int height, int bytesPerLine) // 定义把 YUYV 摄像头帧转换为 QImage 的辅助函数。
{
    QImage image(width, height, QImage::Format_RGB888); // 创建 RGB888 图片对象。
    for (int y = 0; y < height; ++y) { // 遍历每一行图像。
        uchar *line = image.scanLine(y); // 取得当前输出图片行的写入地址。
        const uchar *source = data + y * bytesPerLine; // 取得当前输入 YUYV 行的读取地址。
        for (int x = 0; x + 1 < width; x += 2) { // 每次处理两个共享 U/V 分量的像素。
            const int y0 = source[x * 2 + 0]; // 读取第一个像素的 Y 分量。
            const int u = source[x * 2 + 1]; // 读取这一对像素共享的 U 分量。
            const int y1 = source[x * 2 + 2]; // 读取第二个像素的 Y 分量。
            const int v = source[x * 2 + 3]; // 读取这一对像素共享的 V 分量。
            writeYuvPixel(line, x, y0, u, v); // 把第一个像素转换成 RGB。
            writeYuvPixel(line, x + 1, y1, u, v); // 把第二个像素转换成 RGB。
        }
    }
    return image; // 返回转换后的 RGB 图片。
}

static QImage uyvyToImage(const uchar *data, int width, int height, int bytesPerLine) // 定义把 UYVY 摄像头帧转换为 QImage 的辅助函数。
{
    QImage image(width, height, QImage::Format_RGB888); // 创建 RGB888 图片对象。
    for (int y = 0; y < height; ++y) { // 遍历每一行图像。
        uchar *line = image.scanLine(y); // 取得当前输出图片行的写入地址。
        const uchar *source = data + y * bytesPerLine; // 取得当前输入 UYVY 行的读取地址。
        for (int x = 0; x + 1 < width; x += 2) { // 每次处理两个共享 U/V 分量的像素。
            const int u = source[x * 2 + 0]; // 读取这一对像素共享的 U 分量。
            const int y0 = source[x * 2 + 1]; // 读取第一个像素的 Y 分量。
            const int v = source[x * 2 + 2]; // 读取这一对像素共享的 V 分量。
            const int y1 = source[x * 2 + 3]; // 读取第二个像素的 Y 分量。
            writeYuvPixel(line, x, y0, u, v); // 把第一个像素转换成 RGB。
            writeYuvPixel(line, x + 1, y1, u, v); // 把第二个像素转换成 RGB。
        }
    }
    return image; // 返回转换后的 RGB 图片。
}

static bool saveV4l2Frame(const V4l2CameraState &state, const uchar *frameData, unsigned int bytesUsed) // 定义保存一帧 V4L2 画面的辅助函数。
{
    const QString filePath = cameraPhotoSavePath(); // 生成当前帧要保存的图片路径。
    if (state.pixelFormat == V4L2_PIX_FMT_MJPEG) { // 如果当前摄像头输出 MJPEG 数据。
        QFile file(filePath); // 创建 MJPEG 图片文件对象。
        if (!file.open(QIODevice::WriteOnly | QIODevice::Truncate)) { // 如果图片文件无法写入。
            sendCameraLine(QStringLiteral("error:") + QString::fromUtf8("保存 MJPEG 帧失败：") + file.errorString());
            return false;
        }
        if (file.write(reinterpret_cast<const char *>(frameData), qint64(bytesUsed)) != qint64(bytesUsed)) { // 如果 MJPEG 数据没有完整写入文件。
            sendCameraLine(QStringLiteral("error:") + QString::fromUtf8("写入 MJPEG 帧失败：") + file.errorString());
            return false;
        }
        sendCameraLine(QStringLiteral("frame:") + filePath); // 把保存好的 MJPEG 图片路径发送给主进程。
        return true;
    }
    QImage image; // 创建用于保存的图片对象。
    if (state.pixelFormat == V4L2_PIX_FMT_YUYV) { // 如果当前摄像头输出 YUYV 数据。
        image = yuyvToImage(frameData, state.width, state.height, state.bytesPerLine);
    } else if (state.pixelFormat == V4L2_PIX_FMT_UYVY) { // 如果当前摄像头输出 UYVY 数据。
        image = uyvyToImage(frameData, state.width, state.height, state.bytesPerLine);
    } else if (state.pixelFormat == V4L2_PIX_FMT_RGB24) { // 如果当前摄像头输出 RGB24 数据。
        image = QImage(frameData, state.width, state.height, state.bytesPerLine, QImage::Format_RGB888).copy();
    } else { // 如果当前像素格式不是本程序支持的格式。
        sendCameraLine(QStringLiteral("error:") + QString::fromUtf8("摄像头格式不支持：") + fourccToString(state.pixelFormat));
        return false;
    }
    if (image.isNull()) { // 如果图片对象为空。
        sendCameraLine(QStringLiteral("error:") + QString::fromUtf8("摄像头帧转换失败。"));
        return false;
    }
    if (!image.save(filePath, "JPG")) { // 如果图片保存为 JPG 失败。
        sendCameraLine(QStringLiteral("error:") + QString::fromUtf8("保存摄像头帧失败：") + filePath);
        return false;
    }
    sendCameraLine(QStringLiteral("frame:") + filePath); // 把保存好的图片路径发送给主进程。
    return true;
}

static void closeV4l2Camera(V4l2CameraState &state) // 定义关闭 V4L2 摄像头的辅助函数。
{
    if (state.fd != -1) { // 如果摄像头设备已经打开。
        int type = V4L2_BUF_TYPE_VIDEO_CAPTURE; // 准备停止视频采集流的类型参数。
        retryIoctl(state.fd, VIDIOC_STREAMOFF, &type); // 请求摄像头停止采集流。
    }
    for (V4l2MappedBuffer &mappedBuffer : state.buffers) { // 遍历所有已经映射的 V4L2 缓冲区。
        if (mappedBuffer.data != nullptr) { // 如果当前缓冲区已经成功映射。
            ::munmap(mappedBuffer.data, mappedBuffer.length); // 解除当前摄像头缓冲区映射。
            mappedBuffer.data = nullptr; // 清空当前缓冲区地址。
            mappedBuffer.length = 0; // 清空当前缓冲区长度。
        }
    }
    state.buffers.clear(); // 清空缓冲区列表。
    if (state.fd != -1) { // 如果摄像头文件描述符有效。
        ::close(state.fd); // 关闭摄像头设备文件。
        state.fd = -1; // 把摄像头文件描述符重置为无效值。
    }
}

static bool configureV4l2Camera(V4l2CameraState &state, QString &errorText) // 定义配置 V4L2 摄像头格式和缓冲区的辅助函数。
{
    const quint32 pixelFormats[] = {V4L2_PIX_FMT_YUYV, V4L2_PIX_FMT_UYVY, V4L2_PIX_FMT_MJPEG, V4L2_PIX_FMT_RGB24}; // 准备优先尝试的摄像头像素格式。
    const int sizes[2][2] = {{640, 480}, {320, 240}}; // 准备优先尝试的摄像头分辨率。
    bool formatReady = false; // 记录是否已经成功设置支持的摄像头格式。
    sendCameraLine(QStringLiteral("message:") + QString::fromUtf8("正在配置摄像头：%1").arg(state.devicePath));
    for (int sizeIndex = 0; sizeIndex < 2 && !formatReady; ++sizeIndex) { // 遍历候选分辨率。
        for (int formatIndex = 0; formatIndex < 4 && !formatReady; ++formatIndex) { // 遍历候选像素格式。
            v4l2_format format; // 创建 V4L2 格式结构体。
            std::memset(&format, 0, sizeof(format)); // 清空 V4L2 格式结构体。
            format.type = V4L2_BUF_TYPE_VIDEO_CAPTURE; // 设置格式类型为视频采集。
            format.fmt.pix.width = sizes[sizeIndex][0]; // 设置请求的图像宽度。
            format.fmt.pix.height = sizes[sizeIndex][1]; // 设置请求的图像高度。
            format.fmt.pix.pixelformat = pixelFormats[formatIndex]; // 设置请求的像素格式。
            format.fmt.pix.field = V4L2_FIELD_ANY; // 让驱动自动选择场格式。
            sendCameraLine(QStringLiteral("message:") + QString::fromUtf8("正在尝试格式：%1 %2x%3").arg(fourccToString(pixelFormats[formatIndex])).arg(sizes[sizeIndex][0]).arg(sizes[sizeIndex][1]));
            if (retryIoctl(state.fd, VIDIOC_S_FMT, &format) == -1) { // 如果当前格式设置失败。
                continue; // 尝试下一个候选格式。
            }
            if (format.fmt.pix.pixelformat == V4L2_PIX_FMT_YUYV || format.fmt.pix.pixelformat == V4L2_PIX_FMT_UYVY || format.fmt.pix.pixelformat == V4L2_PIX_FMT_MJPEG || format.fmt.pix.pixelformat == V4L2_PIX_FMT_RGB24) { // 如果驱动最终给出的格式可处理。
                state.width = int(format.fmt.pix.width); // 保存驱动实际采用的图像宽度。
                state.height = int(format.fmt.pix.height); // 保存驱动实际采用的图像高度。
                state.pixelFormat = format.fmt.pix.pixelformat; // 保存驱动实际采用的像素格式。
                state.bytesPerLine = int(format.fmt.pix.bytesperline); // 保存驱动实际采用的每行字节数。
                if (state.bytesPerLine <= 0 && state.pixelFormat == V4L2_PIX_FMT_RGB24) { // 如果 RGB24 没有返回每行字节数。
                    state.bytesPerLine = state.width * 3; // 使用 RGB24 默认每行字节数。
                }
                if (state.bytesPerLine <= 0) { // 如果其他格式没有返回每行字节数。
                    state.bytesPerLine = state.width * 2; // 使用 YUYV 常见每行字节数兜底。
                }
                formatReady = true; // 标记摄像头格式已经准备好。
                sendCameraLine(QStringLiteral("message:") + QString::fromUtf8("格式设置成功：%1 %2x%3").arg(fourccToString(state.pixelFormat)).arg(state.width).arg(state.height));
            }
        }
    }
    if (!formatReady) { // 如果没有找到可处理格式。
        errorText = QString::fromUtf8("无法设置 YUYV/UYVY/MJPEG/RGB24 摄像头格式。");
        return false;
    }
    v4l2_requestbuffers request; // 创建 V4L2 缓冲区申请结构体。
    std::memset(&request, 0, sizeof(request)); // 清空 V4L2 缓冲区申请结构体。
    request.count = 4; // 请求四个 mmap 采集缓冲区。
    request.type = V4L2_BUF_TYPE_VIDEO_CAPTURE; // 设置缓冲区类型为视频采集。
    request.memory = V4L2_MEMORY_MMAP; // 设置缓冲区内存类型为 mmap。
    sendCameraLine(QStringLiteral("message:") + QString::fromUtf8("正在申请摄像头 mmap 缓冲区..."));
    if (retryIoctl(state.fd, VIDIOC_REQBUFS, &request) == -1) { // 如果申请摄像头缓冲区失败。
        errorText = v4l2ErrorText(QString::fromUtf8("申请摄像头缓冲区"));
        return false;
    }
    if (request.count < 1) { // 如果驱动没有分配任何缓冲区。
        errorText = QString::fromUtf8("摄像头驱动没有分配采集缓冲区。");
        return false;
    }
    sendCameraLine(QStringLiteral("message:") + QString::fromUtf8("摄像头驱动分配了 %1 个缓冲区。").arg(request.count));
    state.buffers.clear(); // 清空旧缓冲区列表。
    for (unsigned int index = 0; index < request.count; ++index) { // 遍历驱动实际分配的每一个缓冲区。
        v4l2_buffer buffer; // 创建 V4L2 缓冲区描述结构体。
        std::memset(&buffer, 0, sizeof(buffer)); // 清空 V4L2 缓冲区描述结构体。
        buffer.type = V4L2_BUF_TYPE_VIDEO_CAPTURE; // 设置缓冲区类型为视频采集。
        buffer.memory = V4L2_MEMORY_MMAP; // 设置缓冲区内存类型为 mmap。
        buffer.index = index; // 设置当前要查询的缓冲区索引。
        if (retryIoctl(state.fd, VIDIOC_QUERYBUF, &buffer) == -1) { // 如果查询当前缓冲区信息失败。
            errorText = v4l2ErrorText(QString::fromUtf8("查询摄像头缓冲区"));
            return false;
        }
        void *mappedAddress = ::mmap(nullptr, buffer.length, PROT_READ | PROT_WRITE, MAP_SHARED, state.fd, buffer.m.offset); // 把当前摄像头缓冲区映射到子进程地址空间。
        if (mappedAddress == MAP_FAILED) { // 如果当前缓冲区映射失败。
            errorText = v4l2ErrorText(QString::fromUtf8("映射摄像头缓冲区"));
            return false;
        }
        V4l2MappedBuffer mappedBuffer; // 创建当前缓冲区记录对象。
        mappedBuffer.data = static_cast<uchar *>(mappedAddress); // 保存当前缓冲区映射地址。
        mappedBuffer.length = buffer.length; // 保存当前缓冲区映射长度。
        state.buffers.append(mappedBuffer); // 把当前缓冲区加入 V4L2 缓冲区列表。
    }
    sendCameraLine(QStringLiteral("message:") + QString::fromUtf8("摄像头缓冲区映射完成，正在提交采集队列..."));
    for (int index = 0; index < state.buffers.size(); ++index) { // 遍历所有已经映射的 V4L2 缓冲区。
        v4l2_buffer buffer; // 创建 V4L2 缓冲区描述结构体。
        std::memset(&buffer, 0, sizeof(buffer)); // 清空 V4L2 缓冲区描述结构体。
        buffer.type = V4L2_BUF_TYPE_VIDEO_CAPTURE; // 设置缓冲区类型为视频采集。
        buffer.memory = V4L2_MEMORY_MMAP; // 设置缓冲区内存类型为 mmap。
        buffer.index = static_cast<unsigned int>(index); // 设置当前要提交给驱动的缓冲区索引。
        if (retryIoctl(state.fd, VIDIOC_QBUF, &buffer) == -1) { // 如果把当前缓冲区放入采集队列失败。
            errorText = v4l2ErrorText(QString::fromUtf8("提交摄像头缓冲区"));
            return false;
        }
    }
    int type = V4L2_BUF_TYPE_VIDEO_CAPTURE; // 准备启动视频采集流的类型参数。
    sendCameraLine(QStringLiteral("message:") + QString::fromUtf8("正在启动摄像头采集流..."));
    if (retryIoctl(state.fd, VIDIOC_STREAMON, &type) == -1) { // 如果启动摄像头采集流失败。
        errorText = v4l2ErrorText(QString::fromUtf8("启动摄像头采集流"));
        return false;
    }
    return true; // 返回配置成功。
}

static QStringList linuxCameraDeviceCandidates() // 定义 Linux 摄像头设备候选列表函数。
{
    QStringList devices; // 创建摄像头设备候选列表。
    devices << QStringLiteral("/dev/video0") << QStringLiteral("/dev/video1") << QStringLiteral("/dev/video2") << QStringLiteral("/dev/video3"); // 优先加入最常见的 V4L2 采集节点顺序。
    QDir devDir(QStringLiteral("/dev")); // 创建 /dev 目录对象。
    const QStringList entries = devDir.entryList(QStringList() << QStringLiteral("video*"), QDir::System | QDir::NoDotAndDotDot, QDir::Name); // 枚举 /dev 下所有 video* 设备节点。
    for (const QString &entry : entries) { // 遍历系统枚举到的摄像头节点名称。
        const QString path = devDir.absoluteFilePath(entry); // 生成摄像头节点绝对路径。
        if (!devices.contains(path)) { // 如果候选列表里还没有这个设备路径。
            devices << path; // 把这个设备路径加入候选列表。
        }
    }
    return devices; // 返回摄像头设备候选列表。
}

static QStringList existingLinuxCameraDevices() // 定义 Linux 已存在摄像头节点列表函数。
{
    QStringList existingDevices; // 创建实际存在的摄像头设备列表。
    const QStringList candidates = linuxCameraDeviceCandidates(); // 取得候选摄像头设备路径列表。
    for (const QString &path : candidates) { // 遍历每一个候选摄像头路径。
        if (QFile::exists(path) && !existingDevices.contains(path)) { // 如果设备节点存在并且还没有加入列表。
            existingDevices << path; // 把这个实际存在的设备节点加入列表。
        }
    }
    return existingDevices; // 返回实际存在的摄像头设备节点列表。
}

static bool openV4l2Camera(V4l2CameraState &state, QString &errorText) // 定义打开 V4L2 摄像头的辅助函数。
{
    const QStringList devices = linuxCameraDeviceCandidates(); // 取得 Linux 摄像头设备候选列表。
    QString lastError; // 保存最后一次打开或配置失败的原因。
    for (const QString &path : devices) { // 遍历每一个候选摄像头设备路径。
        if (!QFile::exists(path)) { // 如果当前候选设备节点并不存在。
            continue; // 直接尝试下一个候选设备节点。
        }
        sendCameraLine(QStringLiteral("message:") + QString::fromUtf8("正在尝试摄像头节点：%1").arg(path));
        QString openError; // 保存当前摄像头节点打开失败原因。
        state.fd = openCameraDeviceWithTimeout(path, openError); // 带 2 秒超时打开当前摄像头设备节点。
        if (state.fd == -1) { // 如果当前摄像头设备打开失败。
            lastError = path + QStringLiteral(": ") + openError;
            sendCameraLine(QStringLiteral("message:") + QString::fromUtf8("%1 打开失败：%2").arg(path, openError));
            continue; // 尝试下一个摄像头设备。
        }
        sendCameraLine(QStringLiteral("message:") + QString::fromUtf8("%1 已打开，正在查询 V4L2 能力...").arg(path));
        v4l2_capability capability; // 创建 V4L2 能力查询结构体。
        std::memset(&capability, 0, sizeof(capability)); // 清空 V4L2 能力查询结构体。
        if (retryIoctl(state.fd, VIDIOC_QUERYCAP, &capability) == -1) { // 如果查询设备能力失败。
            lastError = path + QStringLiteral(": ") + v4l2ErrorText(QString::fromUtf8("查询摄像头能力"));
            sendCameraLine(QStringLiteral("message:") + lastError);
            closeV4l2Camera(state); // 关闭当前失败的摄像头设备。
            continue; // 尝试下一个摄像头设备。
        }
        sendCameraLine(QStringLiteral("message:") + QString::fromUtf8("%1 能力查询成功，正在判断是否可采集...").arg(path));
        quint32 capabilityFlags = capability.capabilities; // 默认使用摄像头能力标志。
        if ((capability.capabilities & V4L2_CAP_DEVICE_CAPS) != 0) { // 如果驱动提供了设备专用能力标志。
            capabilityFlags = capability.device_caps; // 使用设备专用能力标志。
        }
        if ((capabilityFlags & V4L2_CAP_VIDEO_CAPTURE) == 0) { // 如果当前设备不是视频采集设备。
            lastError = path + QString::fromUtf8(": 不是视频采集设备");
            sendCameraLine(QStringLiteral("message:") + lastError);
            closeV4l2Camera(state); // 关闭当前不合适的设备。
            continue; // 尝试下一个摄像头设备。
        }
        if ((capabilityFlags & V4L2_CAP_STREAMING) == 0) { // 如果当前设备不支持流式采集。
            lastError = path + QString::fromUtf8(": 不支持 mmap 流式采集");
            sendCameraLine(QStringLiteral("message:") + lastError);
            closeV4l2Camera(state); // 关闭当前不合适的设备。
            continue; // 尝试下一个摄像头设备。
        }
        state.devicePath = path; // 保存当前成功打开的设备路径。
        sendCameraLine(QStringLiteral("message:") + QString::fromUtf8("%1 是可采集设备，正在配置格式和缓冲区...").arg(path));
        if (configureV4l2Camera(state, lastError)) { // 如果当前摄像头配置成功。
            return true; // 返回打开成功。
        }
        lastError = path + QStringLiteral(": ") + lastError;
        sendCameraLine(QStringLiteral("message:") + lastError);
        closeV4l2Camera(state); // 关闭配置失败的摄像头设备。
    }
    errorText = lastError.isEmpty() ? QString::fromUtf8("没有找到可打开的 /dev/video* 摄像头。") : lastError;
    return false; // 返回打开失败。
}

static void captureV4l2Frame(V4l2CameraState &state) // 定义采集一帧 V4L2 画面的辅助函数。
{
    fd_set readSet; // 创建 select 使用的文件描述符集合。
    FD_ZERO(&readSet); // 清空文件描述符集合。
    FD_SET(state.fd, &readSet); // 把摄像头文件描述符加入等待集合。
    timeval timeout; // 创建 select 等待超时时间。
    timeout.tv_sec = 0; // 设置 select 等待秒数为 0。
    timeout.tv_usec = 200000; // 设置 select 最多等待 200 毫秒。
    const int ready = ::select(state.fd + 1, &readSet, nullptr, nullptr, &timeout); // 等待摄像头采集帧就绪。
    if (ready == -1) { // 如果 select 等待失败。
        if (errno != EINTR) { // 如果失败原因不是信号打断。
            sendCameraLine(QStringLiteral("error:") + v4l2ErrorText(QString::fromUtf8("等待摄像头帧")));
        }
        return;
    }
    if (ready == 0) { // 如果等待超时但没有帧。
        ++state.waitCount;
        sendCameraLine(QStringLiteral("message:") + QString::fromUtf8("已打开 %1（%2，%3x%4），正在等待第 %5 次画面输出...").arg(state.devicePath, fourccToString(state.pixelFormat)).arg(state.width).arg(state.height).arg(state.waitCount));
        return;
    }
    v4l2_buffer buffer; // 创建 V4L2 缓冲区描述结构体。
    std::memset(&buffer, 0, sizeof(buffer)); // 清空 V4L2 缓冲区描述结构体。
    buffer.type = V4L2_BUF_TYPE_VIDEO_CAPTURE; // 设置缓冲区类型为视频采集。
    buffer.memory = V4L2_MEMORY_MMAP; // 设置缓冲区内存类型为 mmap。
    if (retryIoctl(state.fd, VIDIOC_DQBUF, &buffer) == -1) { // 如果取出一帧缓冲区失败。
        if (errno != EAGAIN) { // 如果失败原因不是当前没有数据。
            sendCameraLine(QStringLiteral("error:") + v4l2ErrorText(QString::fromUtf8("读取摄像头帧")));
        }
        return;
    }
    if (buffer.index >= static_cast<unsigned int>(state.buffers.size())) { // 如果驱动返回的缓冲区索引超出范围。
        sendCameraLine(QStringLiteral("error:") + QString::fromUtf8("摄像头返回了无效缓冲区索引：%1").arg(buffer.index));
        return;
    }
    state.waitCount = 0; // 成功取到帧后清空连续等待计数。
    const V4l2MappedBuffer &mappedBuffer = state.buffers.at(int(buffer.index)); // 取得对应 mmap 缓冲区。
    saveV4l2Frame(state, mappedBuffer.data, buffer.bytesused); // 保存当前摄像头帧并发送给主进程显示。
    if (retryIoctl(state.fd, VIDIOC_QBUF, &buffer) == -1) { // 如果重新提交缓冲区失败。
        sendCameraLine(QStringLiteral("error:") + v4l2ErrorText(QString::fromUtf8("重新提交摄像头缓冲区")));
    }
}

static int runLinuxV4l2CameraProcess(int argc, char *argv[]) // 定义 Linux V4L2 相机子进程入口函数。
{
    QCoreApplication cameraApp(argc, argv); // 创建非图形 Qt 应用对象。
    V4l2CameraState state; // 创建 V4L2 摄像头运行状态对象。
    QString errorText; // 创建摄像头打开失败原因文本。
    sendCameraLine(QStringLiteral("message:") + QString::fromUtf8("Linux V4L2 相机子进程已启动"));
    const QStringList existingDevices = existingLinuxCameraDevices(); // 枚举当前系统实际存在的 /dev/video* 设备节点。
    const QString deviceText = existingDevices.isEmpty() ? QString::fromUtf8("未发现 /dev/video* 设备节点") : existingDevices.join(QStringLiteral(", "));
    sendCameraLine(QStringLiteral("message:") + QString::fromUtf8("检测到摄像头节点：%1").arg(deviceText));
    if (!openV4l2Camera(state, errorText)) { // 如果 V4L2 摄像头打开失败。
        sendCameraLine(QStringLiteral("error:") + errorText);
        return 2; // 返回 2，表示摄像头打开失败。
    }
    QTimer captureTimer; // 创建 V4L2 定时采集器。
    captureTimer.setInterval(500); // 设置每 500 毫秒采集一帧。
    QObject::connect(&captureTimer, &QTimer::timeout, &cameraApp, [&state]() {
        captureV4l2Frame(state); // 采集并发送一帧摄像头画面。
    });
    QObject::connect(&cameraApp, &QCoreApplication::aboutToQuit, &cameraApp, [&state]() {
        closeV4l2Camera(state); // 关闭 V4L2 摄像头并释放缓冲区。
    });
    sendCameraLine(QStringLiteral("message:") + QString::fromUtf8("已打开摄像头：%1，格式：%2，尺寸：%3x%4").arg(state.devicePath, fourccToString(state.pixelFormat)).arg(state.width).arg(state.height));
    captureTimer.start(); // 启动 V4L2 定时采集。
    QTimer::singleShot(0, &cameraApp, [&state]() {
        captureV4l2Frame(state); // 立即采集一次，避免主界面长时间停在等待文本。
    });
    return cameraApp.exec(); // 进入 V4L2 相机子进程事件循环。
}
#endif // Linux V4L2 相机采集代码结束。

// ========== OpenCV 相机后端 ==========

#if defined(USE_OPENCV_CAMERA) // 如果当前目标板启用了 OpenCV 相机后端。

static void addOpenCvCameraIndex(QVector<int> &indexes, int index) // 定义向 OpenCV 摄像头索引列表里加入索引的辅助函数。
{
    if (!indexes.contains(index)) { // 如果当前索引还没有加入候选列表。
        indexes.append(index); // 把当前摄像头索引加入候选列表。
    }
}

static QVector<int> opencvCameraIndexCandidates() // 定义 OpenCV 摄像头索引候选列表函数。
{
    QVector<int> indexes; // 创建 OpenCV 摄像头索引候选列表。
#if defined(__arm__) || defined(__aarch64__) // 如果当前程序编译给 ARM 开发板运行。
    if (QFile::exists(QStringLiteral("/dev/video1"))) {
        addOpenCvCameraIndex(indexes, 1); // 按 05_opencv_camera 示例优先尝试 video1。
    }
    if (QFile::exists(QStringLiteral("/dev/video2"))) {
        addOpenCvCameraIndex(indexes, 2);
    }
    if (QFile::exists(QStringLiteral("/dev/video0"))) {
        addOpenCvCameraIndex(indexes, 0);
    }
#else // 如果当前程序不是编译给 ARM 开发板运行。
    if (QFile::exists(QStringLiteral("/dev/video0"))) {
        addOpenCvCameraIndex(indexes, 0); // 非 ARM 环境优先尝试 video0。
    }
    if (QFile::exists(QStringLiteral("/dev/video1"))) {
        addOpenCvCameraIndex(indexes, 1);
    }
    if (QFile::exists(QStringLiteral("/dev/video2"))) {
        addOpenCvCameraIndex(indexes, 2);
    }
#endif
    if (QFile::exists(QStringLiteral("/dev/video3"))) {
        addOpenCvCameraIndex(indexes, 3);
    }
    if (indexes.isEmpty()) {
        addOpenCvCameraIndex(indexes, 0); // 仍然保留 video0 作为兜底尝试索引。
    }
    return indexes;
}

static QString opencvCameraIndexesText(const QVector<int> &indexes) // 定义把 OpenCV 摄像头索引列表转成文本的辅助函数。
{
    QStringList parts;
    for (int index : indexes) {
        parts << QString::number(index);
    }
    return parts.join(QStringLiteral(", "));
}

static bool probeOpenCvCameraIndex(int index, QString &errorText) // 定义用独立探测子进程测试 OpenCV 摄像头索引的函数。
{
    QProcess probeProcess; // 创建短命探测子进程对象。
    probeProcess.setProcessChannelMode(QProcess::SeparateChannels);
    probeProcess.setWorkingDirectory(QCoreApplication::applicationDirPath());
    probeProcess.start(QCoreApplication::applicationFilePath(), QStringList() << QStringLiteral("--opencv-probe") << QString::number(index));
    if (!probeProcess.waitForStarted(1000)) {
        errorText = QString::fromUtf8("探测子进程启动失败：%1").arg(probeProcess.errorString());
        return false;
    }
    if (!probeProcess.waitForFinished(3000)) {
        probeProcess.kill();
        probeProcess.waitForFinished(1000);
        errorText = QString::fromUtf8("打开超时，已跳过这个索引");
        return false;
    }
    const QString outputText = QString::fromLocal8Bit(probeProcess.readAllStandardOutput()).trimmed();
    const QString errorOutput = QString::fromLocal8Bit(probeProcess.readAllStandardError()).trimmed();
    if (probeProcess.exitStatus() == QProcess::NormalExit && probeProcess.exitCode() == 0) {
        return true;
    }
    if (!errorOutput.isEmpty()) {
        errorText = errorOutput.right(260);
    } else if (!outputText.isEmpty()) {
        errorText = outputText.right(260);
    } else {
        errorText = QString::fromUtf8("探测子进程退出码：%1").arg(probeProcess.exitCode());
    }
    return false;
}

static bool openOpenCvCameraSafely(cv::VideoCapture &capture, int index, QString &errorText) // 定义安全打开 OpenCV 摄像头的辅助函数。
{
    try { // 开始捕获 OpenCV 打开摄像头时可能抛出的异常。
        capture.open(index); // 使用 OpenCV 按索引打开摄像头。
    } catch (const cv::Exception &exception) {
        errorText = QString::fromUtf8("OpenCV 异常：%1").arg(QString::fromLocal8Bit(exception.what()));
        return false;
    } catch (const std::exception &exception) {
        errorText = QString::fromUtf8("标准异常：%1").arg(QString::fromLocal8Bit(exception.what()));
        return false;
    } catch (...) {
        errorText = QString::fromUtf8("未知异常");
        return false;
    }
    if (capture.isOpened()) {
        return true;
    }
    errorText = QString::fromUtf8("OpenCV 返回打开失败");
    return false;
}

static bool readOpenCvFrameSafely(cv::VideoCapture &capture, cv::Mat &frame, QString &errorText) // 定义安全读取 OpenCV 摄像头帧的辅助函数。
{
    try { // 开始捕获 OpenCV 读取画面时可能抛出的异常。
        if (!capture.read(frame)) {
            errorText = QString::fromUtf8("OpenCV read 返回失败");
            return false;
        }
    } catch (const cv::Exception &exception) {
        errorText = QString::fromUtf8("OpenCV 读取异常：%1").arg(QString::fromLocal8Bit(exception.what()));
        return false;
    } catch (const std::exception &exception) {
        errorText = QString::fromUtf8("读取标准异常：%1").arg(QString::fromLocal8Bit(exception.what()));
        return false;
    } catch (...) {
        errorText = QString::fromUtf8("读取未知异常");
        return false;
    }
    if (frame.empty()) {
        errorText = QString::fromUtf8("OpenCV 返回空帧");
        return false;
    }
    return true;
}

static bool saveOpenCvFrame(const cv::Mat &frame) // 定义保存 OpenCV 摄像头帧并通知主进程的辅助函数。
{
    if (frame.empty()) {
        sendCameraLine(QStringLiteral("message:") + QString::fromUtf8("OpenCV 已打开摄像头，但当前帧为空。"));
        return false;
    }
    if (frame.type() != CV_8UC3) {
        sendCameraLine(QStringLiteral("error:") + QString::fromUtf8("OpenCV 帧格式不是 RGB/BGR 三通道，当前类型：%1").arg(frame.type()));
        return false;
    }
    const QImage image = QImage(frame.data, frame.cols, frame.rows, int(frame.step), QImage::Format_RGB888).rgbSwapped(); // 按示例工程方式把 BGR 帧转换成 Qt RGB 图片。
    if (image.isNull()) {
        sendCameraLine(QStringLiteral("error:") + QString::fromUtf8("OpenCV 画面转换为 QImage 失败。"));
        return false;
    }
    const QString filePath = cameraPhotoSavePath();
    if (!image.save(filePath, "JPG")) {
        sendCameraLine(QStringLiteral("error:") + QString::fromUtf8("保存 OpenCV 摄像头帧失败：") + filePath);
        return false;
    }
    sendCameraLine(QStringLiteral("frame:") + filePath);
    return true;
}

int runOpenCvProbeProcess(int argc, char *argv[]) // 定义 OpenCV 摄像头索引探测子进程入口函数。
{
    QCoreApplication probeApp(argc, argv);
    const QStringList arguments = probeApp.arguments();
    if (arguments.size() < 3) {
        sendCameraLine(QStringLiteral("error:") + QString::fromUtf8("OpenCV 探测缺少摄像头索引参数。"));
        return 11;
    }
    bool ok = false;
    const int index = arguments.at(2).toInt(&ok);
    if (!ok) {
        sendCameraLine(QStringLiteral("error:") + QString::fromUtf8("OpenCV 探测摄像头索引无效。"));
        return 12;
    }
    cv::VideoCapture capture;
    QString openError;
    if (!openOpenCvCameraSafely(capture, index, openError)) {
        sendCameraLine(QStringLiteral("error:") + QString::fromUtf8("OpenCV 探测索引 %1 失败：%2").arg(index).arg(openError));
        return 13;
    }
    capture.release(); // 探测成功后立即释放摄像头设备。
    sendCameraLine(QStringLiteral("message:") + QString::fromUtf8("OpenCV 探测索引 %1 成功。").arg(index));
    return 0;
}

static int runOpenCvCameraProcess(int argc, char *argv[]) // 定义 OpenCV 相机子进程入口函数。
{
    QCoreApplication cameraApp(argc, argv);
    const QVector<int> indexes = opencvCameraIndexCandidates();
    cv::VideoCapture capture;
    int openedIndex = -1;
    sendCameraLine(QStringLiteral("message:") + QString::fromUtf8("OpenCV 相机子进程已启动，使用 05_opencv_camera 示例的打开方式。"));
    sendCameraLine(QStringLiteral("message:") + QString::fromUtf8("OpenCV 候选摄像头索引：%1").arg(opencvCameraIndexesText(indexes)));
    for (int index : indexes) {
        QString openError;
        sendCameraLine(QStringLiteral("message:") + QString::fromUtf8("OpenCV 正在按示例方式打开摄像头索引：%1").arg(index));
        if (!openOpenCvCameraSafely(capture, index, openError)) {
            sendCameraLine(QStringLiteral("message:") + QString::fromUtf8("OpenCV 摄像头索引 %1 打开失败：%2").arg(index).arg(openError));
            if (capture.isOpened()) {
                capture.release();
            }
            continue;
        }
        openedIndex = index;
        break;
    }
    if (openedIndex < 0) {
        sendCameraLine(QStringLiteral("error:") + QString::fromUtf8("OpenCV 没有打开任何摄像头，请确认 /dev/video1 或 /dev/video0 没有被其他程序占用。"));
        return 2;
    }
    QTimer captureTimer;
    int waitCount = 0;
    captureTimer.setInterval(100);
    QObject::connect(&captureTimer, &QTimer::timeout, &cameraApp, [&capture, &waitCount]() {
        cv::Mat frame;
        QString readError;
        if (!readOpenCvFrameSafely(capture, frame, readError)) {
            ++waitCount;
            sendCameraLine(QStringLiteral("message:") + QString::fromUtf8("OpenCV 已打开摄像头，等待第 %1 次画面：%2").arg(waitCount).arg(readError));
            return;
        }
        waitCount = 0;
        saveOpenCvFrame(frame);
    });
    QObject::connect(&cameraApp, &QCoreApplication::aboutToQuit, &cameraApp, [&capture]() {
        if (capture.isOpened()) {
            capture.release();
        }
    });
    sendCameraLine(QStringLiteral("message:") + QString::fromUtf8("OpenCV 已打开摄像头索引：%1").arg(openedIndex));
    captureTimer.start();
    QTimer::singleShot(0, &cameraApp, [&capture, &waitCount]() {
        cv::Mat frame;
        QString readError;
        if (!readOpenCvFrameSafely(capture, frame, readError)) {
            ++waitCount;
            sendCameraLine(QStringLiteral("message:") + QString::fromUtf8("OpenCV 摄像头已打开，正在等待第一帧画面：%1").arg(readError));
            return;
        }
        waitCount = 0;
        saveOpenCvFrame(frame);
    });
    return cameraApp.exec();
}
#endif // OpenCV 相机后端代码结束。

// ========== Qt Multimedia 相机后端 ==========

#if QT_VERSION >= QT_VERSION_CHECK(6, 0, 0) // 如果当前使用 Qt 6。
static int preferredCameraIndex(const QList<QCameraDevice> &devices) // 定义 Qt 6 相机设备优先选择函数。
{
    int selectedIndex = 0; // 默认选择第一个摄像头设备。
#if defined(Q_OS_LINUX) // 如果当前运行在 Linux 或 i.MX6ULL。
    for (int index = 0; index < devices.size(); ++index) {
        const QString deviceId = QString::fromUtf8(devices.at(index).id());
        const QString description = devices.at(index).description();
        if (deviceId.contains(QStringLiteral("video1")) || description.contains(QStringLiteral("video1"), Qt::CaseInsensitive) || description.contains(QStringLiteral("ov5640"), Qt::CaseInsensitive)) {
            selectedIndex = index;
            break;
        }
    }
#else
    Q_UNUSED(devices);
#endif
    return selectedIndex;
}
#else // 如果当前使用 Qt 5。
static int preferredCameraIndex(const QList<QCameraInfo> &devices) // 定义 Qt 5 相机设备优先选择函数。
{
    int selectedIndex = 0;
#if defined(Q_OS_LINUX)
    for (int index = 0; index < devices.size(); ++index) {
        const QString deviceName = devices.at(index).deviceName();
        const QString description = devices.at(index).description();
        if (deviceName.contains(QStringLiteral("video1")) || description.contains(QStringLiteral("video1"), Qt::CaseInsensitive) || description.contains(QStringLiteral("ov5640"), Qt::CaseInsensitive)) {
            selectedIndex = index;
            break;
        }
    }
#else
    Q_UNUSED(devices);
#endif
    return selectedIndex;
}
#endif // Qt 版本判断结束。

int runCameraProcess(int argc, char *argv[]) // 定义后台相机采集子进程的实际功能函数。
{
#if defined(USE_OPENCV_CAMERA) // 如果当前是带 OpenCV 的 i.MX6ULL 目标板。
    return runOpenCvCameraProcess(argc, argv); // 优先使用和 05_opencv_camera 示例一致的 OpenCV 摄像头采集方式。
#elif defined(Q_OS_LINUX) // 如果当前运行在 Linux 但没有启用 OpenCV。
    return runLinuxV4l2CameraProcess(argc, argv); // 使用 V4L2 直接打开 /dev/video*。
#else // 如果当前不是 Linux 平台。
    QCoreApplication cameraApp(argc, argv); // 创建非图形 Qt 应用对象。
    QTimer captureTimer; // 创建定时器。
    captureTimer.setInterval(1000);
    sendCameraLine(QStringLiteral("message:") + QString::fromUtf8("相机采集子进程已启动"));
#if QT_VERSION >= QT_VERSION_CHECK(6, 0, 0) // 如果当前使用 Qt 6。
    const QList<QCameraDevice> devices = QMediaDevices::videoInputs(); // 枚举 Qt 6 能识别到的摄像头设备。
    if (devices.isEmpty()) {
        sendCameraLine(QStringLiteral("error:") + QString::fromUtf8("无摄像头设备，请检查 /dev/video* 和 Qt 多媒体后端。"));
        return 2;
    }
    const int cameraIndex = preferredCameraIndex(devices);
    QCamera camera(devices.at(cameraIndex));
    QMediaCaptureSession captureSession;
    QImageCapture imageCapture;
    captureSession.setCamera(&camera);
    captureSession.setImageCapture(&imageCapture);
    QObject::connect(&imageCapture, &QImageCapture::imageSaved, &cameraApp, [](int id, const QString &fileName) {
        Q_UNUSED(id);
        sendCameraLine(QStringLiteral("frame:") + fileName);
    });
    QObject::connect(&imageCapture, &QImageCapture::errorOccurred, &cameraApp, [](int id, QImageCapture::Error error, const QString &errorString) {
        Q_UNUSED(id);
        Q_UNUSED(error);
        sendCameraLine(QStringLiteral("error:") + QString::fromUtf8("拍照失败：") + errorString);
    });
    QObject::connect(&camera, &QCamera::errorOccurred, &cameraApp, [](QCamera::Error error, const QString &errorString) {
        Q_UNUSED(error);
        sendCameraLine(QStringLiteral("error:") + QString::fromUtf8("摄像头错误：") + errorString);
    });
    QObject::connect(&captureTimer, &QTimer::timeout, &cameraApp, [&imageCapture]() {
        if (!imageCapture.isReadyForCapture()) {
            sendCameraLine(QStringLiteral("message:") + QString::fromUtf8("正在等待摄像头准备画面..."));
            return;
        }
        imageCapture.captureToFile(cameraPhotoSavePath());
    });
    QObject::connect(&cameraApp, &QCoreApplication::aboutToQuit, &camera, &QCamera::stop);
    sendCameraLine(QStringLiteral("message:") + QString::fromUtf8("正在打开摄像头：") + devices.at(cameraIndex).description());
    camera.start();
    QTimer::singleShot(1500, &captureTimer, QOverload<>::of(&QTimer::start));
#else // 如果当前使用 Qt 5。
    const QList<QCameraInfo> devices = QCameraInfo::availableCameras(); // 枚举 Qt 5 能识别到的摄像头设备。
    if (devices.isEmpty()) {
        sendCameraLine(QStringLiteral("error:") + QString::fromUtf8("无摄像头设备，请检查 /dev/video* 和 Qt 多媒体后端。"));
        return 2;
    }
    const int cameraIndex = preferredCameraIndex(devices);
    const QCameraInfo cameraInfo = devices.at(cameraIndex);
    QCamera camera(cameraInfo);
    QCameraImageCapture imageCapture(&camera);
    const QList<QCameraViewfinderSettings> supportedSettings = camera.supportedViewfinderSettings();
    QCameraViewfinderSettings selectedSettings;
    for (const QCameraViewfinderSettings &setting : supportedSettings) {
        if (setting.resolution().width() == 640 && setting.resolution().height() == 480) {
            selectedSettings = setting;
            break;
        }
    }
    if (!selectedSettings.resolution().isValid() && !supportedSettings.isEmpty()) {
        selectedSettings = supportedSettings.first();
    }
    if (!selectedSettings.resolution().isValid()) {
        selectedSettings.setResolution(640, 480);
        selectedSettings.setMinimumFrameRate(15.0);
        selectedSettings.setMaximumFrameRate(30.0);
    }
    camera.setViewfinderSettings(selectedSettings);
    if (camera.isCaptureModeSupported(QCamera::CaptureStillImage)) {
        camera.setCaptureMode(QCamera::CaptureStillImage);
    }
    QObject::connect(&imageCapture, &QCameraImageCapture::imageSaved, &cameraApp, [](int id, const QString &fileName) {
        Q_UNUSED(id);
        sendCameraLine(QStringLiteral("frame:") + fileName);
    });
    QObject::connect(&imageCapture, QOverload<int, QCameraImageCapture::Error, const QString &>::of(&QCameraImageCapture::error), &cameraApp, [](int id, QCameraImageCapture::Error error, const QString &errorString) {
        Q_UNUSED(id);
        Q_UNUSED(error);
        sendCameraLine(QStringLiteral("error:") + QString::fromUtf8("拍照失败：") + errorString);
    });
    QObject::connect(&camera, &QCamera::statusChanged, &cameraApp, [cameraInfo](QCamera::Status status) {
        sendCameraLine(QStringLiteral("message:") + QString::fromUtf8("设备：%1（%2） 状态码：%3").arg(cameraInfo.description(), cameraInfo.deviceName()).arg(int(status)));
    });
    QObject::connect(&camera, QOverload<QCamera::Error>::of(&QCamera::error), &cameraApp, [&camera](QCamera::Error error) {
        Q_UNUSED(error);
        sendCameraLine(QStringLiteral("error:") + QString::fromUtf8("摄像头错误：") + camera.errorString());
    });
    QObject::connect(&captureTimer, &QTimer::timeout, &cameraApp, [&imageCapture]() {
        if (!imageCapture.isReadyForCapture()) {
            sendCameraLine(QStringLiteral("message:") + QString::fromUtf8("正在等待摄像头准备画面..."));
            return;
        }
        imageCapture.capture(cameraPhotoSavePath());
    });
    QObject::connect(&cameraApp, &QCoreApplication::aboutToQuit, &camera, &QCamera::stop);
    sendCameraLine(QStringLiteral("message:") + QString::fromUtf8("正在打开摄像头：%1（%2）").arg(cameraInfo.description(), cameraInfo.deviceName()));
    camera.start();
    QTimer::singleShot(1500, &captureTimer, QOverload<>::of(&QTimer::start));
#endif // Qt 版本判断结束。
    return cameraApp.exec(); // 进入后台相机采集子进程事件循环。
#endif // 非 Linux Qt Multimedia 相机采集逻辑结束。
}
