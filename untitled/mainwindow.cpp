#include "mainwindow.h" // 引入 MainWindow 类声明。
#include <QCoreApplication> // 引入应用程序路径相关功能。
#include <QDateTime> // 引入日期时间类，用来显示顶部时间。
#include <QDebug> // 引入调试输出类，用来打印 /dev/keyled 读写失败信息。
#include <QFile> // 引入文件类，用来判断 /dev/keyled 设备节点是否存在。
#include <QFrame> // 引入框架控件类，用来制作 iPad 风格区域。
#include <QHBoxLayout> // 引入水平布局类。
#include <QLabel> // 引入文本标签控件。
#include <QLineEdit> // 引入单行输入框完整定义，允许在本文件调用 QLineEdit 成员函数。
#include <QLocalServer> // 引入本地通信服务类。
#include <QLocalSocket> // 引入本地通信连接类。
#include <QProcess> // 引入 Qt 进程管理类。
#include <QProgressBar> // 引入进度条完整定义，允许在本文件读取 QProgressBar 当前值。
#include <QPushButton> // 引入按钮控件。
#include <QStackedWidget> // 引入堆叠页面容器控件。
#include <QString> // 引入 Qt 字符串类。
#include <QTextEdit> // 引入多行文本框完整定义，允许在本文件追加日志文本。
#include <QTimer> // 引入定时器类，用来刷新顶部时间。
#include <QUuid> // 引入唯一 ID 工具类，用来生成通信服务名。
#include <QVBoxLayout> // 引入垂直布局类。
#include <QWidget> // 引入基础窗口控件类。

#ifdef Q_OS_LINUX // 如果当前编译目标是 Linux，就启用 POSIX 非阻塞设备访问。
#include <cerrno> // 引入 errno 错误码，用来判断非阻塞读写失败原因。
#include <fcntl.h> // 引入 open 函数和 O_NONBLOCK 标志，用来非阻塞打开 /dev/keyled。
#include <unistd.h> // 引入 read、write、close 函数，用来访问 /dev/keyled。
#endif // Linux 非阻塞设备访问头文件引入结束。

