#include "mainwindow.h" // 引入 MainWindow 类声明。
#include <QCoreApplication> // 引入应用程序路径工具，用来启动当前程序的子进程模式。
#include <QFileDialog> // 引入文件选择对话框。
#include <QFrame> // 引入框架控件类，用来制作 iPad 风格区域。
#include <QHBoxLayout> // 引入水平布局类。
#include <QLabel> // 引入文本标签控件。
#include <QLineEdit> // 引入单行输入框控件。
#include <QLocalServer> // 引入本地通信服务完整定义，用来监听工作子进程连接。
#include <QLocalSocket> // 引入本地通信连接完整定义，用来读取工作子进程消息。
#include <QProcess> // 引入进程管理完整定义，用来启动和停止工作子进程。
#include <QProgressBar> // 引入进度条控件。
#include <QPushButton> // 引入按钮控件。
#include <QTextEdit> // 引入多行文本框控件。
#include <QTimer> // 引入定时器完整定义，用来延迟检查子进程退出状态。
#include <QUuid> // 引入唯一 ID 工具，用来生成每次任务的本地通信服务名。
#include <QVBoxLayout> // 引入垂直布局类。

void MainWindow::initStatsPage(QWidget *statsPage) // 定义初始化文件统计应用页面的函数。
{
    QVBoxLayout *statsLayout = new QVBoxLayout(statsPage); // 创建文件统计应用页垂直布局。
    QFrame *appPanel = new QFrame(statsPage); // 创建白色应用面板，模拟 iPad 应用窗口。
    appPanel->setObjectName(QStringLiteral("appPanel")); // 给应用面板设置对象名，方便样式表单独控制。
    appPanel->setMinimumHeight(390); // 设置应用面板最小高度，接近 iPad 应用窗口。
    QVBoxLayout *appLayout = new QVBoxLayout(appPanel); // 创建应用面板垂直布局。
    appLayout->setContentsMargins(18, 14, 18, 18); // 设置应用面板内部边距。
    appLayout->setSpacing(10); // 设置应用面板控件间距。
    QHBoxLayout *appHeaderLayout = new QHBoxLayout(); // 创建应用页标题栏水平布局。
    QLabel *appTitleLabel = new QLabel(QString::fromUtf8("文件统计"), appPanel); // 创建应用页标题标签。
    backButton = new QPushButton(QString::fromUtf8("返回"), appPanel); // 创建应用页返回主屏按钮。
    backButton->setFixedSize(88, 38); // 设置返回按钮尺寸，方便触摸。
    backButton->setStyleSheet(QStringLiteral("QPushButton{background:#eef6ff;color:#0a84ff;border:0;border-radius:12px;font-size:17px;font-weight:bold;}QPushButton:pressed{background:#dbeafe;}")); // 设置返回按钮为 iPad 风格蓝色文字按钮。
    appTitleLabel->setAlignment(Qt::AlignCenter); // 设置应用标题居中。
    appTitleLabel->setStyleSheet(QStringLiteral("background:transparent;font-size:22px;font-weight:bold;")); // 设置应用标题样式。
    QLabel *headerSpacer = new QLabel(appPanel); // 创建标题栏右侧占位控件，让标题保持居中。
    headerSpacer->setFixedSize(88, 38); // 设置右侧占位控件尺寸与返回按钮一致。
    headerSpacer->setStyleSheet(QStringLiteral("background:transparent;")); // 设置右侧占位控件透明。
    QHBoxLayout *fileLayout = new QHBoxLayout(); // 创建文件选择区域水平布局。
    QLabel *fileLabel = new QLabel(QString::fromUtf8("文件"), appPanel); // 创建文件路径说明标签。
    filePathEdit = new QLineEdit(appPanel); // 创建文件路径显示框。
    filePathEdit->setReadOnly(true); // 设置文件路径输入框只读。
    filePathEdit->setMinimumHeight(40); // 设置文件路径输入框高度。
    chooseButton = new QPushButton(QString::fromUtf8("选择"), appPanel); // 创建"选择"按钮。
    chooseButton->setMinimumHeight(42); // 设置选择按钮高度。
    chooseButton->setMinimumWidth(90); // 设置选择按钮宽度。
    statusLabel = new QLabel(QString::fromUtf8("请选择文本文件，然后开始统计"), appPanel); // 创建任务状态标签。
    statusLabel->setAlignment(Qt::AlignCenter); // 设置状态文字水平和垂直居中。
    statusLabel->setWordWrap(true); // 允许状态文字自动换行。
    statusLabel->setStyleSheet(QStringLiteral("font-size:17px;background:transparent;")); // 设置状态文字样式。
    resultLabel = new QLabel(QString::fromUtf8("结果：未开始"), appPanel); // 创建结果显示标签。
    resultLabel->setWordWrap(true); // 允许结果文字自动换行。
    resultLabel->setStyleSheet(QStringLiteral("font-size:15px;background:transparent;")); // 设置结果文字样式。
    progressBar = new QProgressBar(appPanel); // 创建进度条控件。
    progressBar->setRange(0, 100); // 设置进度条范围为 0 到 100。
    progressBar->setValue(0); // 设置进度条初始值为 0。
    logEdit = new QTextEdit(appPanel); // 创建日志显示框。
    logEdit->setReadOnly(true); // 设置日志框只读。
    logEdit->setMinimumHeight(132); // 设置日志框最小高度。
    startButton = new QPushButton(QString::fromUtf8("开始统计"), appPanel); // 创建"开始统计"按钮。
    startButton->setMinimumHeight(42); // 设置开始统计按钮高度。
    startButton->setEnabled(false); // 初始还没有选择文件，所以禁用开始统计按钮。
    stopButton = new QPushButton(QString::fromUtf8("取消任务"), appPanel); // 创建"取消任务"按钮。
    stopButton->setMinimumHeight(42); // 设置取消任务按钮高度。
    stopButton->setEnabled(false); // 初始没有任务运行，所以禁用取消任务按钮。
    QHBoxLayout *buttonLayout = new QHBoxLayout(); // 创建操作按钮区域水平布局。
    appHeaderLayout->addWidget(backButton); // 把返回按钮加入应用标题栏。
    appHeaderLayout->addWidget(appTitleLabel, 1); // 把应用标题加入标题栏并占用中间空间。
    appHeaderLayout->addWidget(headerSpacer); // 把右侧占位控件加入标题栏。
    fileLayout->addWidget(fileLabel); // 把文件说明标签加入文件选择布局。
    fileLayout->addWidget(filePathEdit, 1); // 把文件路径显示框加入文件选择布局。
    fileLayout->addWidget(chooseButton); // 把选择文件按钮加入文件选择布局。
    buttonLayout->addWidget(startButton); // 把开始统计按钮加入按钮布局。
    buttonLayout->addWidget(stopButton); // 把取消任务按钮加入按钮布局。
    appLayout->addLayout(appHeaderLayout); // 把应用标题栏加入应用面板。
    appLayout->addLayout(fileLayout); // 把文件选择布局加入应用面板。
    appLayout->addWidget(statusLabel); // 把任务状态标签加入应用面板。
    appLayout->addWidget(progressBar); // 把进度条加入应用面板。
    appLayout->addWidget(resultLabel); // 把结果标签加入应用面板。
    appLayout->addWidget(logEdit); // 把日志框加入应用面板。
    appLayout->addLayout(buttonLayout); // 把操作按钮布局加入应用面板。
    statsLayout->setContentsMargins(34, 18, 34, 22); // 设置应用页外边距，露出壁纸边缘。
    statsLayout->addWidget(appPanel); // 把应用面板加入文件统计应用页。
    // 统计页内部信号连接
    connect(backButton, &QPushButton::clicked, this, &MainWindow::showHomePage); // 点击返回按钮时回到 iPad 主屏。
    connect(chooseButton, &QPushButton::clicked, this, &MainWindow::chooseInputFile); // 点击选择文件按钮时打开文件选择对话框。
    connect(startButton, &QPushButton::clicked, this, &MainWindow::startWorkerProcess); // 点击开始统计按钮时启动工作子进程。
    connect(stopButton, &QPushButton::clicked, this, &MainWindow::stopWorkerProcess); // 点击取消任务按钮时停止工作子进程。
}

