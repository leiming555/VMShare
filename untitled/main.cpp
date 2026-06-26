#include "mainwindow.h" // 引入主窗口类的声明。
#include <QApplication> // 引入 Qt 图形应用程序类。
#include <QByteArray> // 引入字节数组类，用来保存文件块和通信数据。
#include <QCoreApplication> // 引入 Qt 非图形应用程序类，工作子进程会使用它。
#include <QDateTime> // 引入日期时间类，用来给照片文件名添加时间戳。
#include <QDir> // 引入目录类，用来创建照片保存目录。
#include <QFile> // 引入文件类，子进程用它读取文本文件。
#include <QHBoxLayout> // 引入水平布局类，用来排列相机子进程按钮。
#include <QImage> // 引入图片类，用来在 Linux V4L2 子进程里保存摄像头画面。
#include <QLabel> // 引入文本标签类，用来显示相机子进程状态。
#include <QList> // 引入列表类，用来保存 Qt 枚举到的摄像头设备。
#include <QLocalSocket> // 引入本地套接字类，用来让子进程连接主进程。
#include <QProcess> // 引入进程管理类，用来给 OpenCV 摄像头索引做超时探测。
#include <QPushButton> // 引入按钮控件类，用来做相机子进程拍照和关闭按钮。
#include <QStandardPaths> // 引入标准路径类，用来获取系统图片保存目录。
#include <QString> // 引入 Qt 字符串类。
#include <QStringList> // 引入 Qt 字符串列表类，用来读取程序参数。
#include <QTimer> // 引入定时器类，用来让相机子进程定时采集画面。
#include <QVBoxLayout> // 引入垂直布局类，用来排列相机子进程界面。
#include <QVector> // 引入动态数组类，用来保存多个 Linux V4L2 采集缓冲区。
#include <QWidget> // 引入基础窗口控件类，用来创建相机子进程窗口。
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
#include <QCamera> // 引入 Qt 6 摄像头类，用来在相机子进程中打开摄像头。
#include <QCameraDevice> // 引入 Qt 6 摄像头设备类，用来选择具体摄像头。
#include <QImageCapture> // 引入 Qt 6 拍照类，用来保存照片。
#include <QMediaCaptureSession> // 引入 Qt 6 多媒体采集会话类，用来连接摄像头、预览和拍照。
#include <QMediaDevices> // 引入 Qt 6 多媒体设备枚举类，用来查找摄像头。
#include <QVideoWidget> // 引入 Qt 6 视频控件类，用来显示摄像头预览。
#else // 如果当前使用 Qt 5。
#include <QCamera> // 引入 Qt 5 摄像头类，用来在相机子进程中打开摄像头。
#include <QCameraImageCapture> // 引入 Qt 5 拍照类，用来保存照片。
#include <QCameraInfo> // 引入 Qt 5 摄像头信息类，用来枚举摄像头。
#include <QCameraViewfinder> // 引入 Qt 5 摄像头取景器控件，用来显示预览。
#include <QCameraViewfinderSettings> // 引入 Qt 5 取景器设置类，用来指定常见预览分辨率。
#endif // Qt 版本判断结束。
#if defined(USE_OPENCV_CAMERA) // 如果当前目标板启用了 OpenCV 相机后端。
#include "opencv2/core/core.hpp" // 引入 OpenCV 核心数据结构，用来保存摄像头帧。
#include "opencv2/highgui/highgui.hpp" // 引入 OpenCV 摄像头和图片接口，复用示例工程的打开方式。
#endif // OpenCV 相机后端头文件引入结束。

static bool sendWorkerLine(QLocalSocket &socket, const QString &line) // 定义子进程向主进程发送一行消息的辅助函数。
{ // sendWorkerLine 函数体开始。
    const QByteArray data = (line + '\n').toUtf8(); // 把消息加上换行符，并转换成 UTF-8 字节。
    if (socket.write(data) != data.size()) { // 如果写入套接字的数据长度不完整。
        return false; // 返回 false，表示发送失败。
    } // 写入失败判断结束。
    if (!socket.flush()) { // 如果刷新套接字失败。
        return false; // 返回 false，表示发送失败。
    } // 刷新失败判断结束。
    if (socket.bytesToWrite() > 0 && !socket.waitForBytesWritten(1000)) { // 如果还有数据没写出，就最多等待 1 秒。
        return false; // 等待后仍然没有写出，就返回 false。
    } // 等待数据写出判断结束。
    return socket.state() == QLocalSocket::ConnectedState; // 返回套接字是否仍然保持连接。
} // sendWorkerLine 函数体结束。

static void countTextBlock(const QString &text, quint64 &lineCount, quint64 &wordCount, quint64 &charCount, bool &inWord, bool &lastWasNewline) // 定义统计一块文本的辅助函数。
{ // countTextBlock 函数体开始。
    charCount += quint64(text.size()); // 把当前文本块的字符数量累加到总字符数。
    for (const QChar ch : text) { // 遍历当前文本块中的每一个字符。
        if (ch == QChar('\n')) { // 如果当前字符是换行符。
            ++lineCount; // 行数加一。
            lastWasNewline = true; // 记录最后看到的是换行符。
        } else { // 如果当前字符不是换行符。
            lastWasNewline = false; // 记录最后看到的不是换行符。
        } // 换行符判断结束。
        if (ch.isSpace()) { // 如果当前字符是空白字符。
            inWord = false; // 记录当前不在单词内部。
        } else if (!inWord) { // 如果当前字符不是空白，并且之前不在单词内部。
            ++wordCount; // 单词数加一。
            inWord = true; // 记录当前已经进入单词内部。
        } // 单词边界判断结束。
    } // 当前文本块字符遍历结束。
} // countTextBlock 函数体结束。

static QString cameraPhotoSavePath() // 定义相机子进程生成照片保存路径的辅助函数。
{ // cameraPhotoSavePath 函数体开始。
    QString dirPath = QDir::tempPath() + QStringLiteral("/untitled-camera"); // 使用临时目录保存连续采集帧，避免图片目录权限问题。
    if (dirPath.isEmpty()) { // 如果临时目录路径异常为空。
        dirPath = QDir::currentPath(); // 使用当前工作目录作为兜底保存目录。
    } // 图片目录为空判断结束。
    QDir dir(dirPath); // 创建图片保存目录对象。
    if (!dir.exists()) { // 如果图片保存目录不存在。
        dir.mkpath(QStringLiteral(".")); // 创建图片保存目录。
    } // 图片保存目录存在判断结束。
    const QString fileName = QDateTime::currentDateTime().toString(QStringLiteral("yyyyMMdd_hhmmss_zzz")); // 用当前时间和毫秒生成照片文件名，避免连续帧覆盖同一个文件。
    return dir.filePath(QStringLiteral("photo_%1.jpg").arg(fileName)); // 返回完整照片保存路径。
} // cameraPhotoSavePath 函数体结束。

static bool sendCameraLine(const QString &line) // 定义相机子进程向主进程发送一行文本消息的辅助函数。
{ // sendCameraLine 函数体开始。
    const QByteArray data = (line + '\n').toLocal8Bit(); // 把消息加上换行符并转成本地编码字节。
    const size_t written = std::fwrite(data.constData(), 1, size_t(data.size()), stdout); // 把消息写到标准输出，主进程会读取它。
    std::fflush(stdout); // 立即刷新标准输出，避免消息停留在缓冲区。
    return written == size_t(data.size()); // 返回是否完整写出了整行消息。
} // sendCameraLine 函数体结束。

#if defined(Q_OS_LINUX) // 如果当前编译目标是 Linux，就启用直接 V4L2 相机采集。
struct V4l2MappedBuffer // 定义单个 Linux V4L2 mmap 缓冲区结构体。
{ // V4L2 mmap 缓冲区结构体开始。
    uchar *data = nullptr; // 保存当前 mmap 缓冲区在子进程里的内存地址。
    size_t length = 0; // 保存当前 mmap 缓冲区的字节长度。
}; // V4L2 mmap 缓冲区结构体结束。

struct V4l2CameraState // 定义 Linux V4L2 摄像头运行状态结构体。
{ // V4L2 摄像头运行状态结构体开始。
    int fd = -1; // 保存 /dev/video* 设备文件描述符。
    QVector<V4l2MappedBuffer> buffers; // 保存已经 mmap 映射出来的多个摄像头缓冲区。
    QString devicePath; // 保存当前实际打开的摄像头设备路径。
    int width = 0; // 保存当前摄像头输出宽度。
    int height = 0; // 保存当前摄像头输出高度。
    int bytesPerLine = 0; // 保存当前摄像头每行图像字节数。
    quint32 pixelFormat = 0; // 保存当前摄像头像素格式。
    int waitCount = 0; // 保存连续等待帧就绪的次数，方便把卡住位置显示到主界面。
}; // V4L2 摄像头运行状态结构体结束。

static volatile sig_atomic_t cameraOpenTimedOut = 0; // 保存打开摄像头节点是否已经被超时信号打断。

static void handleCameraOpenAlarm(int signalNumber) // 定义打开摄像头节点超时时的信号处理函数。
{ // handleCameraOpenAlarm 函数体开始。
    Q_UNUSED(signalNumber); // 标记信号编号当前不需要使用，避免编译警告。
    cameraOpenTimedOut = 1; // 标记当前打开摄像头节点已经超时。
} // handleCameraOpenAlarm 函数体结束。

static int retryIoctl(int fd, unsigned long request, void *arg) // 定义自动重试的 ioctl 辅助函数。
{ // retryIoctl 函数体开始。
    int result = -1; // 保存 ioctl 调用结果。
    do { // 开始执行 ioctl，并在被信号打断时重试。
        result = ::ioctl(fd, request, arg); // 调用 Linux ioctl 配置或读取摄像头。
    } while (result == -1 && errno == EINTR); // 如果 ioctl 被信号打断，就重新执行一次。
    return result; // 返回最终 ioctl 调用结果。
} // retryIoctl 函数体结束。

static QString v4l2ErrorText(const QString &action) // 定义生成 V4L2 错误提示文本的辅助函数。
{ // v4l2ErrorText 函数体开始。
    return action + QString::fromUtf8("失败：") + QString::fromLocal8Bit(::strerror(errno)); // 返回带系统错误原因的中文提示。
} // v4l2ErrorText 函数体结束。