MainWindow::MainWindow(QWidget *parent) // 定义 MainWindow 构造函数，parent 是父窗口指针。
    : QMainWindow(parent), // 调用 QMainWindow 的构造函数。
      keyLedTimer(nullptr), // 初始化 KEY0 和 LED 轮询定时器指针为空。
      ledControlButton(nullptr), // 初始化主屏 LED 控制按钮指针为空。
      lastKeyPressed(false), // 初始化上一次 KEY0 按下状态为未按下。
      ledOn(false), // 初始化 LED 控制状态为关闭。
      timeLabel(nullptr), // 初始化顶部时间标签指针为空。
      statusLabel(nullptr), // 初始化状态标签指针为空。
      resultLabel(nullptr), // 初始化结果标签指针为空。
      filePathEdit(nullptr), // 初始化文件路径输入框指针为空。
      progressBar(nullptr), // 初始化进度条指针为空。
      logEdit(nullptr), // 初始化日志框指针为空。
      backButton(nullptr), // 初始化返回主屏按钮指针为空。
      settingsBackButton(nullptr), // 初始化设置页返回主屏按钮指针为空。
      cameraBackButton(nullptr), // 初始化相机页返回主屏按钮指针为空。
      chooseButton(nullptr), // 初始化选择文件按钮指针为空。
      startButton(nullptr), // 初始化开始统计按钮指针为空。
      stopButton(nullptr), // 初始化取消任务按钮指针为空。
      cameraStatusLabel(nullptr), // 初始化相机状态标签指针为空。
      openCameraButton(nullptr), // 初始化启动相机进程按钮指针为空。
      takePhotoButton(nullptr), // 初始化关闭相机进程按钮指针为空。
      cameraProcess(nullptr), // 初始化独立相机子进程指针为空。
      cameraPreviewLabel(nullptr), // 初始化主界面相机画面显示标签指针为空。
      brightnessSlider(nullptr), // 初始化亮度滑块指针为空。
      brightnessValueLabel(nullptr), // 初始化亮度百分比标签指针为空。
      brightnessStatusLabel(nullptr), // 初始化亮度状态标签指针为空。
      gameBackButton(nullptr), // 初始化小游戏返回按钮指针为空。
      gameStartButton(nullptr), // 初始化小游戏开始按钮指针为空。
      gameScoreLabel(nullptr), // 初始化小游戏分数标签指针为空。
      gameTimeLabel(nullptr), // 初始化小游戏倒计时标签指针为空。
      gameStatusLabel(nullptr), // 初始化小游戏状态标签指针为空。
      gameTimer(nullptr), // 初始化小游戏定时器指针为空。
      lockTimeLabel(nullptr), // 初始化锁屏页时间标签指针为空。
      lockDateLabel(nullptr), // 初始化锁屏页日期标签指针为空。
      lockStatusLabel(nullptr), // 初始化锁屏页状态提示标签指针为空。
      lockPasswordEdit(nullptr), // 初始化锁屏页密码输入框指针为空。
      pageStack(nullptr), // 初始化页面切换容器指针为空。
      clockTimer(nullptr), // 初始化时钟定时器指针为空。
      workerProcess(nullptr), // 初始化工作子进程指针为空。
      localServer(nullptr), // 初始化本地通信服务指针为空。
      workerSocket(nullptr), // 初始化工作子进程通信连接指针为空。
      maxBrightnessValue(0), // 初始化背光最大亮度值为 0。
      gameScore(0), // 初始化小游戏当前分数为 0。
      gameTimeLeft(0), // 初始化小游戏剩余时间为 0。
      gameTargetIndex(-1), // 初始化小游戏目标格子索引为无效值。
      cameraReceivedOutput(false), // 初始化相机子进程输出标记为未收到。
      cameraHasFrame(false), // 初始化相机画面标记为未收到。
      cameraHadError(false) // 初始化相机错误标记为没有错误。
{
    resize(800, 480); // 设置窗口初始尺寸为 i.MX6ULL 常见 800x480 屏幕尺寸。
    setMinimumSize(800, 480); // 设置最小尺寸，避免触摸控件被压缩得太小。
    setWindowTitle(QString::fromUtf8("iPad 风格界面")); // 设置窗口标题为"iPad 风格界面"。

    QWidget *centralWidget = new QWidget(this); // 创建中心控件。
    QVBoxLayout *rootLayout = new QVBoxLayout(centralWidget); // 创建根垂直布局。

    // ========== 顶部 iPad 状态栏 ==========
    QFrame *statusBar = new QFrame(centralWidget); // 创建顶部 iPad 状态栏。
    QHBoxLayout *statusLayout = new QHBoxLayout(statusBar); // 创建状态栏水平布局。
    QLabel *deviceLabel = new QLabel(QString::fromUtf8("i.MX6ULL"), statusBar); // 创建左侧设备名称标签。
    timeLabel = new QLabel(statusBar); // 创建状态栏中间时间标签。
    timeLabel->setAlignment(Qt::AlignCenter); // 设置时间标签居中。
    QLabel *signalLabel = new QLabel(QString::fromUtf8("Wi-Fi  100%"), statusBar); // 创建右侧网络和电量标签。
    signalLabel->setAlignment(Qt::AlignRight | Qt::AlignVCenter); // 设置网络电量标签右对齐。
    QPushButton *lockTopButton = new QPushButton(QString::fromUtf8("锁屏"), statusBar); // 创建顶部状态栏锁屏按钮。

    // ========== 页面切换容器 ==========
    pageStack = new QStackedWidget(centralWidget); // 创建页面切换容器。

    // ========== 创建各个页面并初始化 ==========
    QWidget *homePage = new QWidget(pageStack); // 创建 iPad 主屏页面。
    QWidget *statsPage = new QWidget(pageStack); // 创建文件统计应用页面。
    QWidget *cameraPage = new QWidget(pageStack); // 创建相机应用页面。
    QWidget *settingsPage = new QWidget(pageStack); // 创建设置应用页面。
    QWidget *gamePage = new QWidget(pageStack); // 创建小游戏应用页面。
    QWidget *lockPage = new QWidget(pageStack); // 创建桌面锁屏页面。

    initHomePage(homePage); // 初始化 iPad 主屏页面。
    initStatsPage(statsPage); // 初始化文件统计应用页面。
    initCameraPage(cameraPage); // 初始化相机应用页面。
    initSettingsPage(settingsPage); // 初始化设置应用页面。
    initGamePage(gamePage); // 初始化小游戏应用页面。
    initLockPage(lockPage); // 初始化桌面锁屏页面。

    // ========== 进程对象和定时器 ==========
    workerProcess = new QProcess(this); // 创建 QProcess 对象，用来启动和管理工作子进程。
    cameraProcess = new QProcess(this); // 创建 QProcess 对象，用来启动和管理相机子进程。
    localServer = new QLocalServer(this); // 创建本地通信服务对象。
    clockTimer = new QTimer(this); // 创建顶部时钟刷新定时器。
    gameTimer = new QTimer(this); // 创建小游戏倒计时定时器。
    keyLedTimer = new QTimer(this); // 创建 KEY0 和 LED 轮询定时器。
    lastKeyPressed = false; // 重置 KEY0 上一次按下状态为未按下。
    ledOn = false; // 重置主屏 LED 控制状态为关闭。

    // ========== 全局样式和对象名 ==========
    centralWidget->setObjectName(QStringLiteral("wallpaper")); // 给中心控件设置对象名。
    statusBar->setObjectName(QStringLiteral("statusBar")); // 给顶部状态栏设置对象名。
    lockPage->setObjectName(QStringLiteral("lockPage")); // 给锁屏页设置对象名。

    centralWidget->setStyleSheet(QString::fromUtf8(
        "QWidget#wallpaper{background:#dce9f7;color:#18202a;font-family:Microsoft YaHei,Arial;}"
        "QFrame#statusBar{background:#eef5fc;border:0;}"
        "QFrame#dockFrame{background:#f8fbff;border:1px solid #c7d5e6;border-radius:20px;}"
        "QFrame#appPanel{background:#f8fbff;border:1px solid #c7d5e6;border-radius:16px;}"
        "QPushButton{background:#ffffff;border:1px solid #b9c8d8;border-radius:10px;padding:8px;font-size:18px;}"
        "QPushButton:pressed{background:#dbeafe;}"
        "QPushButton:disabled{color:#8995a3;background:#edf2f7;}"
        "QLineEdit{background:#ffffff;border:1px solid #b7c6d6;border-radius:8px;padding:8px;font-size:16px;}"
        "QTextEdit{background:#ffffff;border:1px solid #b7c6d6;border-radius:8px;font-size:14px;}"
        "QProgressBar{border:1px solid #93a4b5;border-radius:8px;text-align:center;height:24px;background:#ffffff;}"
        "QProgressBar::chunk{background:#34c759;border-radius:7px;}"
    )); // 设置轻量纯色 iPad 风格样式。

    // ========== 状态栏布局和样式 ==========
    rootLayout->setContentsMargins(0, 0, 0, 0); // 去掉根布局外边距。
    rootLayout->setSpacing(0); // 去掉根布局间距。
    statusBar->setFixedHeight(32); // 设置 iPad 风格状态栏高度。
    statusLayout->setContentsMargins(24, 0, 24, 0); // 设置状态栏左右边距。
    deviceLabel->setStyleSheet(QStringLiteral("background:transparent;font-size:15px;font-weight:bold;"));
    timeLabel->setStyleSheet(QStringLiteral("background:transparent;font-size:15px;font-weight:bold;"));
    signalLabel->setStyleSheet(QStringLiteral("background:transparent;font-size:15px;font-weight:bold;"));
    lockTopButton->setFixedSize(70, 26); // 设置顶部锁屏按钮尺寸。
    lockTopButton->setStyleSheet(QStringLiteral(
        "QPushButton{background:#111827;color:white;border:0;border-radius:10px;font-size:13px;font-weight:bold;padding:0;}"
        "QPushButton:pressed{background:#374151;}"
    )); // 设置顶部锁屏按钮为深色小按钮。
    statusLayout->addWidget(deviceLabel); // 把设备名称标签加入状态栏。
    statusLayout->addStretch(); // 在设备名称和时间之间加入弹性空白。
    statusLayout->addWidget(timeLabel); // 把时间标签加入状态栏。
    statusLayout->addStretch(); // 在时间和网络电量之间加入弹性空白。
    statusLayout->addWidget(signalLabel); // 把网络电量标签加入状态栏。
    statusLayout->addSpacing(10); // 在网络电量文字和锁屏按钮之间加入间距。
    statusLayout->addWidget(lockTopButton); // 把顶部锁屏按钮加入状态栏。

    // ========== 把页面加入堆叠容器 ==========
    pageStack->addWidget(homePage); // 把 iPad 主屏加入页面切换容器。
    pageStack->addWidget(statsPage); // 把文件统计应用页加入页面切换容器。
    pageStack->addWidget(cameraPage); // 把相机应用页加入页面切换容器。
    pageStack->addWidget(settingsPage); // 把设置应用页加入页面切换容器。
    pageStack->addWidget(gamePage); // 把小游戏应用页加入页面切换容器。
    pageStack->addWidget(lockPage); // 把锁屏页加入页面切换容器。

    rootLayout->addWidget(statusBar); // 把顶部状态栏加入根布局。
    rootLayout->addWidget(pageStack, 1); // 把页面切换容器加入根布局，并占用剩余高度。
    setCentralWidget(centralWidget); // 把中心控件设置为主窗口的主要显示区域。

    // ========== 进程通信配置 ==========
    workerProcess->setProcessChannelMode(QProcess::SeparateChannels); // 设置工作子进程标准输出和标准错误分开。
    cameraProcess->setProcessChannelMode(QProcess::SeparateChannels); // 单独读取相机子进程输出。

    // ========== 全局信号连接 ==========
    connect(lockTopButton, &QPushButton::clicked, this, &MainWindow::showLockPage); // 点击顶部锁屏按钮时进入锁屏页面。
    connect(clockTimer, &QTimer::timeout, this, &MainWindow::updateClock); // 定时器超时时刷新顶部时间。
    connect(gameTimer, &QTimer::timeout, this, &MainWindow::updateGameCountdown); // 小游戏定时器超时时更新倒计时。
    connect(keyLedTimer, &QTimer::timeout, this, &MainWindow::updateKeyLedState); // KEY0 和 LED 定时器超时时读取按键状态并控制 LED。
    connect(localServer, &QLocalServer::newConnection, this, &MainWindow::acceptWorkerConnection); // 子进程连上本地服务时接收通信连接。

    // 工作子进程信号连接
    connect(workerProcess, &QProcess::started, this, [this]() {
        statusLabel->setText(QString::fromUtf8("工作子进程已启动，PID：%1").arg(workerProcess->processId()));
    });
    connect(workerProcess, QOverload<int, QProcess::ExitStatus>::of(&QProcess::finished), this, [this](int exitCode, QProcess::ExitStatus exitStatus) {
        const QString statusText = exitStatus == QProcess::NormalExit ? QString::fromUtf8("正常结束") : QString::fromUtf8("被强制结束");
        if (exitCode == 0 && progressBar->value() == 100) {
            statusLabel->setText(QString::fromUtf8("文件统计完成"));
        } else {
            statusLabel->setText(QString::fromUtf8("子进程%1，退出码：%2").arg(statusText).arg(exitCode));
        }
        logEdit->append(QString::fromUtf8("主进程：子进程退出，退出码：%1").arg(exitCode));
        startButton->setEnabled(!filePathEdit->text().isEmpty());
        chooseButton->setEnabled(true);
        stopButton->setEnabled(false);
        localServer->close();
        QLocalServer::removeServer(serverName);
    });
    connect(workerProcess, &QProcess::errorOccurred, this, [this](QProcess::ProcessError error) {
        Q_UNUSED(error);
        statusLabel->setText(QString::fromUtf8("子进程启动或运行失败"));
        logEdit->append(workerProcess->errorString());
        startButton->setEnabled(!filePathEdit->text().isEmpty());
        chooseButton->setEnabled(true);
        stopButton->setEnabled(false);
        localServer->close();
        QLocalServer::removeServer(serverName);
    });

    // 相机子进程信号连接
    connect(cameraProcess, &QProcess::started, this, [this]() {
        cameraStatusLabel->setText(QString::fromUtf8("相机子进程已启动，PID：%1").arg(cameraProcess->processId()));
        openCameraButton->setEnabled(false);
        takePhotoButton->setEnabled(true);
    });
    connect(cameraProcess, QOverload<int, QProcess::ExitStatus>::of(&QProcess::finished), this, [this](int exitCode, QProcess::ExitStatus exitStatus) {
        const QString statusText = exitStatus == QProcess::NormalExit ? QString::fromUtf8("正常退出") : QString::fromUtf8("被强制结束");
        const QString errorText = QString::fromLocal8Bit(cameraProcess->readAllStandardError()).trimmed();
        const QString outputText = QString::fromLocal8Bit(cameraProcess->readAllStandardOutput()).trimmed();
        if (!errorText.isEmpty()) {
            const QString message = QString::fromUtf8("相机子进程退出并报错：%1").arg(errorText.right(260));
            cameraStatusLabel->setText(message);
            if (!cameraHasFrame) {
                cameraPreviewLabel->setText(message);
            }
        } else if (!outputText.isEmpty()) {
            const QString message = QString::fromUtf8("相机子进程输出：%1").arg(outputText.right(260));
            cameraStatusLabel->setText(message);
            if (!cameraHasFrame) {
                cameraPreviewLabel->setText(message);
            }
        } else if (!cameraLastMessage.isEmpty()) {
            const QString message = (exitCode == 0 && !cameraHadError) ? cameraLastMessage : QString::fromUtf8("相机子进程退出码 %1：%2").arg(exitCode).arg(cameraLastMessage);
            cameraStatusLabel->setText(message);
            if (!cameraHasFrame) {
                cameraPreviewLabel->setText(message);
            }
        } else {
            const QString message = QString::fromUtf8("相机子进程已退出：%1，退出码：%2").arg(statusText).arg(exitCode);
            cameraStatusLabel->setText(message);
            if (!cameraHasFrame) {
                cameraPreviewLabel->setText(message);
            }
        }
        openCameraButton->setEnabled(true);
        takePhotoButton->setEnabled(false);
    });
    connect(cameraProcess, &QProcess::errorOccurred, this, [this](QProcess::ProcessError error) {
        Q_UNUSED(error);
        const QString message = QString::fromUtf8("相机子进程启动失败：%1").arg(cameraProcess->errorString());
        cameraHadError = true;
        cameraLastMessage = message;
        cameraStatusLabel->setText(message);
        cameraPreviewLabel->setText(message);
        openCameraButton->setEnabled(true);
        takePhotoButton->setEnabled(false);
    });
    connect(cameraProcess, &QProcess::readyReadStandardError, this, [this]() {
        cameraReceivedOutput = true;
        const QString text = QString::fromLocal8Bit(cameraProcess->readAllStandardError()).trimmed();
        if (!text.isEmpty()) {
            const QString message = QString::fromUtf8("相机子进程错误：%1").arg(text.right(260));
            cameraHadError = true;
            cameraLastMessage = message;
            cameraStatusLabel->setText(message);
            if (!cameraHasFrame) {
                cameraPreviewLabel->setText(message);
            }
        }
    });
    connect(cameraProcess, &QProcess::readyReadStandardOutput, this, [this]() {
        cameraReceivedOutput = true;
        cameraOutputBuffer += QString::fromLocal8Bit(cameraProcess->readAllStandardOutput());
        int newlineIndex = cameraOutputBuffer.indexOf('\n');
        while (newlineIndex != -1) {
            const QString line = cameraOutputBuffer.left(newlineIndex).trimmed();
            cameraOutputBuffer.remove(0, newlineIndex + 1);
            if (!line.isEmpty()) {
                handleCameraLine(line);
            }
            newlineIndex = cameraOutputBuffer.indexOf('\n');
        }
    });

    // ========== 初始状态 ==========
    updateClock(); // 立即刷新一次顶部时间。
    loadBrightness(); // 程序启动时读取当前屏幕亮度。
    cameraStatusLabel->setText(QString::fromUtf8("点击“启动相机”会打开独立相机子进程。")); // 提示用户相机现在由独立子进程负责。
    clockTimer->start(1000); // 每 1 秒刷新一次顶部时间。
    keyLedTimer->stop(); // 暂停 KEY0 和 LED 轮询，避免 /dev/keyled 驱动阻塞主界面线程。
    qDebug() << "key LED polling disabled to keep UI responsive"; // 打印提示，说明当前版本先保证界面响应。
    showHomePage(); // 程序启动后默认显示 iPad 主屏。
}

