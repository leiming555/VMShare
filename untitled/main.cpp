#include "mainwindow.h" // 引入主窗口类的声明。
#include <QApplication> // 引入 Qt 图形应用程序类。
#include <QByteArray> // 引入字节数组类，用来保存文件块和通信数据。
#include <QCoreApplication> // 引入 Qt 非图形应用程序类，工作子进程会使用它。
#include <QFile> // 引入文件类，子进程用它读取文本文件。
#include <QLocalSocket> // 引入本地套接字类，用来让子进程连接主进程。
#include <QString> // 引入 Qt 字符串类。
#include <QStringList> // 引入 Qt 字符串列表类，用来读取程序参数。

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