static int openCameraDeviceWithTimeout(const QString &path, QString &errorText) // 定义带超时保护的摄像头节点打开函数。
{ // openCameraDeviceWithTimeout 函数体开始。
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
        ::alarm(2); // 设置 2 秒打开超时，避免坏节点让相机子进程一直卡住。
    } // SIGALRM 超时设置结束。
    const int fd = ::open(localPath.constData(), O_RDWR | O_NONBLOCK, 0); // 打开当前摄像头设备节点。
    const int savedErrno = errno; // 立即保存 open 返回后的 errno，避免后续系统调用覆盖。
    if (alarmReady) { // 如果之前安装过 SIGALRM 处理函数。
        ::alarm(0); // 取消尚未触发的打开超时定时器。
        ::sigaction(SIGALRM, &oldAction, nullptr); // 恢复进入函数前的 SIGALRM 处理函数。
    } // SIGALRM 处理恢复结束。
    if (fd == -1) { // 如果摄像头节点打开失败。
        if (cameraOpenTimedOut != 0 || savedErrno == EINTR) { // 如果失败原因是超时信号打断。
            errorText = QString::fromUtf8("打开超时，可能不是实际摄像头采集节点"); // 生成打开超时提示。
        } else { // 如果失败原因不是超时。
            errorText = QString::fromLocal8Bit(::strerror(savedErrno)); // 生成系统返回的打开失败原因。
        } // 打开失败原因判断结束。
    } // 摄像头节点打开失败判断结束。
    errno = savedErrno; // 恢复 open 对应的 errno，方便调用者继续判断。
    return fd; // 返回打开得到的文件描述符，失败时返回 -1。
} // openCameraDeviceWithTimeout 函数体结束。

static QString fourccToString(quint32 format) // 定义把 V4L2 四字符格式转成文本的辅助函数。
{ // fourccToString 函数体开始。
    char text[5]; // 创建四字符格式文本缓冲区。
    text[0] = char(format & 0xff); // 取出 FOURCC 第 1 个字符。
    text[1] = char((format >> 8) & 0xff); // 取出 FOURCC 第 2 个字符。
    text[2] = char((format >> 16) & 0xff); // 取出 FOURCC 第 3 个字符。
    text[3] = char((format >> 24) & 0xff); // 取出 FOURCC 第 4 个字符。
    text[4] = '\0'; // 给 C 字符串添加结束符。
    return QString::fromLatin1(text); // 返回 Qt 字符串形式的 FOURCC 文本。
} // fourccToString 函数体结束。

static int clampColor(int value) // 定义颜色分量限制函数。
{ // clampColor 函数体开始。
    if (value < 0) { // 如果颜色值小于 0。
        return 0; // 返回最小颜色值 0。
    } // 颜色下限判断结束。
    if (value > 255) { // 如果颜色值大于 255。
        return 255; // 返回最大颜色值 255。
    } // 颜色上限判断结束。
    return value; // 返回合法范围内的颜色值。
} // clampColor 函数体结束。

static void writeYuvPixel(uchar *line, int x, int yValue, int uValue, int vValue) // 定义把一个 YUV 像素写成 RGB 像素的辅助函数。
{ // writeYuvPixel 函数体开始。
    const int c = yValue - 16; // 计算 YUV 转 RGB 使用的亮度分量。
    const int d = uValue - 128; // 计算 YUV 转 RGB 使用的蓝色色差分量。
    const int e = vValue - 128; // 计算 YUV 转 RGB 使用的红色色差分量。
    line[x * 3 + 0] = uchar(clampColor((298 * c + 409 * e + 128) >> 8)); // 写入 RGB 像素的红色分量。
    line[x * 3 + 1] = uchar(clampColor((298 * c - 100 * d - 208 * e + 128) >> 8)); // 写入 RGB 像素的绿色分量。
    line[x * 3 + 2] = uchar(clampColor((298 * c + 516 * d + 128) >> 8)); // 写入 RGB 像素的蓝色分量。
} // writeYuvPixel 函数体结束。

static QImage yuyvToImage(const uchar *data, int width, int height, int bytesPerLine) // 定义把 YUYV 摄像头帧转换为 QImage 的辅助函数。
{ // yuyvToImage 函数体开始。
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
        } // 当前行 YUYV 像素处理结束。
    } // YUYV 图像行遍历结束。
    return image; // 返回转换后的 RGB 图片。
} // yuyvToImage 函数体结束。

static QImage uyvyToImage(const uchar *data, int width, int height, int bytesPerLine) // 定义把 UYVY 摄像头帧转换为 QImage 的辅助函数。
{ // uyvyToImage 函数体开始。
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
        } // 当前行 UYVY 像素处理结束。
    } // UYVY 图像行遍历结束。
    return image; // 返回转换后的 RGB 图片。
} // uyvyToImage 函数体结束。

static bool saveV4l2Frame(const V4l2CameraState &state, const uchar *frameData, unsigned int bytesUsed) // 定义保存一帧 V4L2 画面的辅助函数。
{ // saveV4l2Frame 函数体开始。
    const QString filePath = cameraPhotoSavePath(); // 生成当前帧要保存的图片路径。
    if (state.pixelFormat == V4L2_PIX_FMT_MJPEG) { // 如果当前摄像头输出 MJPEG 数据。
        QFile file(filePath); // 创建 MJPEG 图片文件对象。
        if (!file.open(QIODevice::WriteOnly | QIODevice::Truncate)) { // 如果图片文件无法写入。
            sendCameraLine(QStringLiteral("error:") + QString::fromUtf8("保存 MJPEG 帧失败：") + file.errorString()); // 把保存失败原因发送给主进程。
            return false; // 返回失败。
        } // MJPEG 图片文件打开判断结束。
        if (file.write(reinterpret_cast<const char *>(frameData), qint64(bytesUsed)) != qint64(bytesUsed)) { // 如果 MJPEG 数据没有完整写入文件。
            sendCameraLine(QStringLiteral("error:") + QString::fromUtf8("写入 MJPEG 帧失败：") + file.errorString()); // 把写入失败原因发送给主进程。
            return false; // 返回失败。
        } // MJPEG 数据写入判断结束。
        sendCameraLine(QStringLiteral("frame:") + filePath); // 把保存好的 MJPEG 图片路径发送给主进程。
        return true; // 返回保存成功。
    } // MJPEG 保存逻辑结束。
    QImage image; // 创建用于保存的图片对象。
    if (state.pixelFormat == V4L2_PIX_FMT_YUYV) { // 如果当前摄像头输出 YUYV 数据。
        image = yuyvToImage(frameData, state.width, state.height, state.bytesPerLine); // 把 YUYV 数据转换成 RGB 图片。
    } else if (state.pixelFormat == V4L2_PIX_FMT_UYVY) { // 如果当前摄像头输出 UYVY 数据。
        image = uyvyToImage(frameData, state.width, state.height, state.bytesPerLine); // 把 UYVY 数据转换成 RGB 图片。
    } else if (state.pixelFormat == V4L2_PIX_FMT_RGB24) { // 如果当前摄像头输出 RGB24 数据。
        image = QImage(frameData, state.width, state.height, state.bytesPerLine, QImage::Format_RGB888).copy(); // 复制 RGB24 数据生成独立图片。
    } else { // 如果当前像素格式不是本程序支持的格式。
        sendCameraLine(QStringLiteral("error:") + QString::fromUtf8("摄像头格式不支持：") + fourccToString(state.pixelFormat)); // 把不支持的格式发给主进程。
        return false; // 返回失败。
    } // 像素格式处理结束。
    if (image.isNull()) { // 如果图片对象为空。
        sendCameraLine(QStringLiteral("error:") + QString::fromUtf8("摄像头帧转换失败。")); // 把转换失败发送给主进程。
        return false; // 返回失败。
    } // 图片有效性判断结束。
    if (!image.save(filePath, "JPG")) { // 如果图片保存为 JPG 失败。
        sendCameraLine(QStringLiteral("error:") + QString::fromUtf8("保存摄像头帧失败：") + filePath); // 把保存失败路径发送给主进程。
        return false; // 返回失败。
    } // 图片保存判断结束。
    sendCameraLine(QStringLiteral("frame:") + filePath); // 把保存好的图片路径发送给主进程。
    return true; // 返回保存成功。
} // saveV4l2Frame 函数体结束。

static void closeV4l2Camera(V4l2CameraState &state) // 定义关闭 V4L2 摄像头的辅助函数。
{ // closeV4l2Camera 函数体开始。
    if (state.fd != -1) { // 如果摄像头设备已经打开。
        int type = V4L2_BUF_TYPE_VIDEO_CAPTURE; // 准备停止视频采集流的类型参数。
        retryIoctl(state.fd, VIDIOC_STREAMOFF, &type); // 请求摄像头停止采集流。
    } // 摄像头设备打开判断结束。
    for (V4l2MappedBuffer &mappedBuffer : state.buffers) { // 遍历所有已经映射的 V4L2 缓冲区。
        if (mappedBuffer.data != nullptr) { // 如果当前缓冲区已经成功映射。
            ::munmap(mappedBuffer.data, mappedBuffer.length); // 解除当前摄像头缓冲区映射。
            mappedBuffer.data = nullptr; // 清空当前缓冲区地址。
            mappedBuffer.length = 0; // 清空当前缓冲区长度。
        } // 当前缓冲区映射状态判断结束。
    } // V4L2 缓冲区解除映射遍历结束。
    state.buffers.clear(); // 清空缓冲区列表，避免下次打开摄像头时复用旧地址。
    if (state.fd != -1) { // 如果摄像头文件描述符有效。
        ::close(state.fd); // 关闭摄像头设备文件。
        state.fd = -1; // 把摄像头文件描述符重置为无效值。
    } // 摄像头文件描述符判断结束。
} // closeV4l2Camera 函数体结束。