MainWindow::~MainWindow() // 定义 MainWindow 析构函数。
{
    if (cameraProcess->state() != QProcess::NotRunning) { // 如果窗口关闭时相机子进程还在运行。
        cameraProcess->kill(); // 直接结束相机子进程。
        cameraProcess->waitForFinished(1000); // 最多等待 1 秒。
    }
    if (workerProcess->state() != QProcess::NotRunning) { // 如果窗口关闭时子进程还在运行。
        workerProcess->kill(); // 强制结束子进程。
        workerProcess->waitForFinished(1000); // 最多等待 1 秒。
    }
    localServer->close(); // 关闭本地通信服务。
    QLocalServer::removeServer(serverName); // 删除可能残留的本地通信服务名。
}

void MainWindow::showHomePage() // 定义切换到 iPad 主屏的函数。
{
    if (gameTimer != nullptr && gameTimer->isActive()) { // 如果小游戏正在运行。
        finishGame(); // 离开小游戏页时结束本局。
    }
    pageStack->setCurrentIndex(0); // 把页面切换容器切换到主屏。
}

void MainWindow::showStatsPage() // 定义切换到文件统计应用页的函数。
{
    pageStack->setCurrentIndex(1); // 把页面切换容器切换到文件统计应用页。
}

void MainWindow::showCameraPage() // 定义切换到相机应用页的函数。
{
    pageStack->setCurrentIndex(2); // 把页面切换容器切换到相机应用页。
}