void MainWindow::chooseInputFile() // 定义选择输入文件的函数。
{
    const QString filePath = QFileDialog::getOpenFileName(this, QString::fromUtf8("选择要统计的文本文件"), QString(), QString::fromUtf8("文本文件 (*.txt *.log *.cpp *.h);;所有文件 (*.*)")); // 打开文件选择对话框并获取用户选择的文件路径。
    if (filePath.isEmpty()) { // 如果用户取消了文件选择。
        return; // 直接返回，不改变当前界面状态。
    }
    filePathEdit->setText(filePath); // 把用户选择的文件路径显示到输入框里。
    progressBar->setValue(0); // 选择新文件后把进度条清零。
    resultLabel->setText(QString::fromUtf8("结果：未开始")); // 选择新文件后重置结果显示。
    statusLabel->setText(QString::fromUtf8("已选择文件，可以开始统计")); // 在状态标签提示可以开始统计。
    logEdit->clear(); // 选择新文件后清空旧日志。
    startButton->setEnabled(workerProcess->state() == QProcess::NotRunning); // 如果当前没有子进程运行，就启用开始统计按钮。
}

void MainWindow::startWorkerProcess() // 定义启动工作子进程的函数。
{
    if (workerProcess->state() != QProcess::NotRunning) { // 如果子进程已经在运行。
        return; // 直接返回，避免重复启动。
    }
    if (filePathEdit->text().isEmpty()) { // 如果用户还没有选择文件。
        statusLabel->setText(QString::fromUtf8("请先选择要统计的文本文件")); // 在状态标签提示先选择文件。
        return; // 直接返回，不启动子进程。
    }
    if (workerSocket != nullptr) { // 如果上一次通信连接指针还存在。
        workerSocket->deleteLater(); // 安排 Qt 稍后删除旧通信连接对象。
        workerSocket = nullptr; // 把通信连接指针重置为空。
    }
    serverName = QStringLiteral("untitled-worker-") + QUuid::createUuid().toString(QUuid::WithoutBraces); // 生成本次任务专用的本地通信服务名。
    QLocalServer::removeServer(serverName); // 删除同名残留服务，避免监听失败。
    if (!localServer->listen(serverName)) { // 如果主进程监听本地通信服务失败。
        statusLabel->setText(QString::fromUtf8("本地通信服务启动失败")); // 在状态标签显示通信服务启动失败。
        logEdit->append(localServer->errorString()); // 把监听失败原因追加到日志框。
        return; // 直接返回，不启动子进程。
    }
    socketBuffer.clear(); // 清空上一次任务残留的通信缓冲区。
    progressBar->setValue(0); // 每次启动任务前把进度条清零。
    resultLabel->setText(QString::fromUtf8("结果：统计中...")); // 在结果标签显示正在统计。
    logEdit->clear(); // 每次启动任务前清空旧日志。
    logEdit->append(QString::fromUtf8("主进程：启动文件统计子进程")); // 在日志中记录主进程正在启动子进程。
    statusLabel->setText(QString::fromUtf8("正在启动工作子进程...")); // 在状态标签显示正在启动。
    startButton->setEnabled(false); // 禁用开始按钮，防止重复点击。
    chooseButton->setEnabled(false); // 禁用选择文件按钮，防止任务运行中切换文件。
    stopButton->setEnabled(true); // 启用取消按钮，允许用户停止任务。
    workerProcess->start(QCoreApplication::applicationFilePath(), QStringList() << QStringLiteral("--worker") << serverName << filePathEdit->text()); // 启动当前程序自身，并传入工作模式、通信服务名和文件路径。
}