static bool configureV4l2Camera(V4l2CameraState &state, QString &errorText) // 定义配置 V4L2 摄像头格式和缓冲区的辅助函数。
{ // configureV4l2Camera 函数体开始。
    const quint32 pixelFormats[] = {V4L2_PIX_FMT_YUYV, V4L2_PIX_FMT_UYVY, V4L2_PIX_FMT_MJPEG, V4L2_PIX_FMT_RGB24}; // 准备优先尝试的摄像头像素格式。
    const int sizes[2][2] = {{640, 480}, {320, 240}}; // 准备优先尝试的摄像头分辨率。
    bool formatReady = false; // 记录是否已经成功设置支持的摄像头格式。
    sendCameraLine(QStringLiteral("message:") + QString::fromUtf8("正在配置摄像头：%1").arg(state.devicePath)); // 通知主进程已经进入摄像头格式配置步骤。
    for (int sizeIndex = 0; sizeIndex < 2 && !formatReady; ++sizeIndex) { // 遍历候选分辨率。
        for (int formatIndex = 0; formatIndex < 4 && !formatReady; ++formatIndex) { // 遍历候选像素格式。
            v4l2_format format; // 创建 V4L2 格式结构体。
            std::memset(&format, 0, sizeof(format)); // 清空 V4L2 格式结构体。
            format.type = V4L2_BUF_TYPE_VIDEO_CAPTURE; // 设置格式类型为视频采集。
            format.fmt.pix.width = sizes[sizeIndex][0]; // 设置请求的图像宽度。
            format.fmt.pix.height = sizes[sizeIndex][1]; // 设置请求的图像高度。
            format.fmt.pix.pixelformat = pixelFormats[formatIndex]; // 设置请求的像素格式。
            format.fmt.pix.field = V4L2_FIELD_ANY; // 让驱动自动选择场格式。
            sendCameraLine(QStringLiteral("message:") + QString::fromUtf8("正在尝试格式：%1 %2x%3").arg(fourccToString(pixelFormats[formatIndex])).arg(sizes[sizeIndex][0]).arg(sizes[sizeIndex][1])); // 通知主进程当前正在尝试的 V4L2 格式。
            if (retryIoctl(state.fd, VIDIOC_S_FMT, &format) == -1) { // 如果当前格式设置失败。
                continue; // 尝试下一个候选格式。
            } // 当前格式设置结果判断结束。
            if (format.fmt.pix.pixelformat == V4L2_PIX_FMT_YUYV || format.fmt.pix.pixelformat == V4L2_PIX_FMT_UYVY || format.fmt.pix.pixelformat == V4L2_PIX_FMT_MJPEG || format.fmt.pix.pixelformat == V4L2_PIX_FMT_RGB24) { // 如果驱动最终给出的格式可处理。
                state.width = int(format.fmt.pix.width); // 保存驱动实际采用的图像宽度。
                state.height = int(format.fmt.pix.height); // 保存驱动实际采用的图像高度。
                state.pixelFormat = format.fmt.pix.pixelformat; // 保存驱动实际采用的像素格式。
                state.bytesPerLine = int(format.fmt.pix.bytesperline); // 保存驱动实际采用的每行字节数。
                if (state.bytesPerLine <= 0 && state.pixelFormat == V4L2_PIX_FMT_RGB24) { // 如果 RGB24 没有返回每行字节数。
                    state.bytesPerLine = state.width * 3; // 使用 RGB24 默认每行字节数。
                } // RGB24 每行字节数兜底结束。
                if (state.bytesPerLine <= 0) { // 如果其他格式没有返回每行字节数。
                    state.bytesPerLine = state.width * 2; // 使用 YUYV 常见每行字节数兜底。
                } // 其他格式每行字节数兜底结束。
                formatReady = true; // 标记摄像头格式已经准备好。
                sendCameraLine(QStringLiteral("message:") + QString::fromUtf8("格式设置成功：%1 %2x%3").arg(fourccToString(state.pixelFormat)).arg(state.width).arg(state.height)); // 通知主进程摄像头格式已经设置成功。
            } // 可处理格式判断结束。
        } // 候选像素格式遍历结束。
    } // 候选分辨率遍历结束。
    if (!formatReady) { // 如果没有找到可处理格式。
        errorText = QString::fromUtf8("无法设置 YUYV/UYVY/MJPEG/RGB24 摄像头格式。"); // 设置格式失败提示。
        return false; // 返回配置失败。
    } // 摄像头格式准备判断结束。
    v4l2_requestbuffers request; // 创建 V4L2 缓冲区申请结构体。
    std::memset(&request, 0, sizeof(request)); // 清空 V4L2 缓冲区申请结构体。
    request.count = 4; // 请求四个 mmap 采集缓冲区，这是 V4L2 连续采集的常用做法。
    request.type = V4L2_BUF_TYPE_VIDEO_CAPTURE; // 设置缓冲区类型为视频采集。
    request.memory = V4L2_MEMORY_MMAP; // 设置缓冲区内存类型为 mmap。
    sendCameraLine(QStringLiteral("message:") + QString::fromUtf8("正在申请摄像头 mmap 缓冲区...")); // 通知主进程已经进入缓冲区申请步骤。
    if (retryIoctl(state.fd, VIDIOC_REQBUFS, &request) == -1) { // 如果申请摄像头缓冲区失败。
        errorText = v4l2ErrorText(QString::fromUtf8("申请摄像头缓冲区")); // 保存缓冲区申请失败原因。
        return false; // 返回配置失败。
    } // 摄像头缓冲区申请判断结束。
    if (request.count < 1) { // 如果驱动没有分配任何缓冲区。
        errorText = QString::fromUtf8("摄像头驱动没有分配采集缓冲区。"); // 保存无缓冲区错误。
        return false; // 返回配置失败。
    } // 摄像头缓冲区数量判断结束。
    sendCameraLine(QStringLiteral("message:") + QString::fromUtf8("摄像头驱动分配了 %1 个缓冲区。").arg(request.count)); // 通知主进程驱动实际分配到的缓冲区数量。
    state.buffers.clear(); // 清空旧缓冲区列表，准备保存本次申请到的新缓冲区。
    for (unsigned int index = 0; index < request.count; ++index) { // 遍历驱动实际分配的每一个缓冲区。
        v4l2_buffer buffer; // 创建 V4L2 缓冲区描述结构体。
        std::memset(&buffer, 0, sizeof(buffer)); // 清空 V4L2 缓冲区描述结构体。
        buffer.type = V4L2_BUF_TYPE_VIDEO_CAPTURE; // 设置缓冲区类型为视频采集。
        buffer.memory = V4L2_MEMORY_MMAP; // 设置缓冲区内存类型为 mmap。
        buffer.index = index; // 设置当前要查询的缓冲区索引。
        if (retryIoctl(state.fd, VIDIOC_QUERYBUF, &buffer) == -1) { // 如果查询当前缓冲区信息失败。
            errorText = v4l2ErrorText(QString::fromUtf8("查询摄像头缓冲区")); // 保存缓冲区查询失败原因。
            return false; // 返回配置失败。
        } // 当前摄像头缓冲区查询判断结束。
        void *mappedAddress = ::mmap(nullptr, buffer.length, PROT_READ | PROT_WRITE, MAP_SHARED, state.fd, buffer.m.offset); // 把当前摄像头缓冲区映射到子进程地址空间。
        if (mappedAddress == MAP_FAILED) { // 如果当前缓冲区映射失败。
            errorText = v4l2ErrorText(QString::fromUtf8("映射摄像头缓冲区")); // 保存缓冲区映射失败原因。
            return false; // 返回配置失败。
        } // 当前摄像头缓冲区映射判断结束。
        V4l2MappedBuffer mappedBuffer; // 创建当前缓冲区记录对象。
        mappedBuffer.data = static_cast<uchar *>(mappedAddress); // 保存当前缓冲区映射地址。
        mappedBuffer.length = buffer.length; // 保存当前缓冲区映射长度。
        state.buffers.append(mappedBuffer); // 把当前缓冲区加入 V4L2 缓冲区列表。
    } // V4L2 缓冲区映射遍历结束。
    sendCameraLine(QStringLiteral("message:") + QString::fromUtf8("摄像头缓冲区映射完成，正在提交采集队列...")); // 通知主进程 mmap 映射已经完成。
    for (int index = 0; index < state.buffers.size(); ++index) { // 遍历所有已经映射的 V4L2 缓冲区。
        v4l2_buffer buffer; // 创建 V4L2 缓冲区描述结构体。
        std::memset(&buffer, 0, sizeof(buffer)); // 清空 V4L2 缓冲区描述结构体。
        buffer.type = V4L2_BUF_TYPE_VIDEO_CAPTURE; // 设置缓冲区类型为视频采集。
        buffer.memory = V4L2_MEMORY_MMAP; // 设置缓冲区内存类型为 mmap。
        buffer.index = static_cast<unsigned int>(index); // 设置当前要提交给驱动的缓冲区索引。
        if (retryIoctl(state.fd, VIDIOC_QBUF, &buffer) == -1) { // 如果把当前缓冲区放入采集队列失败。
            errorText = v4l2ErrorText(QString::fromUtf8("提交摄像头缓冲区")); // 保存缓冲区入队失败原因。
            return false; // 返回配置失败。
        } // 当前摄像头缓冲区入队判断结束。
    } // V4L2 缓冲区入队遍历结束。
    int type = V4L2_BUF_TYPE_VIDEO_CAPTURE; // 准备启动视频采集流的类型参数。
    sendCameraLine(QStringLiteral("message:") + QString::fromUtf8("正在启动摄像头采集流...")); // 通知主进程已经进入 STREAMON 步骤。
    if (retryIoctl(state.fd, VIDIOC_STREAMON, &type) == -1) { // 如果启动摄像头采集流失败。
        errorText = v4l2ErrorText(QString::fromUtf8("启动摄像头采集流")); // 保存采集流启动失败原因。
        return false; // 返回配置失败。
    } // 摄像头采集流启动判断结束。
    return true; // 返回配置成功。
} // configureV4l2Camera 函数体结束。

static QStringList linuxCameraDeviceCandidates() // 定义 Linux 摄像头设备候选列表函数。
{ // linuxCameraDeviceCandidates 函数体开始。
    QStringList devices; // 创建摄像头设备候选列表。
    devices << QStringLiteral("/dev/video0") << QStringLiteral("/dev/video1") << QStringLiteral("/dev/video2") << QStringLiteral("/dev/video3"); // 优先加入最常见的 V4L2 采集节点顺序。
    QDir devDir(QStringLiteral("/dev")); // 创建 /dev 目录对象。
    const QStringList entries = devDir.entryList(QStringList() << QStringLiteral("video*"), QDir::System | QDir::NoDotAndDotDot, QDir::Name); // 枚举 /dev 下所有 video* 设备节点。
    for (const QString &entry : entries) { // 遍历系统枚举到的摄像头节点名称。
        const QString path = devDir.absoluteFilePath(entry); // 生成摄像头节点绝对路径。
        if (!devices.contains(path)) { // 如果候选列表里还没有这个设备路径。
            devices << path; // 把这个设备路径加入候选列表。
        } // 摄像头设备路径重复判断结束。
    } // 摄像头设备节点遍历结束。
    return devices; // 返回摄像头设备候选列表。
} // linuxCameraDeviceCandidates 函数体结束。