void MainWindow::showSettingsPage() // 定义切换到设置应用页的函数。
{
    pageStack->setCurrentIndex(3); // 把页面切换容器切换到设置应用页。
    loadBrightness(); // 每次进入设置页时重新读取一次当前系统亮度。
}

void MainWindow::showGamePage() // 定义切换到小游戏应用页的函数。
{
    pageStack->setCurrentIndex(4); // 把页面切换容器切换到小游戏应用页。
}

void MainWindow::showLockPage() // 定义切换到桌面锁屏页的函数。
{
    if (gameTimer != nullptr && gameTimer->isActive()) { // 如果锁屏前小游戏正在运行。
        finishGame(); // 锁屏时结束小游戏。
    }
    lockPasswordEdit->clear(); // 清空上一次输入的锁屏密码。
    lockStatusLabel->setText(QString::fromUtf8("请输入密码解锁桌面")); // 重置锁屏页状态提示。
    updateClock(); // 立即刷新锁屏页时间和日期。
    pageStack->setCurrentIndex(5); // 把页面切换容器切换到锁屏页。
    lockPasswordEdit->setFocus(); // 把输入焦点放到密码框。
}

void MainWindow::updateClock() // 定义更新顶部时间的函数。
{
    timeLabel->setText(QDateTime::currentDateTime().toString(QStringLiteral("hh:mm"))); // 把当前时间按小时分钟格式显示到顶部状态栏。
    if (lockTimeLabel != nullptr) { // 如果锁屏页时间标签已经创建。
        lockTimeLabel->setText(QDateTime::currentDateTime().toString(QStringLiteral("hh:mm"))); // 把当前时间同步显示到锁屏页。
    }
    if (lockDateLabel != nullptr) { // 如果锁屏页日期标签已经创建。
        lockDateLabel->setText(QDateTime::currentDateTime().toString(QStringLiteral("MM月dd日 dddd"))); // 把当前日期同步显示到锁屏页。
    }
}