void MainWindow::stopWorkerProcess() // 定义停止工作子进程的函数。
{
    if (workerProcess->state() == QProcess::NotRunning) { // 如果子进程已经没有运行。
        return; // 直接返回，避免重复停止。
    }
    logEdit->append(QString::fromUtf8("主进程：正在取消文件统计任务")); // 在日志中记录主进程正在取消任务。
    statusLabel->setText(QString::fromUtf8("正在取消子进程任务...")); // 在状态标签显示正在取消。
    workerProcess->terminate(); // 请求子进程正常结束。
    QTimer::singleShot(1000, this, [this]() { // 1 秒后检查工作子进程是否仍然没有退出。
        if (workerProcess->state() != QProcess::NotRunning) { // 如果工作子进程仍然在运行。
            logEdit->append(QString::fromUtf8("主进程：工作子进程无响应，强制结束")); // 在日志中记录强制结束动作。
            workerProcess->kill(); // 强制结束工作子进程。
        }
    });
}

void MainWindow::acceptWorkerConnection() // 定义接收工作子进程通信连接的函数。
{
    workerSocket = localServer->nextPendingConnection(); // 取出刚刚连上来的子进程套接字。
    if (workerSocket == nullptr) { // 如果没有拿到有效套接字。
        return; // 直接返回，避免访问空指针。
    }
    logEdit->append(QString::fromUtf8("主进程：已建立与子进程的通信连接")); // 在日志中记录通信连接已建立。
    connect(workerSocket, &QLocalSocket::readyRead, this, &MainWindow::readWorkerOutput); // 子进程发来数据时读取通信消息。
    connect(workerSocket, &QLocalSocket::disconnected, this, [this]() { // 子进程断开通信连接时执行这个匿名函数。
        if (workerSocket != nullptr) { // 如果通信连接指针仍然有效。
            workerSocket->deleteLater(); // 安排 Qt 稍后删除通信连接对象。
            workerSocket = nullptr; // 把通信连接指针重置为空。
        }
    });
}