static QStringList existingLinuxCameraDevices() // 定义 Linux 已存在摄像头节点列表函数。
{ // existingLinuxCameraDevices 函数体开始。
    QStringList existingDevices; // 创建实际存在的摄像头设备列表。
    const QStringList candidates = linuxCameraDeviceCandidates(); // 取得候选摄像头设备路径列表。
    for (const QString &path : candidates) { // 遍历每一个候选摄像头路径。
        if (QFile::exists(path) && !existingDevices.contains(path)) { // 如果设备节点存在并且还没有加入列表。
            existingDevices << path; // 把这个实际存在的设备节点加入列表。
        } // 实际设备节点判断结束。
    } // 候选摄像头路径遍历结束。
    return existingDevices; // 返回实际存在的摄像头设备节点列表。
} // existingLinuxCameraDevices 函数体结束。

static bool openV4l2Camera(V4l2CameraState &state, QString &errorText) // 定义打开 V4L2 摄像头的辅助函数。
{ // openV4l2Camera 函数体开始。
    const QStringList devices = linuxCameraDeviceCandidates(); // 取得 Linux 摄像头设备候选列表。
    QString lastError; // 保存最后一次打开或配置失败的原因。
    for (const QString &path : devices) { // 遍历每一个候选摄像头设备路径。
        if (!QFile::exists(path)) { // 如果当前候选设备节点并不存在。
            continue; // 直接尝试下一个候选设备节点。
        } // 候选设备节点存在性判断结束。
        sendCameraLine(QStringLiteral("message:") + QString::fromUtf8("正在尝试摄像头节点：%1").arg(path)); // 通知主进程当前正在尝试的摄像头节点。
        QString openError; // 保存当前摄像头节点打开失败原因。
        state.fd = openCameraDeviceWithTimeout(path, openError); // 带 2 秒超时打开当前摄像头设备节点。
        if (state.fd == -1) { // 如果当前摄像头设备打开失败。
            lastError = path + QStringLiteral(": ") + openError; // 记录当前设备打开失败原因。
            sendCameraLine(QStringLiteral("message:") + QString::fromUtf8("%1 打开失败：%2").arg(path, openError)); // 把当前节点打开失败原因发送给主进程。
            continue; // 尝试下一个摄像头设备。
        } // 当前摄像头设备打开判断结束。
        sendCameraLine(QStringLiteral("message:") + QString::fromUtf8("%1 已打开，正在查询 V4L2 能力...").arg(path)); // 通知主进程设备文件已经打开并进入能力查询。
        v4l2_capability capability; // 创建 V4L2 能力查询结构体。
        std::memset(&capability, 0, sizeof(capability)); // 清空 V4L2 能力查询结构体。
        if (retryIoctl(state.fd, VIDIOC_QUERYCAP, &capability) == -1) { // 如果查询设备能力失败。
            lastError = path + QStringLiteral(": ") + v4l2ErrorText(QString::fromUtf8("查询摄像头能力")); // 记录能力查询失败原因。
            sendCameraLine(QStringLiteral("message:") + lastError); // 把当前节点能力查询失败原因发送给主进程。
            closeV4l2Camera(state); // 关闭当前失败的摄像头设备。
            continue; // 尝试下一个摄像头设备。
        } // 摄像头能力查询判断结束。
        sendCameraLine(QStringLiteral("message:") + QString::fromUtf8("%1 能力查询成功，正在判断是否可采集...").arg(path)); // 通知主进程能力查询已经成功。
        quint32 capabilityFlags = capability.capabilities; // 默认使用摄像头能力标志。
        if ((capability.capabilities & V4L2_CAP_DEVICE_CAPS) != 0) { // 如果驱动提供了设备专用能力标志。
            capabilityFlags = capability.device_caps; // 使用设备专用能力标志。
        } // 设备专用能力标志判断结束。
        if ((capabilityFlags & V4L2_CAP_VIDEO_CAPTURE) == 0) { // 如果当前设备不是视频采集设备。
            lastError = path + QString::fromUtf8(": 不是视频采集设备"); // 记录设备类型不匹配原因。
            sendCameraLine(QStringLiteral("message:") + lastError); // 把当前节点不是采集设备的原因发送给主进程。
            closeV4l2Camera(state); // 关闭当前不合适的设备。
            continue; // 尝试下一个摄像头设备。
        } // 视频采集能力判断结束。
        if ((capabilityFlags & V4L2_CAP_STREAMING) == 0) { // 如果当前设备不支持流式采集。
            lastError = path + QString::fromUtf8(": 不支持 mmap 流式采集"); // 记录流式采集不支持原因。
            sendCameraLine(QStringLiteral("message:") + lastError); // 把当前节点不支持流式采集的原因发送给主进程。
            closeV4l2Camera(state); // 关闭当前不合适的设备。
            continue; // 尝试下一个摄像头设备。
        } // 流式采集能力判断结束。
        state.devicePath = path; // 保存当前成功打开的设备路径。
        sendCameraLine(QStringLiteral("message:") + QString::fromUtf8("%1 是可采集设备，正在配置格式和缓冲区...").arg(path)); // 通知主进程当前节点已经通过采集能力检查。
        if (configureV4l2Camera(state, lastError)) { // 如果当前摄像头配置成功。
            return true; // 返回打开成功。
        } // 摄像头配置结果判断结束。
        lastError = path + QStringLiteral(": ") + lastError; // 把设备路径追加到配置失败原因前。
        sendCameraLine(QStringLiteral("message:") + lastError); // 把当前节点配置失败原因发送给主进程。
        closeV4l2Camera(state); // 关闭配置失败的摄像头设备。
    } // 摄像头设备候选列表遍历结束。
    errorText = lastError.isEmpty() ? QString::fromUtf8("没有找到可打开的 /dev/video* 摄像头。") : lastError; // 生成最终打开失败原因。
    return false; // 返回打开失败。
} // openV4l2Camera 函数体结束。

static void captureV4l2Frame(V4l2CameraState &state) // 定义采集一帧 V4L2 画面的辅助函数。
{ // captureV4l2Frame 函数体开始。
    fd_set readSet; // 创建 select 使用的文件描述符集合。
    FD_ZERO(&readSet); // 清空文件描述符集合。
    FD_SET(state.fd, &readSet); // 把摄像头文件描述符加入等待集合。
    timeval timeout; // 创建 select 等待超时时间。
    timeout.tv_sec = 0; // 设置 select 等待秒数为 0。
    timeout.tv_usec = 200000; // 设置 select 最多等待 200 毫秒。
    const int ready = ::select(state.fd + 1, &readSet, nullptr, nullptr, &timeout); // 等待摄像头采集帧就绪。
    if (ready == -1) { // 如果 select 等待失败。
        if (errno != EINTR) { // 如果失败原因不是信号打断。
            sendCameraLine(QStringLiteral("error:") + v4l2ErrorText(QString::fromUtf8("等待摄像头帧"))); // 把等待失败原因发送给主进程。
        } // select 非信号错误判断结束。
        return; // 返回等待失败。
    } // select 失败判断结束。
    if (ready == 0) { // 如果等待超时但没有帧。
        ++state.waitCount; // 记录又发生了一次等待帧超时。
        sendCameraLine(QStringLiteral("message:") + QString::fromUtf8("已打开 %1（%2，%3x%4），正在等待第 %5 次画面输出...").arg(state.devicePath, fourccToString(state.pixelFormat)).arg(state.width).arg(state.height).arg(state.waitCount)); // 提示主进程当前设备已经打开但还没有输出帧。
        return; // 返回等待超时。
    } // select 超时判断结束。
    v4l2_buffer buffer; // 创建 V4L2 缓冲区描述结构体。
    std::memset(&buffer, 0, sizeof(buffer)); // 清空 V4L2 缓冲区描述结构体。
    buffer.type = V4L2_BUF_TYPE_VIDEO_CAPTURE; // 设置缓冲区类型为视频采集。
    buffer.memory = V4L2_MEMORY_MMAP; // 设置缓冲区内存类型为 mmap。
    if (retryIoctl(state.fd, VIDIOC_DQBUF, &buffer) == -1) { // 如果取出一帧缓冲区失败。
        if (errno != EAGAIN) { // 如果失败原因不是当前没有数据。
            sendCameraLine(QStringLiteral("error:") + v4l2ErrorText(QString::fromUtf8("读取摄像头帧"))); // 把读取失败原因发送给主进程。
        } // DQBUF 非无数据错误判断结束。
        return; // 返回读取失败。
    } // 取出一帧缓冲区判断结束。
    if (buffer.index >= static_cast<unsigned int>(state.buffers.size())) { // 如果驱动返回的缓冲区索引超出本进程记录范围。
        sendCameraLine(QStringLiteral("error:") + QString::fromUtf8("摄像头返回了无效缓冲区索引：%1").arg(buffer.index)); // 把无效缓冲区索引发送给主进程。
        return; // 直接返回，避免访问非法内存。
    } // 缓冲区索引合法性判断结束。
    state.waitCount = 0; // 成功取到帧后清空连续等待计数。
    const V4l2MappedBuffer &mappedBuffer = state.buffers.at(int(buffer.index)); // 根据驱动返回的索引取得对应 mmap 缓冲区。
    saveV4l2Frame(state, mappedBuffer.data, buffer.bytesused); // 保存当前摄像头帧并发送给主进程显示。
    if (retryIoctl(state.fd, VIDIOC_QBUF, &buffer) == -1) { // 如果重新提交缓冲区失败。
        sendCameraLine(QStringLiteral("error:") + v4l2ErrorText(QString::fromUtf8("重新提交摄像头缓冲区"))); // 把缓冲区重新提交失败原因发送给主进程。
    } // 缓冲区重新提交判断结束。
} // captureV4l2Frame 函数体结束。