void MainWindow::toggleLedState() // 定义手动切换 LED 开关状态的函数。
{ // toggleLedState 函数体开始。
    const bool nextLedOn = !ledOn; // 计算点击后 LED 应该切换到的新状态。
    const QByteArray data = nextLedOn ? QByteArray("1") : QByteArray("0"); // 根据新状态生成写入 /dev/keyled 的控制数据。
    if (!writeKeyLedDevice(data)) { // 如果写入 /dev/keyled 失败。
        qDebug() << "manual LED toggle failed"; // 打印 LED 手动切换失败提示。
        return; // 直接返回，避免界面显示和实际设备状态不一致。
    } // LED 写入失败判断结束。
    ledOn = nextLedOn; // 写入成功后保存新的 LED 状态。
    if (ledControlButton != nullptr) { // 如果主屏 LED 控制按钮已经创建。
        ledControlButton->setText(ledOn ? QString::fromUtf8("LED\n打开") : QString::fromUtf8("LED\n关闭")); // 根据 LED 状态更新按钮文字。
    } // LED 控制按钮存在判断结束。
    qDebug() << (ledOn ? "manual LED on" : "manual LED off"); // 打印 LED 手动切换后的状态。
} // toggleLedState 函数体结束。

bool MainWindow::writeKeyLedDevice(const QByteArray &data) // 定义向 /dev/keyled 写入 LED 控制数据的函数。
{ // writeKeyLedDevice 函数体开始。
#ifdef Q_OS_LINUX // 如果当前运行在 Linux 目标板环境。
    const int fd = ::open("/dev/keyled", O_WRONLY | O_NONBLOCK); // 以非阻塞只写方式打开 KEY0 和 LED 设备节点。
    if (fd < 0) { // 如果打开设备节点失败。
        qDebug() << "open /dev/keyled for write failed, errno:" << errno; // 打印打开设备节点失败的 errno。
        return false; // 返回 false，表示写入设备失败。
    } // 打开设备节点失败判断结束。
    const ssize_t written = ::write(fd, data.constData(), size_t(data.size())); // 把 LED 控制数据非阻塞写入 /dev/keyled。
    ::close(fd); // 关闭 KEY0 和 LED 设备节点文件描述符。
    if (written != data.size()) { // 如果实际写入长度和期望长度不一致。
        qDebug() << "write /dev/keyled failed, errno:" << errno; // 打印写入设备节点失败的 errno。
        return false; // 返回 false，表示写入设备失败。
    } // 写入长度判断结束。
    return true; // 返回 true，表示写入流程完成。
#else // 如果当前不是 Linux 目标板环境。
    Q_UNUSED(data); // 标记 data 在非 Linux 平台未使用，避免编译器警告。
    return false; // 返回 false，表示当前平台没有 /dev/keyled。
#endif // /dev/keyled 写入平台判断结束。
} // writeKeyLedDevice 函数体结束。