void MainWindow::readWorkerOutput() // 定义读取工作子进程通信消息的函数。
{
    if (workerSocket == nullptr) { // 如果当前没有有效的通信连接。
        return; // 直接返回，避免访问空指针。
    }
    socketBuffer += QString::fromUtf8(workerSocket->readAll()); // 读取子进程发来的数据并追加到缓冲区。
    int newlineIndex = socketBuffer.indexOf('\n'); // 查找缓冲区里的第一处换行符。
    while (newlineIndex != -1) { // 只要缓冲区里还有完整的一行。
        const QString line = socketBuffer.left(newlineIndex).trimmed(); // 取出换行符前面的一整行并去掉首尾空白。
        socketBuffer.remove(0, newlineIndex + 1); // 从缓冲区里删除已经处理过的一行。
        if (!line.isEmpty()) { // 如果这一行不是空字符串。
            handleWorkerLine(line); // 交给单行消息处理函数解析。
        }
        newlineIndex = socketBuffer.indexOf('\n'); // 继续查找下一处换行符。
    }
}

void MainWindow::handleWorkerLine(const QString &line) // 定义处理工作子进程单行消息的函数。
{
    if (line.startsWith(QStringLiteral("progress:"))) { // 如果这一行是进度信息。
        const int value = line.mid(QStringLiteral("progress:").length()).toInt(); // 取出 progress: 后面的数字并转换成整数。
        progressBar->setValue(value); // 用子进程进度更新进度条。
        statusLabel->setText(QString::fromUtf8("子进程正在统计文件，进度：%1%").arg(value)); // 在状态标签显示当前进度。
    } else if (line.startsWith(QStringLiteral("message:"))) { // 如果这一行是普通任务消息。
        const QString message = line.mid(QStringLiteral("message:").length()); // 取出 message: 后面的文字。
        logEdit->append(message); // 把任务消息追加到日志框。
    } else if (line.startsWith(QStringLiteral("result:"))) { // 如果这一行是统计结果消息。
        const QStringList parts = line.mid(QStringLiteral("result:").length()).split('|'); // 取出 result: 后面的内容并按分隔符拆成四个数字。
        if (parts.size() == 4) { // 如果结果字段数量正确。
            resultLabel->setText(QString::fromUtf8("结果：行数 %1，单词数 %2，字符数 %3，字节数 %4").arg(parts.at(0), parts.at(1), parts.at(2), parts.at(3))); // 把统计结果显示到结果标签。
            logEdit->append(resultLabel->text()); // 把统计结果也追加到日志框。
        }
    } else if (line.startsWith(QStringLiteral("done:"))) { // 如果这一行是任务完成消息。
        const QString message = line.mid(QStringLiteral("done:").length()); // 取出 done: 后面的文字。
        logEdit->append(message); // 把完成消息追加到日志框。
        progressBar->setValue(100); // 把进度条设置为 100。
        statusLabel->setText(QString::fromUtf8("文件统计完成")); // 在状态标签显示任务完成。
    } else if (line.startsWith(QStringLiteral("error:"))) { // 如果这一行是错误消息。
        const QString message = line.mid(QStringLiteral("error:").length()); // 取出 error: 后面的文字。
        statusLabel->setText(message); // 把错误消息显示到状态标签。
        logEdit->append(message); // 把错误消息追加到日志框。
    } else { // 如果这一行不是约定格式。
        logEdit->append(line); // 直接把原始内容追加到日志框。
    }
}