static int runLinuxV4l2CameraProcess(int argc, char *argv[]) // 定义 Linux V4L2 相机子进程入口函数。
{ // runLinuxV4l2CameraProcess 函数体开始。
    QCoreApplication cameraApp(argc, argv); // 创建非图形 Qt 应用对象，让子进程只负责后台采集。
    V4l2CameraState state; // 创建 V4L2 摄像头运行状态对象。
    QString errorText; // 创建摄像头打开失败原因文本。
    sendCameraLine(QStringLiteral("message:") + QString::fromUtf8("Linux V4L2 相机子进程已启动")); // 通知主进程 V4L2 相机子进程已经启动。
    const QStringList existingDevices = existingLinuxCameraDevices(); // 枚举当前系统实际存在的 /dev/video* 设备节点。
    const QString deviceText = existingDevices.isEmpty() ? QString::fromUtf8("未发现 /dev/video* 设备节点") : existingDevices.join(QStringLiteral(", ")); // 生成摄像头设备节点诊断文本。
    sendCameraLine(QStringLiteral("message:") + QString::fromUtf8("检测到摄像头节点：%1").arg(deviceText)); // 把摄像头节点列表发送给主进程显示。
    if (!openV4l2Camera(state, errorText)) { // 如果 V4L2 摄像头打开失败。
        sendCameraLine(QStringLiteral("error:") + errorText); // 把摄像头打开失败原因发送给主进程。
        return 2; // 返回 2，表示摄像头打开失败。
    } // V4L2 摄像头打开判断结束。
    QTimer captureTimer; // 创建 V4L2 定时采集器。
    captureTimer.setInterval(500); // 设置每 500 毫秒采集一帧，降低 i.MX6ULL 压力。
    QObject::connect(&captureTimer, &QTimer::timeout, &cameraApp, [&state]() { // 定时器超时时执行采集函数。
        captureV4l2Frame(state); // 采集并发送一帧摄像头画面。
    }); // V4L2 定时采集信号连接结束。
    QObject::connect(&cameraApp, &QCoreApplication::aboutToQuit, &cameraApp, [&state]() { // 相机子进程退出前执行清理函数。
        closeV4l2Camera(state); // 关闭 V4L2 摄像头并释放缓冲区。
    }); // V4L2 摄像头清理信号连接结束。
    sendCameraLine(QStringLiteral("message:") + QString::fromUtf8("已打开摄像头：%1，格式：%2，尺寸：%3x%4").arg(state.devicePath, fourccToString(state.pixelFormat)).arg(state.width).arg(state.height)); // 把成功打开的摄像头信息发送给主进程。
    captureTimer.start(); // 启动 V4L2 定时采集。
    QTimer::singleShot(0, &cameraApp, [&state]() { // 事件循环启动后立刻尝试采集第一帧。
        captureV4l2Frame(state); // 立即采集一次，避免主界面长时间停在等待文本。
    }); // 首帧立即采集定时任务结束。
    return cameraApp.exec(); // 进入 V4L2 相机子进程事件循环。
} // runLinuxV4l2CameraProcess 函数体结束。
#endif // Linux V4L2 相机采集代码结束。

#if defined(USE_OPENCV_CAMERA) // 如果当前目标板启用了 OpenCV 相机后端。
static void addOpenCvCameraIndex(QVector<int> &indexes, int index) // 定义向 OpenCV 摄像头索引列表里加入索引的辅助函数。
{ // addOpenCvCameraIndex 函数体开始。
    if (!indexes.contains(index)) { // 如果当前索引还没有加入候选列表。
        indexes.append(index); // 把当前摄像头索引加入候选列表。
    } // 摄像头索引重复判断结束。
} // addOpenCvCameraIndex 函数体结束。

static QVector<int> opencvCameraIndexCandidates() // 定义 OpenCV 摄像头索引候选列表函数。
{ // opencvCameraIndexCandidates 函数体开始。
    QVector<int> indexes; // 创建 OpenCV 摄像头索引候选列表。
#if defined(__arm__) || defined(__aarch64__) // 如果当前程序编译给 ARM 开发板运行。
    if (QFile::exists(QStringLiteral("/dev/video1"))) { // 如果开发板常见 OV5640 摄像头节点存在。
        addOpenCvCameraIndex(indexes, 1); // 按 05_opencv_camera 示例优先尝试 video1。
    } // ARM video1 节点存在判断结束。
    if (QFile::exists(QStringLiteral("/dev/video2"))) { // 如果开发板 USB 摄像头常见节点存在。
        addOpenCvCameraIndex(indexes, 2); // 把 video2 加入候选列表。
    } // video2 节点存在判断结束。
    if (QFile::exists(QStringLiteral("/dev/video0"))) { // 如果默认采集节点存在。
        addOpenCvCameraIndex(indexes, 0); // 把 video0 作为 ARM 兜底摄像头索引。
    } // ARM video0 节点存在判断结束。
#else // 如果当前程序不是编译给 ARM 开发板运行。
    if (QFile::exists(QStringLiteral("/dev/video0"))) { // 如果桌面 Linux 常见 USB 摄像头节点存在。
        addOpenCvCameraIndex(indexes, 0); // 非 ARM 环境优先尝试 video0。
    } // 非 ARM video0 节点存在判断结束。
    if (QFile::exists(QStringLiteral("/dev/video1"))) { // 如果桌面调试环境还有第二个摄像头节点。
        addOpenCvCameraIndex(indexes, 1); // 把 video1 作为非 ARM 备用摄像头索引。
    } // 非 ARM video1 节点存在判断结束。
    if (QFile::exists(QStringLiteral("/dev/video2"))) { // 如果桌面调试环境还有第三个摄像头节点。
        addOpenCvCameraIndex(indexes, 2); // 把 video2 作为非 ARM 备用摄像头索引。
    } // 非 ARM video2 节点存在判断结束。
#endif // ARM 和非 ARM 摄像头索引顺序判断结束。
    if (QFile::exists(QStringLiteral("/dev/video3"))) { // 如果额外摄像头节点存在。
        addOpenCvCameraIndex(indexes, 3); // 把 video3 加入候选列表。
    } // video3 节点存在判断结束。
    if (indexes.isEmpty()) { // 如果系统没有发现任何 /dev/video* 节点。
        addOpenCvCameraIndex(indexes, 0); // 仍然保留 video0 作为兜底尝试索引。
    } // 空候选列表兜底判断结束。
    return indexes; // 返回 OpenCV 摄像头索引候选列表。
} // opencvCameraIndexCandidates 函数体结束。

static QString opencvCameraIndexesText(const QVector<int> &indexes) // 定义把 OpenCV 摄像头索引列表转成文本的辅助函数。
{ // opencvCameraIndexesText 函数体开始。
    QStringList parts; // 创建索引文本片段列表。
    for (int index : indexes) { // 遍历每一个 OpenCV 摄像头索引。
        parts << QString::number(index); // 把当前索引转成文本并加入列表。
    } // OpenCV 摄像头索引遍历结束。
    return parts.join(QStringLiteral(", ")); // 返回用逗号连接好的索引文本。
} // opencvCameraIndexesText 函数体结束。

static bool probeOpenCvCameraIndex(int index, QString &errorText) // 定义用独立探测子进程测试 OpenCV 摄像头索引的函数。
{ // probeOpenCvCameraIndex 函数体开始。
    QProcess probeProcess; // 创建短命探测子进程对象。
    probeProcess.setProcessChannelMode(QProcess::SeparateChannels); // 设置标准输出和标准错误分开读取，方便拿到失败原因。
    probeProcess.setWorkingDirectory(QCoreApplication::applicationDirPath()); // 把探测子进程工作目录设置为当前程序所在目录。
    probeProcess.start(QCoreApplication::applicationFilePath(), QStringList() << QStringLiteral("--opencv-probe") << QString::number(index)); // 启动当前程序自身的 OpenCV 探测模式。
    if (!probeProcess.waitForStarted(1000)) { // 如果探测子进程 1 秒内没有启动成功。
        errorText = QString::fromUtf8("探测子进程启动失败：%1").arg(probeProcess.errorString()); // 保存探测子进程启动失败原因。
        return false; // 返回探测失败。
    } // 探测子进程启动判断结束。
    if (!probeProcess.waitForFinished(3000)) { // 如果探测子进程 3 秒内没有完成。
        probeProcess.kill(); // 强制结束卡住的探测子进程。
        probeProcess.waitForFinished(1000); // 最多再等 1 秒，让系统回收探测子进程。
        errorText = QString::fromUtf8("打开超时，已跳过这个索引"); // 保存打开超时原因。
        return false; // 返回探测失败。
    } // 探测子进程完成判断结束。
    const QString outputText = QString::fromLocal8Bit(probeProcess.readAllStandardOutput()).trimmed(); // 读取探测子进程标准输出。
    const QString errorOutput = QString::fromLocal8Bit(probeProcess.readAllStandardError()).trimmed(); // 读取探测子进程标准错误。
    if (probeProcess.exitStatus() == QProcess::NormalExit && probeProcess.exitCode() == 0) { // 如果探测子进程正常退出并返回 0。
        return true; // 返回探测成功。
    } // 探测子进程成功判断结束。
    if (!errorOutput.isEmpty()) { // 如果探测子进程有标准错误输出。
        errorText = errorOutput.right(260); // 使用标准错误末尾内容作为失败原因。
    } else if (!outputText.isEmpty()) { // 如果探测子进程有标准输出。
        errorText = outputText.right(260); // 使用标准输出末尾内容作为失败原因。
    } else { // 如果探测子进程没有任何输出。
        errorText = QString::fromUtf8("探测子进程退出码：%1").arg(probeProcess.exitCode()); // 使用退出码生成失败原因。
    } // 探测失败原因生成结束。
    return false; // 返回探测失败。
} // probeOpenCvCameraIndex 函数体结束。

static bool openOpenCvCameraSafely(cv::VideoCapture &capture, int index, QString &errorText) // 定义安全打开 OpenCV 摄像头的辅助函数。
{ // openOpenCvCameraSafely 函数体开始。
    try { // 开始捕获 OpenCV 打开摄像头时可能抛出的异常。
        capture.open(index); // 使用 OpenCV 按索引打开摄像头，和 05_opencv_camera 示例保持一致。
    } catch (const cv::Exception &exception) { // 如果 OpenCV 抛出了自己的异常。
        errorText = QString::fromUtf8("OpenCV 异常：%1").arg(QString::fromLocal8Bit(exception.what())); // 保存 OpenCV 异常文本。
        return false; // 返回打开失败，避免子进程因为异常直接崩溃。
    } catch (const std::exception &exception) { // 如果底层库抛出了标准 C++ 异常。
        errorText = QString::fromUtf8("标准异常：%1").arg(QString::fromLocal8Bit(exception.what())); // 保存标准异常文本。
        return false; // 返回打开失败，避免子进程因为异常直接崩溃。
    } catch (...) { // 如果抛出了其他未知异常。
        errorText = QString::fromUtf8("未知异常"); // 保存未知异常提示。
        return false; // 返回打开失败，避免子进程因为异常直接崩溃。
    } // OpenCV 打开摄像头异常捕获结束。
    if (capture.isOpened()) { // 如果 OpenCV 已经成功打开摄像头。
        return true; // 返回打开成功。
    } // OpenCV 打开成功判断结束。
    errorText = QString::fromUtf8("OpenCV 返回打开失败"); // 生成 OpenCV 打开失败原因。
    return false; // 返回打开失败。
} // openOpenCvCameraSafely 函数体结束。