QByteArray MainWindow::readKeyLedDevice() // 定义从 /dev/keyled 读取 KEY0 当前状态的函数。
{ // readKeyLedDevice 函数体开始。
#ifdef Q_OS_LINUX // 如果当前运行在 Linux 目标板环境。
    const int fd = ::open("/dev/keyled", O_RDONLY | O_NONBLOCK); // 以非阻塞只读方式打开 KEY0 和 LED 设备节点。
    if (fd < 0) { // 如果打开设备节点失败。
        qDebug() << "open /dev/keyled for read failed, errno:" << errno; // 打印打开设备节点失败的 errno。
        return QByteArray(); // 返回空字节数组，表示读取设备失败。
    } // 打开设备节点失败判断结束。
    char buffer[16] = {0}; // 创建小缓冲区，用来接收 KEY0 状态文本。
    const ssize_t bytesRead = ::read(fd, buffer, sizeof(buffer) - 1); // 非阻塞读取 KEY0 当前状态。
    ::close(fd); // 关闭 KEY0 和 LED 设备节点文件描述符。
    if (bytesRead <= 0) { // 如果没有读到有效数据。
        return QByteArray(); // 返回空字节数组，避免阻塞或错误影响界面。
    } // 读取结果为空判断结束。
    return QByteArray(buffer, int(bytesRead)).trimmed(); // 返回去掉首尾空白后的 KEY0 状态数据。
#else // 如果当前不是 Linux 目标板环境。
    return QByteArray(); // 返回空字节数组，表示当前平台没有 /dev/keyled。
#endif // /dev/keyled 读取平台判断结束。
} // readKeyLedDevice 函数体结束。

void MainWindow::updateKeyLedState() // 定义定时同步 KEY0 和 LED 状态的函数。
{ // updateKeyLedState 函数体开始。
    QByteArray keyState = readKeyLedDevice(); // 从 /dev/keyled 读取 KEY0 当前状态。
    if (keyState.isEmpty()) { // 如果读取结果为空，说明设备暂时不可用或读取失败。
        return; // 直接返回，避免把无效状态写回 LED。
    } // 空状态判断结束。
    bool keyPressed = (keyState == "1"); // 把设备返回的 "1" 解释为 KEY0 已按下。
    if (keyPressed != lastKeyPressed) { // 如果当前按键状态和上一次记录不同。
        lastKeyPressed = keyPressed; // 更新上一次按键状态记录。
        if (keyPressed) { // 如果 KEY0 当前处于按下状态。
            qDebug() << "KEY0 pressed, LED on"; // 打印 KEY0 按下并点亮 LED 的调试信息。
            writeKeyLedDevice("1"); // 向 /dev/keyled 写入 1，让 LED 点亮。
        } else { // 如果 KEY0 当前处于松开状态。
            qDebug() << "KEY0 released, LED off"; // 打印 KEY0 松开并关闭 LED 的调试信息。
            writeKeyLedDevice("0"); // 向 /dev/keyled 写入 0，让 LED 熄灭。
        } // KEY0 按下状态判断结束。
    } // 按键状态变化判断结束。
} // updateKeyLedState 函数体结束。