static bool readOpenCvFrameSafely(cv::VideoCapture &capture, cv::Mat &frame, QString &errorText) // 定义安全读取 OpenCV 摄像头帧的辅助函数。
{ // readOpenCvFrameSafely 函数体开始。
    try { // 开始捕获 OpenCV 读取画面时可能抛出的异常。
        if (!capture.read(frame)) { // 如果 OpenCV read 明确返回失败。
            errorText = QString::fromUtf8("OpenCV read 返回失败"); // 保存 read 返回失败提示。
            return false; // 返回读取失败。
        } // OpenCV read 返回值判断结束。
    } catch (const cv::Exception &exception) { // 如果 OpenCV 读取帧时抛出异常。
        errorText = QString::fromUtf8("OpenCV 读取异常：%1").arg(QString::fromLocal8Bit(exception.what())); // 保存 OpenCV 读取异常文本。
        return false; // 返回读取失败，避免子进程因为异常直接崩溃。
    } catch (const std::exception &exception) { // 如果底层库抛出了标准 C++ 异常。
        errorText = QString::fromUtf8("读取标准异常：%1").arg(QString::fromLocal8Bit(exception.what())); // 保存标准异常文本。
        return false; // 返回读取失败，避免子进程因为异常直接崩溃。
    } catch (...) { // 如果抛出了其他未知异常。
        errorText = QString::fromUtf8("读取未知异常"); // 保存未知异常提示。
        return false; // 返回读取失败，避免子进程因为异常直接崩溃。
    } // OpenCV 读取画面异常捕获结束。
    if (frame.empty()) { // 如果 OpenCV 返回了空帧。
        errorText = QString::fromUtf8("OpenCV 返回空帧"); // 保存空帧提示。
        return false; // 返回读取失败。
    } // OpenCV 空帧判断结束。
    return true; // 返回读取成功。
} // readOpenCvFrameSafely 函数体结束。

static bool saveOpenCvFrame(const cv::Mat &frame) // 定义保存 OpenCV 摄像头帧并通知主进程的辅助函数。
{ // saveOpenCvFrame 函数体开始。
    if (frame.empty()) { // 如果 OpenCV 返回了空帧。
        sendCameraLine(QStringLiteral("message:") + QString::fromUtf8("OpenCV 已打开摄像头，但当前帧为空。")); // 通知主进程当前还没有有效画面。
        return false; // 返回保存失败。
    } // OpenCV 空帧判断结束。
    if (frame.type() != CV_8UC3) { // 如果当前帧不是示例工程支持的三通道格式。
        sendCameraLine(QStringLiteral("error:") + QString::fromUtf8("OpenCV 帧格式不是 RGB/BGR 三通道，当前类型：%1").arg(frame.type())); // 把不支持的帧类型发送给主进程。
        return false; // 返回保存失败。
    } // OpenCV 帧格式判断结束。
    const QImage image = QImage(frame.data, frame.cols, frame.rows, int(frame.step), QImage::Format_RGB888).rgbSwapped(); // 按示例工程方式把 BGR 帧转换成 Qt RGB 图片。
    if (image.isNull()) { // 如果 Qt 图片转换失败。
        sendCameraLine(QStringLiteral("error:") + QString::fromUtf8("OpenCV 画面转换为 QImage 失败。")); // 把转换失败发送给主进程。
        return false; // 返回保存失败。
    } // Qt 图片有效性判断结束。
    const QString filePath = cameraPhotoSavePath(); // 生成当前帧要保存的图片路径。
    if (!image.save(filePath, "JPG")) { // 如果图片保存为 JPG 失败。
        sendCameraLine(QStringLiteral("error:") + QString::fromUtf8("保存 OpenCV 摄像头帧失败：") + filePath); // 把保存失败路径发送给主进程。
        return false; // 返回保存失败。
    } // OpenCV 图片保存判断结束。
    sendCameraLine(QStringLiteral("frame:") + filePath); // 把保存好的图片路径发送给主进程。
    return true; // 返回保存成功。
} // saveOpenCvFrame 函数体结束。

static int runOpenCvProbeProcess(int argc, char *argv[]) // 定义 OpenCV 摄像头索引探测子进程入口函数。
{ // runOpenCvProbeProcess 函数体开始。
    QCoreApplication probeApp(argc, argv); // 创建非图形 Qt 应用对象，用来读取探测参数。
    const QStringList arguments = probeApp.arguments(); // 读取 Qt 解码后的探测启动参数。
    if (arguments.size() < 3) { // 如果缺少摄像头索引参数。
        sendCameraLine(QStringLiteral("error:") + QString::fromUtf8("OpenCV 探测缺少摄像头索引参数。")); // 把参数错误发送给父进程。
        return 11; // 返回 11，表示参数错误。
    } // 探测参数数量判断结束。
    bool ok = false; // 创建索引转换成功标记。
    const int index = arguments.at(2).toInt(&ok); // 把摄像头索引参数转换为整数。
    if (!ok) { // 如果摄像头索引不是有效整数。
        sendCameraLine(QStringLiteral("error:") + QString::fromUtf8("OpenCV 探测摄像头索引无效。")); // 把索引无效发送给父进程。
        return 12; // 返回 12，表示索引无效。
    } // 探测索引有效性判断结束。
    cv::VideoCapture capture; // 创建 OpenCV 摄像头对象。
    QString openError; // 保存 OpenCV 摄像头打开失败原因。
    if (!openOpenCvCameraSafely(capture, index, openError)) { // 如果 OpenCV 摄像头打开失败。
        sendCameraLine(QStringLiteral("error:") + QString::fromUtf8("OpenCV 探测索引 %1 失败：%2").arg(index).arg(openError)); // 把打开失败原因发送给父进程。
        return 13; // 返回 13，表示摄像头打开失败。
    } // OpenCV 摄像头打开结果判断结束。
    capture.release(); // 探测成功后立即释放摄像头设备。
    sendCameraLine(QStringLiteral("message:") + QString::fromUtf8("OpenCV 探测索引 %1 成功。").arg(index)); // 把探测成功消息发送给父进程。
    return 0; // 返回 0，表示探测成功。
} // runOpenCvProbeProcess 函数体结束。

static int runOpenCvCameraProcess(int argc, char *argv[]) // 定义 OpenCV 相机子进程入口函数。
{ // runOpenCvCameraProcess 函数体开始。
    QCoreApplication cameraApp(argc, argv); // 创建非图形 Qt 应用对象，让子进程只负责后台采集。
    const QVector<int> indexes = opencvCameraIndexCandidates(); // 生成 OpenCV 摄像头索引候选列表。
    cv::VideoCapture capture; // 创建 OpenCV 摄像头对象。
    int openedIndex = -1; // 保存成功打开的 OpenCV 摄像头索引。
    sendCameraLine(QStringLiteral("message:") + QString::fromUtf8("OpenCV 相机子进程已启动，使用 05_opencv_camera 示例的打开方式。")); // 通知主进程本次使用示例工程的 OpenCV 采集方式。
    sendCameraLine(QStringLiteral("message:") + QString::fromUtf8("OpenCV 候选摄像头索引：%1").arg(opencvCameraIndexesText(indexes))); // 把候选摄像头索引发送给主进程。
    for (int index : indexes) { // 遍历每一个候选 OpenCV 摄像头索引。
        QString openError; // 保存当前 OpenCV 摄像头打开失败原因。
        sendCameraLine(QStringLiteral("message:") + QString::fromUtf8("OpenCV 正在按示例方式打开摄像头索引：%1").arg(index)); // 通知主进程当前正在直接打开的摄像头索引。
        if (!openOpenCvCameraSafely(capture, index, openError)) { // 如果当前摄像头索引打开失败。
            sendCameraLine(QStringLiteral("message:") + QString::fromUtf8("OpenCV 摄像头索引 %1 打开失败：%2").arg(index).arg(openError)); // 把当前索引打开失败原因发送给主进程。
            if (capture.isOpened()) { // 如果 OpenCV 虽然返回失败但对象里仍残留打开状态。
                capture.release(); // 释放当前残留摄像头句柄，避免影响下一个索引。
            } // 残留摄像头句柄清理结束。
            continue; // 尝试下一个摄像头索引。
        } // OpenCV 当前索引打开结果判断结束。
        openedIndex = index; // 保存当前成功打开的摄像头索引。
        break; // 找到可用摄像头后停止继续尝试。
    } // OpenCV 摄像头索引候选遍历结束。
    if (openedIndex < 0) { // 如果没有任何 OpenCV 摄像头索引打开成功。
        sendCameraLine(QStringLiteral("error:") + QString::fromUtf8("OpenCV 没有打开任何摄像头，请确认板子上的 /dev/video1 或 /dev/video0 没有被其他程序占用。")); // 把最终失败原因发送给主进程。
        return 2; // 返回 2，表示摄像头打开失败。
    } // OpenCV 摄像头打开失败判断结束。
    QTimer captureTimer; // 创建 OpenCV 定时采集器。
    int waitCount = 0; // 保存连续读取空帧的次数。
    captureTimer.setInterval(100); // 设置每 100 毫秒采集一帧，让界面有连续画面同时控制 i.MX6ULL 压力。
    QObject::connect(&captureTimer, &QTimer::timeout, &cameraApp, [&capture, &waitCount]() { // 定时器超时时执行 OpenCV 采集函数。
        cv::Mat frame; // 创建 OpenCV 当前帧对象。
        QString readError; // 保存当前 OpenCV 读取失败原因。
        if (!readOpenCvFrameSafely(capture, frame, readError)) { // 如果当前没有读到有效画面。
            ++waitCount; // 记录一次空帧等待。
            sendCameraLine(QStringLiteral("message:") + QString::fromUtf8("OpenCV 已打开摄像头，等待第 %1 次画面：%2").arg(waitCount).arg(readError)); // 通知主进程摄像头已打开但还没有帧。
            return; // 直接返回，等待下一次定时采集。
        } // OpenCV 当前帧有效性判断结束。
        waitCount = 0; // 成功读到帧后清空等待计数。
        saveOpenCvFrame(frame); // 保存当前帧并发送给主进程显示。
    }); // OpenCV 定时采集信号连接结束。
    QObject::connect(&cameraApp, &QCoreApplication::aboutToQuit, &cameraApp, [&capture]() { // OpenCV 相机子进程退出前执行清理函数。
        if (capture.isOpened()) { // 如果 OpenCV 摄像头仍然处于打开状态。
            capture.release(); // 释放 OpenCV 摄像头设备。
        } // OpenCV 摄像头打开状态判断结束。
    }); // OpenCV 摄像头清理信号连接结束。
    sendCameraLine(QStringLiteral("message:") + QString::fromUtf8("OpenCV 已打开摄像头索引：%1").arg(openedIndex)); // 把成功打开的摄像头索引发送给主进程。
    captureTimer.start(); // 启动 OpenCV 定时采集。
    QTimer::singleShot(0, &cameraApp, [&capture, &waitCount]() { // 事件循环启动后立刻尝试采集第一帧。
        cv::Mat frame; // 创建 OpenCV 首帧对象。
        QString readError; // 保存 OpenCV 首帧读取失败原因。
        if (!readOpenCvFrameSafely(capture, frame, readError)) { // 如果首帧暂时还没有读到。
            ++waitCount; // 记录一次首帧等待。
            sendCameraLine(QStringLiteral("message:") + QString::fromUtf8("OpenCV 摄像头已打开，正在等待第一帧画面：%1").arg(readError)); // 通知主进程正在等待首帧。
            return; // 直接返回，后续由定时器继续采集。
        } // OpenCV 首帧有效性判断结束。
        waitCount = 0; // 成功读到首帧后清空等待计数。
        saveOpenCvFrame(frame); // 保存首帧并发送给主进程显示。
    }); // OpenCV 首帧立即采集任务结束。
    return cameraApp.exec(); // 进入 OpenCV 相机子进程事件循环。
} // runOpenCvCameraProcess 函数体结束。
#endif // OpenCV 相机后端代码结束。

#if QT_VERSION >= QT_VERSION_CHECK(6, 0, 0) // 如果当前使用 Qt 6。
static int preferredCameraIndex(const QList<QCameraDevice> &devices) // 定义 Qt 6 相机设备优先选择函数。
{ // Qt 6 preferredCameraIndex 函数体开始。
    int selectedIndex = 0; // 默认选择第一个摄像头设备。
#if !defined(Q_OS_LINUX) // 如果当前不是 Linux 或 i.MX6ULL。
    Q_UNUSED(devices); // 非 Linux 调试环境不需要按 /dev/video* 优先选择设备。
#endif // 非 Linux 平台判断结束。
#if defined(Q_OS_LINUX) // 如果当前运行在 Linux 或 i.MX6ULL。
    for (int index = 0; index < devices.size(); ++index) { // 遍历 Qt 6 枚举到的每一个摄像头设备。
        const QString deviceId = QString::fromUtf8(devices.at(index).id()); // 读取摄像头设备 ID。
        const QString description = devices.at(index).description(); // 读取摄像头设备描述。
        if (deviceId.contains(QStringLiteral("video1")) || description.contains(QStringLiteral("video1"), Qt::CaseInsensitive) || description.contains(QStringLiteral("ov5640"), Qt::CaseInsensitive)) { // 如果设备看起来是开发板常见 ov5640 或 video1。
            selectedIndex = index; // 记录优先选择的摄像头索引。
            break; // 找到优先设备后结束遍历。
        } // 优先摄像头判断结束。
    } // Linux 摄像头设备遍历结束。
#endif // Linux 平台判断结束。
    return selectedIndex; // 返回最终选择的摄像头索引。
} // Qt 6 preferredCameraIndex 函数体结束。
#else // 如果当前使用 Qt 5。
static int preferredCameraIndex(const QList<QCameraInfo> &devices) // 定义 Qt 5 相机设备优先选择函数。
{ // Qt 5 preferredCameraIndex 函数体开始。
    int selectedIndex = 0; // 默认选择第一个摄像头设备。
#if !defined(Q_OS_LINUX) // 如果当前不是 Linux 或 i.MX6ULL。
    Q_UNUSED(devices); // 非 Linux 调试环境不需要按 /dev/video* 优先选择设备。
#endif // 非 Linux 平台判断结束。
#if defined(Q_OS_LINUX) // 如果当前运行在 Linux 或 i.MX6ULL。
    for (int index = 0; index < devices.size(); ++index) { // 遍历 Qt 5 枚举到的每一个摄像头设备。
        const QString deviceName = devices.at(index).deviceName(); // 读取 Qt 5 摄像头设备名。
        const QString description = devices.at(index).description(); // 读取摄像头设备描述。
        if (deviceName.contains(QStringLiteral("video1")) || description.contains(QStringLiteral("video1"), Qt::CaseInsensitive) || description.contains(QStringLiteral("ov5640"), Qt::CaseInsensitive)) { // 如果设备看起来是开发板常见 ov5640 或 video1。
            selectedIndex = index; // 记录优先选择的摄像头索引。
            break; // 找到优先设备后结束遍历。
        } // 优先摄像头判断结束。
    } // Linux 摄像头设备遍历结束。
#endif // Linux 平台判断结束。
    return selectedIndex; // 返回最终选择的摄像头索引。
} // Qt 5 preferredCameraIndex 函数体结束。
#endif // Qt 版本判断结束。

static int runCameraProcess(int argc, char *argv[]) // 定义后台相机采集子进程的实际功能函数。
{ // runCameraProcess 函数体开始。
#if defined(USE_OPENCV_CAMERA) // 如果当前是带 OpenCV 的 i.MX6ULL 目标板。
    return runOpenCvCameraProcess(argc, argv); // 优先使用和 05_opencv_camera 示例一致的 OpenCV 摄像头采集方式。
#elif defined(Q_OS_LINUX) // 如果当前运行在 Linux 但没有启用 OpenCV。
    return runLinuxV4l2CameraProcess(argc, argv); // 使用 V4L2 直接打开 /dev/video*，避开 Qt 多媒体后端问题。
#else // 如果当前不是 Linux 平台。
    QCoreApplication cameraApp(argc, argv); // 创建非图形 Qt 应用对象，避免子进程抢占屏幕显示后端。
    QTimer captureTimer; // 创建定时器，用来定时采集一帧图片。
    captureTimer.setInterval(1000); // 设置每 1 秒采集一次图片，降低 i.MX6ULL 压力。
    sendCameraLine(QStringLiteral("message:") + QString::fromUtf8("相机采集子进程已启动")); // 通知主进程相机采集子进程已经启动。
#if QT_VERSION >= QT_VERSION_CHECK(6, 0, 0) // 如果当前使用 Qt 6。
    const QList<QCameraDevice> devices = QMediaDevices::videoInputs(); // 枚举 Qt 6 能识别到的摄像头设备。
    if (devices.isEmpty()) { // 如果没有找到任何摄像头设备。
        sendCameraLine(QStringLiteral("error:") + QString::fromUtf8("无摄像头设备，请检查 /dev/video* 和 Qt 多媒体后端。")); // 把无摄像头错误发送给主进程。
        return 2; // 返回 2，表示没有可用摄像头。
    } // Qt 6 摄像头设备为空判断结束。
    const int cameraIndex = preferredCameraIndex(devices); // 选择优先使用的 Qt 6 摄像头索引。
    QCamera camera(devices.at(cameraIndex)); // 创建 Qt 6 摄像头对象。
    QMediaCaptureSession captureSession; // 创建 Qt 6 多媒体采集会话对象。
    QImageCapture imageCapture; // 创建 Qt 6 拍照对象。
    captureSession.setCamera(&camera); // 把摄像头对象绑定到采集会话。
    captureSession.setImageCapture(&imageCapture); // 把拍照对象绑定到采集会话。
    QObject::connect(&imageCapture, &QImageCapture::imageSaved, &cameraApp, [](int id, const QString &fileName) { // Qt 6 照片保存完成时执行这个匿名函数。
        Q_UNUSED(id); // 标记照片编号当前没有使用，避免编译警告。
        sendCameraLine(QStringLiteral("frame:") + fileName); // 把最新图片路径发送给主进程显示。
    }); // Qt 6 照片保存信号连接结束。
    QObject::connect(&imageCapture, &QImageCapture::errorOccurred, &cameraApp, [](int id, QImageCapture::Error error, const QString &errorString) { // Qt 6 拍照失败时执行这个匿名函数。
        Q_UNUSED(id); // 标记照片编号当前没有使用，避免编译警告。
        Q_UNUSED(error); // 标记错误枚举当前没有使用，避免编译警告。
        sendCameraLine(QStringLiteral("error:") + QString::fromUtf8("拍照失败：") + errorString); // 把 Qt 6 拍照失败原因发送给主进程。
    }); // Qt 6 拍照错误信号连接结束。
    QObject::connect(&camera, &QCamera::errorOccurred, &cameraApp, [](QCamera::Error error, const QString &errorString) { // Qt 6 摄像头运行错误时执行这个匿名函数。
        Q_UNUSED(error); // 标记错误枚举当前没有使用，避免编译警告。
        sendCameraLine(QStringLiteral("error:") + QString::fromUtf8("摄像头错误：") + errorString); // 把 Qt 6 摄像头错误发送给主进程。
    }); // Qt 6 摄像头错误信号连接结束。
    QObject::connect(&captureTimer, &QTimer::timeout, &cameraApp, [&imageCapture]() { // 定时器超时时执行这个匿名函数。
        if (!imageCapture.isReadyForCapture()) { // 如果 Qt 6 拍照对象还没有准备好。
            sendCameraLine(QStringLiteral("message:") + QString::fromUtf8("正在等待摄像头准备画面...")); // 提示主进程继续等待摄像头。
            return; // 直接返回，等待下一次定时器。
        } // Qt 6 拍照准备状态判断结束。
        imageCapture.captureToFile(cameraPhotoSavePath()); // 保存当前摄像头画面到图片文件。
    }); // Qt 6 定时采集连接结束。
    QObject::connect(&cameraApp, &QCoreApplication::aboutToQuit, &camera, &QCamera::stop); // 相机子进程退出前停止 Qt 6 摄像头。
    sendCameraLine(QStringLiteral("message:") + QString::fromUtf8("正在打开摄像头：") + devices.at(cameraIndex).description()); // 把当前 Qt 6 摄像头名称发送给主进程。
    camera.start(); // 启动 Qt 6 摄像头。
    QTimer::singleShot(1500, &captureTimer, QOverload<>::of(&QTimer::start)); // 延迟 1.5 秒开始定时采集，给摄像头预热时间。
#else // 如果当前使用 Qt 5。
    const QList<QCameraInfo> devices = QCameraInfo::availableCameras(); // 枚举 Qt 5 能识别到的摄像头设备。
    if (devices.isEmpty()) { // 如果没有找到任何摄像头设备。
        sendCameraLine(QStringLiteral("error:") + QString::fromUtf8("无摄像头设备，请检查 /dev/video* 和 Qt 多媒体后端。")); // 把无摄像头错误发送给主进程。
        return 2; // 返回 2，表示没有可用摄像头。
    } // Qt 5 摄像头设备为空判断结束。
    const int cameraIndex = preferredCameraIndex(devices); // 选择优先使用的 Qt 5 摄像头索引。
    const QCameraInfo cameraInfo = devices.at(cameraIndex); // 取出当前 Qt 5 摄像头信息。
    QCamera camera(cameraInfo); // 创建 Qt 5 摄像头对象。
    QCameraImageCapture imageCapture(&camera); // 创建 Qt 5 拍照对象。
    const QList<QCameraViewfinderSettings> supportedSettings = camera.supportedViewfinderSettings(); // 读取当前摄像头支持的取景器格式列表。
    QCameraViewfinderSettings selectedSettings; // 创建最终要使用的取景器设置对象。
    for (const QCameraViewfinderSettings &setting : supportedSettings) { // 遍历摄像头支持的每一个取景器格式。
        if (setting.resolution().width() == 640 && setting.resolution().height() == 480) { // 如果当前格式正好是常见 640x480。
            selectedSettings = setting; // 优先选择 640x480 格式。
            break; // 找到优先格式后结束遍历。
        } // 640x480 格式判断结束。
    } // 取景器格式遍历结束。
    if (!selectedSettings.resolution().isValid() && !supportedSettings.isEmpty()) { // 如果没有找到 640x480 但驱动返回了其他格式。
        selectedSettings = supportedSettings.first(); // 使用驱动返回的第一个支持格式。
    } // 其他支持格式兜底判断结束。
    if (!selectedSettings.resolution().isValid()) { // 如果驱动没有返回任何取景器格式。
        selectedSettings.setResolution(640, 480); // 兜底请求常见 640x480 预览分辨率。
        selectedSettings.setMinimumFrameRate(15.0); // 设置较低最小帧率，降低板子预览压力。
        selectedSettings.setMaximumFrameRate(30.0); // 设置常见最大帧率，避免请求过高帧率。
    } // 无格式列表兜底判断结束。
    camera.setViewfinderSettings(selectedSettings); // 把最终选择的取景器设置应用到 Qt 5 摄像头。
    if (camera.isCaptureModeSupported(QCamera::CaptureStillImage)) { // 如果当前摄像头支持静态图像采集模式。
        camera.setCaptureMode(QCamera::CaptureStillImage); // 切换到支持拍照的采集模式。
    } // 静态图像采集模式判断结束。
    QObject::connect(&imageCapture, &QCameraImageCapture::imageSaved, &cameraApp, [](int id, const QString &fileName) { // Qt 5 照片保存完成时执行这个匿名函数。
        Q_UNUSED(id); // 标记照片编号当前没有使用，避免编译警告。
        sendCameraLine(QStringLiteral("frame:") + fileName); // 把最新图片路径发送给主进程显示。
    }); // Qt 5 照片保存信号连接结束。
    QObject::connect(&imageCapture, QOverload<int, QCameraImageCapture::Error, const QString &>::of(&QCameraImageCapture::error), &cameraApp, [](int id, QCameraImageCapture::Error error, const QString &errorString) { // Qt 5 拍照失败时执行这个匿名函数。
        Q_UNUSED(id); // 标记照片编号当前没有使用，避免编译警告。
        Q_UNUSED(error); // 标记错误枚举当前没有使用，避免编译警告。
        sendCameraLine(QStringLiteral("error:") + QString::fromUtf8("拍照失败：") + errorString); // 把 Qt 5 拍照失败原因发送给主进程。
    }); // Qt 5 拍照错误信号连接结束。
    QObject::connect(&camera, &QCamera::statusChanged, &cameraApp, [cameraInfo](QCamera::Status status) { // Qt 5 摄像头状态变化时执行这个匿名函数。
        sendCameraLine(QStringLiteral("message:") + QString::fromUtf8("设备：%1（%2） 状态码：%3").arg(cameraInfo.description(), cameraInfo.deviceName()).arg(int(status))); // 把当前设备名和状态码发送给主进程。
    }); // Qt 5 摄像头状态信号连接结束。
    QObject::connect(&camera, QOverload<QCamera::Error>::of(&QCamera::error), &cameraApp, [&camera](QCamera::Error error) { // Qt 5 摄像头发生错误时执行这个匿名函数。
        Q_UNUSED(error); // 标记错误枚举当前没有使用，避免编译警告。
        sendCameraLine(QStringLiteral("error:") + QString::fromUtf8("摄像头错误：") + camera.errorString()); // 把 Qt 5 摄像头错误发送给主进程。
    }); // Qt 5 摄像头错误信号连接结束。
    QObject::connect(&captureTimer, &QTimer::timeout, &cameraApp, [&imageCapture]() { // 定时器超时时执行这个匿名函数。
        if (!imageCapture.isReadyForCapture()) { // 如果 Qt 5 拍照对象还没有准备好。
            sendCameraLine(QStringLiteral("message:") + QString::fromUtf8("正在等待摄像头准备画面...")); // 提示主进程继续等待摄像头。
            return; // 直接返回，等待下一次定时器。
        } // Qt 5 拍照准备状态判断结束。
        imageCapture.capture(cameraPhotoSavePath()); // 保存当前摄像头画面到图片文件。
    }); // Qt 5 定时采集连接结束。
    QObject::connect(&cameraApp, &QCoreApplication::aboutToQuit, &camera, &QCamera::stop); // 相机子进程退出前停止 Qt 5 摄像头。
    sendCameraLine(QStringLiteral("message:") + QString::fromUtf8("正在打开摄像头：%1（%2）").arg(cameraInfo.description(), cameraInfo.deviceName())); // 把当前 Qt 5 摄像头名称发送给主进程。
    camera.start(); // 启动 Qt 5 摄像头。
    QTimer::singleShot(1500, &captureTimer, QOverload<>::of(&QTimer::start)); // 延迟 1.5 秒开始定时采集，给摄像头预热时间。
#endif // Qt 版本判断结束。
    return cameraApp.exec(); // 进入后台相机采集子进程事件循环。
#endif // 非 Linux Qt Multimedia 相机采集逻辑结束。
} // runCameraProcess 函数体结束。

static int runWorkerProcess(int argc, char *argv[]) // 定义工作子进程的实际功能函数。
{ // runWorkerProcess 函数体开始。
    QCoreApplication workerApp(argc, argv); // 创建非图形 Qt 应用对象，让子进程使用 Qt Core 功能。
    const QStringList arguments = workerApp.arguments(); // 读取 Qt 解码后的程序启动参数。
    if (arguments.size() < 4) { // 如果缺少通信服务名或文件路径参数。
        return 1; // 返回 1，表示参数错误。
    } // 参数数量判断结束。
    const QString serverName = arguments.at(2); // 读取主进程传来的本地通信服务名。
    const QString filePath = arguments.at(3); // 读取主进程传来的待统计文件路径。
    QLocalSocket socket; // 创建本地套接字，准备连接主进程。
    socket.connectToServer(serverName); // 连接主进程创建的本地通信服务。
    if (!socket.waitForConnected(3000)) { // 如果 3 秒内没有连接成功。
        return 2; // 返回 2，表示子进程连接主进程失败。
    } // 连接失败判断结束。
    QFile file(filePath); // 创建文件对象，指向用户选择的文件。
    if (!file.open(QIODevice::ReadOnly)) { // 如果文件不能以只读方式打开。
        sendWorkerLine(socket, QStringLiteral("error:") + QString::fromUtf8("无法打开文件：") + file.errorString()); // 把打开失败原因发送给主进程。
        return 3; // 返回 3，表示打开文件失败。
    } // 文件打开失败判断结束。
    const qint64 totalBytes = file.size(); // 读取文件总字节数，用来计算进度。
    quint64 lineCount = 0; // 初始化行数统计结果。
    quint64 wordCount = 0; // 初始化单词数统计结果。
    quint64 charCount = 0; // 初始化字符数统计结果。
    quint64 byteCount = 0; // 初始化字节数统计结果。
    bool inWord = false; // 初始化单词状态，表示当前不在单词内部。
    bool hasData = false; // 初始化文件是否有内容的标记。
    bool lastWasNewline = false; // 初始化最后一个字符是否为换行符的标记。
    int lastProgress = -1; // 初始化上一次发送给主进程的进度。
    sendWorkerLine(socket, QStringLiteral("message:") + QString::fromUtf8("子进程开始统计文件：") + filePath); // 通知主进程子进程已经开始处理文件。
    while (!file.atEnd()) { // 只要文件还没有读取完，就继续循环。
        const QByteArray block = file.read(64 * 1024); // 每次读取 64KB 文件数据。
        if (block.isEmpty() && file.error() != QFile::NoError) { // 如果读到空块并且文件发生读取错误。
            sendWorkerLine(socket, QStringLiteral("error:") + QString::fromUtf8("读取文件失败：") + file.errorString()); // 把读取错误发送给主进程。
            return 4; // 返回 4，表示读取文件失败。
        } // 文件读取错误判断结束。
        hasData = true; // 记录文件至少读到过一块内容。
        byteCount += quint64(block.size()); // 把当前块的字节数累加到总字节数。
        countTextBlock(QString::fromUtf8(block), lineCount, wordCount, charCount, inWord, lastWasNewline); // 统计当前文本块里的行数、单词数和字符数。
        const int progress = totalBytes > 0 ? int(byteCount * 100 / quint64(totalBytes)) : 100; // 根据已读字节数计算当前进度百分比。
        if (progress != lastProgress) { // 如果当前进度和上一次发送的进度不同。
            sendWorkerLine(socket, QStringLiteral("progress:%1").arg(progress)); // 把当前进度发送给主进程。
            lastProgress = progress; // 记录本次已经发送过的进度。
        } // 进度变化判断结束。
    } // 文件读取循环结束。
    if (hasData && !lastWasNewline) { // 如果文件有内容，并且最后一个字符不是换行符。
        ++lineCount; // 额外补上一行，处理最后一行没有换行符的情况。
    } // 最后一行补算判断结束。
    if (!hasData) { // 如果文件没有任何内容。
        sendWorkerLine(socket, QStringLiteral("progress:100")); // 空文件也直接发送 100% 进度。
    } // 空文件进度处理结束。
    sendWorkerLine(socket, QStringLiteral("result:%1|%2|%3|%4").arg(lineCount).arg(wordCount).arg(charCount).arg(byteCount)); // 把统计结果发送给主进程。
    sendWorkerLine(socket, QStringLiteral("done:") + QString::fromUtf8("文件统计完成")); // 通知主进程任务已经完成。
    socket.disconnectFromServer(); // 主动断开和主进程的本地通信连接。
    socket.waitForDisconnected(1000); // 最多等待 1 秒，让断开连接动作完成。
    return 0; // 子进程正常退出。
} // runWorkerProcess 函数体结束。

int main(int argc, char *argv[]) // 程序入口函数，argc 和 argv 保存启动参数。
{ // main 函数开始。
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
} // main 函数结束。
