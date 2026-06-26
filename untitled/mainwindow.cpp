#include "mainwindow.h" // 引入 MainWindow 类声明。
#include <QCoreApplication> // 引入应用程序路径相关功能。
#include <QDateTime> // 引入日期时间类，用来显示顶部时间。
#include <QDir> // 引入目录类，用来查找 Linux 背光设备目录。
#include <QFile> // 引入文件类，用来读写 Linux 背光亮度文件。
#include <QFileDialog> // 引入文件选择对话框。
#include <QFrame> // 引入框架控件类，用来制作 iPad 风格区域。
#include <QGridLayout> // 引入网格布局类，用来摆放主屏应用图标。
#include <QHBoxLayout> // 引入水平布局类。
#include <QLabel> // 引入文本标签控件。
#include <QLineEdit> // 引入单行输入框控件。
#include <QLocalServer> // 引入本地通信服务类。
#include <QLocalSocket> // 引入本地通信连接类。
#include <QProcess> // 引入 Qt 进程管理类。
#include <QProgressBar> // 引入进度条控件。
#include <QPushButton> // 引入按钮控件。
#include <QPixmap> // 引入图片显示类，用来把相机子进程采集到的图片显示到界面。
#include <QRandomGenerator> // 引入随机数生成器，用来随机选择小游戏目标格子。
#include <QSlider> // 引入滑块控件，用来调节屏幕亮度。
#include <QStackedWidget> // 引入堆叠页面容器控件。
#include <QString> // 引入 Qt 字符串类。
#include <QStringList> // 引入 Qt 字符串列表类。
#include <QTextEdit> // 引入多行文本框控件。
#include <QTimer> // 引入定时器类，用来刷新顶部时间。
#include <QUuid> // 引入唯一 ID 工具类，用来生成通信服务名。
#include <QVBoxLayout> // 引入垂直布局类。
#include <QWidget> // 引入基础窗口控件类。

MainWindow::MainWindow(QWidget *parent) // 定义 MainWindow 构造函数，parent 是父窗口指针。
    : QMainWindow(parent), // 调用 QMainWindow 的构造函数。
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
{ // 构造函数函数体开始。
    resize(800, 480); // 设置窗口初始尺寸为 i.MX6ULL 常见 800x480 屏幕尺寸。
    setMinimumSize(800, 480); // 设置最小尺寸，避免触摸控件被压缩得太小。
    setWindowTitle(QString::fromUtf8("iPad 风格界面")); // 设置窗口标题为“iPad 风格界面”。
    QWidget *centralWidget = new QWidget(this); // 创建中心控件，并把主窗口作为父对象。
    QVBoxLayout *rootLayout = new QVBoxLayout(centralWidget); // 创建根垂直布局，并安装到中心控件上。
    QFrame *statusBar = new QFrame(centralWidget); // 创建顶部 iPad 状态栏。
    QHBoxLayout *statusLayout = new QHBoxLayout(statusBar); // 创建状态栏水平布局。
    QLabel *deviceLabel = new QLabel(QString::fromUtf8("i.MX6ULL"), statusBar); // 创建左侧设备名称标签。
    QLabel *signalLabel = new QLabel(QString::fromUtf8("Wi-Fi  100%"), statusBar); // 创建右侧网络和电量标签。
    QPushButton *lockTopButton = new QPushButton(QString::fromUtf8("锁屏"), statusBar); // 创建顶部状态栏锁屏按钮。
    pageStack = new QStackedWidget(centralWidget); // 创建页面切换容器，用来切换主屏和应用页。
    QWidget *homePage = new QWidget(pageStack); // 创建 iPad 主屏页面。
    QVBoxLayout *homeLayout = new QVBoxLayout(homePage); // 创建主屏垂直布局。
    QLabel *homeDateLabel = new QLabel(QDateTime::currentDateTime().toString(QStringLiteral("MM月dd日 dddd")), homePage); // 创建主屏日期标签。
    QGridLayout *iconGrid = new QGridLayout(); // 创建主屏应用图标网格布局。
    QPushButton *statsIcon = new QPushButton(QString::fromUtf8("文件\n统计"), homePage); // 创建文件统计应用图标按钮。
    QPushButton *cameraIcon = new QPushButton(QString::fromUtf8("相机\n拍照"), homePage); // 创建相机拍照应用图标按钮。
    QPushButton *settingIcon = new QPushButton(QString::fromUtf8("设置"), homePage); // 创建设置应用图标按钮。
    QPushButton *gameIcon = new QPushButton(QString::fromUtf8("小游戏"), homePage); // 创建小游戏应用图标按钮。
    QPushButton *lockIcon = new QPushButton(QString::fromUtf8("锁屏"), homePage); // 创建桌面锁屏应用图标按钮。
    QFrame *dockFrame = new QFrame(homePage); // 创建底部 Dock 区域。
    QHBoxLayout *dockLayout = new QHBoxLayout(dockFrame); // 创建 Dock 水平布局。
    QPushButton *dockStatsButton = new QPushButton(QString::fromUtf8("文件统计"), dockFrame); // 创建 Dock 中的文件统计快捷按钮。
    QPushButton *dockCameraButton = new QPushButton(QString::fromUtf8("相机"), dockFrame); // 创建 Dock 中的相机快捷按钮。
    QPushButton *dockSettingsButton = new QPushButton(QString::fromUtf8("设置"), dockFrame); // 创建 Dock 中的设置快捷按钮。
    QPushButton *dockGameButton = new QPushButton(QString::fromUtf8("小游戏"), dockFrame); // 创建 Dock 中的小游戏快捷按钮。
    QWidget *statsPage = new QWidget(pageStack); // 创建文件统计应用页面。
    QVBoxLayout *statsLayout = new QVBoxLayout(statsPage); // 创建文件统计应用页垂直布局。
    QFrame *appPanel = new QFrame(statsPage); // 创建白色应用面板，模拟 iPad 应用窗口。
    QVBoxLayout *appLayout = new QVBoxLayout(appPanel); // 创建应用面板垂直布局。
    QHBoxLayout *appHeaderLayout = new QHBoxLayout(); // 创建应用页标题栏水平布局。
    QLabel *appTitleLabel = new QLabel(QString::fromUtf8("文件统计"), appPanel); // 创建应用页标题标签。
    QHBoxLayout *fileLayout = new QHBoxLayout(); // 创建文件选择区域水平布局。
    QHBoxLayout *buttonLayout = new QHBoxLayout(); // 创建操作按钮区域水平布局。
    QLabel *fileLabel = new QLabel(QString::fromUtf8("文件"), appPanel); // 创建文件路径说明标签。
    filePathEdit = new QLineEdit(appPanel); // 创建文件路径显示框。
    chooseButton = new QPushButton(QString::fromUtf8("选择"), appPanel); // 创建“选择”按钮。
    statusLabel = new QLabel(QString::fromUtf8("请选择文本文件，然后开始统计"), appPanel); // 创建任务状态标签。
    resultLabel = new QLabel(QString::fromUtf8("结果：未开始"), appPanel); // 创建结果显示标签。
    progressBar = new QProgressBar(appPanel); // 创建进度条控件。
    logEdit = new QTextEdit(appPanel); // 创建日志显示框。
    startButton = new QPushButton(QString::fromUtf8("开始统计"), appPanel); // 创建“开始统计”按钮。
    stopButton = new QPushButton(QString::fromUtf8("取消任务"), appPanel); // 创建“取消任务”按钮。
    backButton = new QPushButton(QString::fromUtf8("返回"), appPanel); // 创建应用页返回主屏按钮。
    QWidget *cameraPage = new QWidget(pageStack); // 创建相机应用页面。
    QVBoxLayout *cameraLayout = new QVBoxLayout(cameraPage); // 创建相机应用页垂直布局。
    QFrame *cameraPanel = new QFrame(cameraPage); // 创建相机页白色面板。
    QVBoxLayout *cameraPanelLayout = new QVBoxLayout(cameraPanel); // 创建相机页面板垂直布局。
    QHBoxLayout *cameraHeaderLayout = new QHBoxLayout(); // 创建相机页标题栏水平布局。
    QLabel *cameraTitleLabel = new QLabel(QString::fromUtf8("相机"), cameraPanel); // 创建相机页标题标签。
    cameraBackButton = new QPushButton(QString::fromUtf8("返回"), cameraPanel); // 创建相机页返回主屏按钮。
    QLabel *cameraHeaderSpacer = new QLabel(cameraPanel); // 创建相机页标题栏右侧占位控件。
    QHBoxLayout *cameraControlLayout = new QHBoxLayout(); // 创建相机控制区水平布局。
    QPushButton *cameraProcessButton = new QPushButton(QString::fromUtf8("启动相机子进程"), cameraPanel); // 创建可点击的相机子进程启动按钮。
    cameraPreviewLabel = new QLabel(QString::fromUtf8("启动后这里显示子进程采集到的画面"), cameraPanel); // 创建主界面相机画面显示标签。
    openCameraButton = new QPushButton(QString::fromUtf8("启动相机"), cameraPanel); // 创建启动相机子进程按钮。
    takePhotoButton = new QPushButton(QString::fromUtf8("关闭相机"), cameraPanel); // 创建关闭相机子进程按钮。
    cameraStatusLabel = new QLabel(QString::fromUtf8("相机未启动，主界面不会直接打开摄像头。"), cameraPanel); // 创建相机进程状态提示标签。
    QWidget *settingsPage = new QWidget(pageStack); // 创建设置应用页面。
    QVBoxLayout *settingsLayout = new QVBoxLayout(settingsPage); // 创建设置应用页垂直布局。
    QFrame *settingsPanel = new QFrame(settingsPage); // 创建设置页白色面板。
    QVBoxLayout *settingsPanelLayout = new QVBoxLayout(settingsPanel); // 创建设置页面板垂直布局。
    QHBoxLayout *settingsHeaderLayout = new QHBoxLayout(); // 创建设置页标题栏水平布局。
    QLabel *settingsTitleLabel = new QLabel(QString::fromUtf8("设置"), settingsPanel); // 创建设置页标题标签。
    settingsBackButton = new QPushButton(QString::fromUtf8("返回"), settingsPanel); // 创建设置页返回主屏按钮。
    QLabel *settingsHeaderSpacer = new QLabel(settingsPanel); // 创建设置页标题栏右侧占位控件。
    QLabel *brightnessTitleLabel = new QLabel(QString::fromUtf8("屏幕亮度"), settingsPanel); // 创建亮度设置标题标签。
    brightnessSlider = new QSlider(Qt::Horizontal, settingsPanel); // 创建水平亮度滑块。
    brightnessValueLabel = new QLabel(QString::fromUtf8("亮度：--%"), settingsPanel); // 创建亮度百分比显示标签。
    brightnessStatusLabel = new QLabel(QString::fromUtf8("正在读取背光设备..."), settingsPanel); // 创建亮度状态提示标签。
    QLabel *brightnessHintLabel = new QLabel(QString::fromUtf8("i.MX6ULL 上通过 /sys/class/backlight 写入亮度；如果失败，请检查运行权限。"), settingsPanel); // 创建亮度设置说明标签。
    QWidget *gamePage = new QWidget(pageStack); // 创建小游戏应用页面。
    QVBoxLayout *gameLayout = new QVBoxLayout(gamePage); // 创建小游戏应用页垂直布局。
    QFrame *gamePanel = new QFrame(gamePage); // 创建小游戏页白色面板。
    QVBoxLayout *gamePanelLayout = new QVBoxLayout(gamePanel); // 创建小游戏面板垂直布局。
    QHBoxLayout *gameHeaderLayout = new QHBoxLayout(); // 创建小游戏标题栏水平布局。
    QLabel *gameTitleLabel = new QLabel(QString::fromUtf8("点亮格子"), gamePanel); // 创建小游戏标题标签。
    gameBackButton = new QPushButton(QString::fromUtf8("返回"), gamePanel); // 创建小游戏页返回主屏按钮。
    QLabel *gameHeaderSpacer = new QLabel(gamePanel); // 创建小游戏标题栏右侧占位控件。
    QHBoxLayout *gameInfoLayout = new QHBoxLayout(); // 创建小游戏分数和时间信息布局。
    gameScoreLabel = new QLabel(QString::fromUtf8("分数：0"), gamePanel); // 创建小游戏分数显示标签。
    gameTimeLabel = new QLabel(QString::fromUtf8("时间：30"), gamePanel); // 创建小游戏倒计时显示标签。
    gameStartButton = new QPushButton(QString::fromUtf8("开始"), gamePanel); // 创建小游戏开始按钮。
    QGridLayout *gameGridLayout = new QGridLayout(); // 创建小游戏格子网格布局。
    gameStatusLabel = new QLabel(QString::fromUtf8("点击开始，追踪亮起的格子。"), gamePanel); // 创建小游戏状态提示标签。
    QWidget *lockPage = new QWidget(pageStack); // 创建桌面锁屏页面。
    QVBoxLayout *lockLayout = new QVBoxLayout(lockPage); // 创建锁屏页垂直布局。
    QLabel *lockTitleLabel = new QLabel(QString::fromUtf8("桌面已锁定"), lockPage); // 创建锁屏页标题标签。
    lockTimeLabel = new QLabel(lockPage); // 创建锁屏页大号时间标签。
    lockDateLabel = new QLabel(lockPage); // 创建锁屏页日期标签。
    lockPasswordEdit = new QLineEdit(lockPage); // 创建锁屏页密码输入框。
    QPushButton *unlockButton = new QPushButton(QString::fromUtf8("解锁"), lockPage); // 创建锁屏页解锁按钮。
    QGridLayout *lockKeypadLayout = new QGridLayout(); // 创建锁屏页触摸数字键盘布局。
    lockStatusLabel = new QLabel(QString::fromUtf8("请输入密码解锁桌面"), lockPage); // 创建锁屏页状态提示标签。
    workerProcess = new QProcess(this); // 创建 QProcess 对象，用来启动和管理工作子进程。
    cameraProcess = new QProcess(this); // 创建 QProcess 对象，用来启动和管理相机子进程。
    localServer = new QLocalServer(this); // 创建本地通信服务对象，用来接收子进程连接。
    clockTimer = new QTimer(this); // 创建顶部时钟刷新定时器。
    gameTimer = new QTimer(this); // 创建小游戏倒计时定时器。
    centralWidget->setObjectName(QStringLiteral("wallpaper")); // 给中心控件设置对象名，方便作为壁纸背景设置样式。
    statusBar->setObjectName(QStringLiteral("statusBar")); // 给顶部状态栏设置对象名，方便样式表单独控制。
    dockFrame->setObjectName(QStringLiteral("dockFrame")); // 给 Dock 设置对象名，方便样式表单独控制。
    lockPage->setObjectName(QStringLiteral("lockPage")); // 给锁屏页设置对象名，方便单独设置锁屏背景。
    appPanel->setObjectName(QStringLiteral("appPanel")); // 给应用面板设置对象名，方便样式表单独控制。
    cameraPanel->setObjectName(QStringLiteral("appPanel")); // 让相机页面板复用应用面板的圆角白色样式。
    settingsPanel->setObjectName(QStringLiteral("appPanel")); // 让设置页面板复用应用面板的圆角白色样式。
    gamePanel->setObjectName(QStringLiteral("appPanel")); // 让小游戏页面板复用应用面板的圆角白色样式。
    centralWidget->setStyleSheet(QString::fromUtf8("QWidget#wallpaper{background:#dce9f7;color:#18202a;font-family:Microsoft YaHei,Arial;}QFrame#statusBar{background:#eef5fc;border:0;}QFrame#dockFrame{background:#f8fbff;border:1px solid #c7d5e6;border-radius:20px;}QFrame#appPanel{background:#f8fbff;border:1px solid #c7d5e6;border-radius:16px;}QPushButton{background:#ffffff;border:1px solid #b9c8d8;border-radius:10px;padding:8px;font-size:18px;}QPushButton:pressed{background:#dbeafe;}QPushButton:disabled{color:#8995a3;background:#edf2f7;}QLineEdit{background:#ffffff;border:1px solid #b7c6d6;border-radius:8px;padding:8px;font-size:16px;}QTextEdit{background:#ffffff;border:1px solid #b7c6d6;border-radius:8px;font-size:14px;}QProgressBar{border:1px solid #93a4b5;border-radius:8px;text-align:center;height:24px;background:#ffffff;}QProgressBar::chunk{background:#34c759;border-radius:7px;}")); // 设置轻量纯色 iPad 风格样式，避免 i.MX6ULL 绘制半透明和渐变时卡顿。
    rootLayout->setContentsMargins(0, 0, 0, 0); // 去掉根布局外边距，让界面贴合屏幕边缘。
    rootLayout->setSpacing(0); // 去掉根布局间距，让状态栏和内容区域自然连接。
    statusBar->setFixedHeight(32); // 设置 iPad 风格状态栏高度为 32 像素。
    statusLayout->setContentsMargins(24, 0, 24, 0); // 设置状态栏左右边距。
    deviceLabel->setStyleSheet(QStringLiteral("background:transparent;font-size:15px;font-weight:bold;")); // 设置设备名称标签样式。
    timeLabel = new QLabel(statusBar); // 创建状态栏中间时间标签。
    timeLabel->setAlignment(Qt::AlignCenter); // 设置时间标签居中。
    timeLabel->setStyleSheet(QStringLiteral("background:transparent;font-size:15px;font-weight:bold;")); // 设置时间标签样式。
    signalLabel->setAlignment(Qt::AlignRight | Qt::AlignVCenter); // 设置网络电量标签右对齐。
    signalLabel->setStyleSheet(QStringLiteral("background:transparent;font-size:15px;font-weight:bold;")); // 设置网络电量标签样式。
    lockTopButton->setFixedSize(70, 26); // 设置顶部锁屏按钮尺寸，避免占用过多状态栏空间。
    lockTopButton->setStyleSheet(QStringLiteral("QPushButton{background:#111827;color:white;border:0;border-radius:10px;font-size:13px;font-weight:bold;padding:0;}QPushButton:pressed{background:#374151;}")); // 设置顶部锁屏按钮为深色小按钮。
    statusLayout->addWidget(deviceLabel); // 把设备名称标签加入状态栏。
    statusLayout->addStretch(); // 在设备名称和时间之间加入弹性空白。
    statusLayout->addWidget(timeLabel); // 把时间标签加入状态栏。
    statusLayout->addStretch(); // 在时间和网络电量之间加入弹性空白。
    statusLayout->addWidget(signalLabel); // 把网络电量标签加入状态栏。
    statusLayout->addSpacing(10); // 在网络电量文字和锁屏按钮之间加入间距。
    statusLayout->addWidget(lockTopButton); // 把顶部锁屏按钮加入状态栏。
    homeLayout->setContentsMargins(46, 14, 46, 18); // 设置主屏内部边距，给图标和 Dock 留出空间。
    homeLayout->setSpacing(10); // 设置主屏控件间距。
    homeDateLabel->setAlignment(Qt::AlignCenter); // 设置主屏日期标签居中。
    homeDateLabel->setStyleSheet(QStringLiteral("background:transparent;font-size:20px;color:#314155;font-weight:bold;")); // 设置主屏日期标签样式。
    iconGrid->setHorizontalSpacing(34); // 设置应用图标横向间距。
    iconGrid->setVerticalSpacing(18); // 设置应用图标纵向间距。
    statsIcon->setFixedSize(118, 92); // 设置文件统计图标按钮尺寸，适合 800x480 触摸屏。
    cameraIcon->setFixedSize(118, 92); // 设置相机图标按钮尺寸，适合 800x480 触摸屏。
    settingIcon->setFixedSize(118, 92); // 设置设置图标按钮尺寸，适合 800x480 触摸屏。
    gameIcon->setFixedSize(118, 92); // 设置小游戏图标按钮尺寸，适合 800x480 触摸屏。
    lockIcon->setFixedSize(118, 92); // 设置锁屏图标按钮尺寸，适合 800x480 触摸屏。
    statsIcon->setStyleSheet(QStringLiteral("QPushButton{background:#34c759;color:white;border:0;border-radius:22px;font-size:20px;font-weight:bold;}QPushButton:pressed{background:#30b653;}")); // 设置文件统计图标为纯色圆角图标，降低嵌入式绘制开销。
    cameraIcon->setStyleSheet(QStringLiteral("QPushButton{background:#0a84ff;color:white;border:0;border-radius:22px;font-size:20px;font-weight:bold;}QPushButton:pressed{background:#0874df;}")); // 设置相机图标为纯蓝色圆角图标。
    settingIcon->setStyleSheet(QStringLiteral("QPushButton{background:#6b7280;color:white;border:0;border-radius:22px;font-size:20px;font-weight:bold;}QPushButton:pressed{background:#555d6b;}")); // 设置设置图标为纯灰色圆角图标。
    gameIcon->setStyleSheet(QStringLiteral("QPushButton{background:#ff2d55;color:white;border:0;border-radius:22px;font-size:20px;font-weight:bold;}QPushButton:pressed{background:#d92549;}")); // 设置小游戏图标为亮红色圆角图标。
    lockIcon->setStyleSheet(QStringLiteral("QPushButton{background:#111827;color:white;border:0;border-radius:22px;font-size:20px;font-weight:bold;}QPushButton:pressed{background:#374151;}")); // 设置锁屏图标为深色圆角图标。
    cameraIcon->setEnabled(true); // 启用相机图标，让用户进入拍照应用页面。
    settingIcon->setEnabled(true); // 启用设置图标，让用户进入屏幕亮度设置页面。
    gameIcon->setEnabled(true); // 启用小游戏图标，让用户进入小游戏页面。
    lockIcon->setEnabled(true); // 启用锁屏图标，让用户进入锁屏页面。
    iconGrid->addWidget(statsIcon, 0, 0, Qt::AlignCenter); // 把文件统计图标放到第一行第一列。
    iconGrid->addWidget(cameraIcon, 0, 1, Qt::AlignCenter); // 把相机图标放到第一行第二列。
    iconGrid->addWidget(settingIcon, 0, 2, Qt::AlignCenter); // 把设置图标放到第一行第三列。
    iconGrid->addWidget(gameIcon, 0, 3, Qt::AlignCenter); // 把小游戏图标放到第一行第四列。
    iconGrid->addWidget(lockIcon, 1, 0, Qt::AlignCenter); // 把锁屏图标放到第二行第一列。
    dockFrame->setFixedHeight(78); // 设置底部 Dock 高度。
    dockFrame->setMaximumWidth(720); // 设置 Dock 最大宽度，让四个快捷按钮像 iPad Dock 一样居中。
    dockLayout->setContentsMargins(18, 10, 18, 10); // 设置 Dock 内部边距。
    dockLayout->setSpacing(16); // 设置 Dock 按钮间距。
    dockStatsButton->setMinimumSize(130, 52); // 设置 Dock 文件统计按钮尺寸。
    dockCameraButton->setMinimumSize(130, 52); // 设置 Dock 相机按钮尺寸。
    dockSettingsButton->setMinimumSize(130, 52); // 设置 Dock 设置按钮尺寸。
    dockGameButton->setMinimumSize(130, 52); // 设置 Dock 小游戏按钮尺寸。
    dockStatsButton->setStyleSheet(QStringLiteral("QPushButton{background:#ffffff;border:0;border-radius:16px;font-size:18px;font-weight:bold;}QPushButton:pressed{background:#e5f0ff;}")); // 设置 Dock 文件统计按钮样式。
    dockCameraButton->setStyleSheet(QStringLiteral("QPushButton{background:#ffffff;border:0;border-radius:16px;font-size:18px;font-weight:bold;}QPushButton:pressed{background:#e5f0ff;}")); // 设置 Dock 相机按钮样式。
    dockSettingsButton->setStyleSheet(QStringLiteral("QPushButton{background:#ffffff;border:0;border-radius:16px;font-size:18px;font-weight:bold;}")); // 设置 Dock 设置按钮样式。
    dockGameButton->setStyleSheet(QStringLiteral("QPushButton{background:#ffffff;border:0;border-radius:16px;font-size:18px;font-weight:bold;}QPushButton:pressed{background:#ffe4ec;}")); // 设置 Dock 小游戏按钮样式。
    dockSettingsButton->setEnabled(true); // 启用 Dock 设置按钮，让用户快速进入设置页面。
    dockGameButton->setEnabled(true); // 启用 Dock 小游戏按钮，让用户快速进入小游戏页面。
    dockLayout->addWidget(dockStatsButton); // 把文件统计快捷按钮加入 Dock。
    dockLayout->addWidget(dockCameraButton); // 把相机快捷按钮加入 Dock。
    dockLayout->addWidget(dockSettingsButton); // 把设置快捷按钮加入 Dock。
    dockLayout->addWidget(dockGameButton); // 把小游戏快捷按钮加入 Dock。
    homeLayout->addWidget(homeDateLabel); // 把主屏日期标签加入主屏布局。
    homeLayout->addSpacing(10); // 在日期和图标网格之间加入间距。
    homeLayout->addLayout(iconGrid); // 把应用图标网格加入主屏布局。
    homeLayout->addStretch(); // 在图标网格和 Dock 之间加入弹性空白。
    homeLayout->addWidget(dockFrame, 0, Qt::AlignHCenter); // 把 Dock 居中放到主屏底部。
    statsLayout->setContentsMargins(34, 18, 34, 22); // 设置应用页外边距，露出壁纸边缘。
    appPanel->setMinimumHeight(390); // 设置应用面板最小高度，接近 iPad 应用窗口。
    appLayout->setContentsMargins(18, 14, 18, 18); // 设置应用面板内部边距。
    appLayout->setSpacing(10); // 设置应用面板控件间距。
    backButton->setFixedSize(88, 38); // 设置返回按钮尺寸，方便触摸。
    backButton->setStyleSheet(QStringLiteral("QPushButton{background:#eef6ff;color:#0a84ff;border:0;border-radius:12px;font-size:17px;font-weight:bold;}QPushButton:pressed{background:#dbeafe;}")); // 设置返回按钮为 iPad 风格蓝色文字按钮。
    appTitleLabel->setAlignment(Qt::AlignCenter); // 设置应用标题居中。
    appTitleLabel->setStyleSheet(QStringLiteral("background:transparent;font-size:22px;font-weight:bold;")); // 设置应用标题样式。
    QLabel *headerSpacer = new QLabel(appPanel); // 创建标题栏右侧占位控件，让标题保持居中。
    headerSpacer->setFixedSize(88, 38); // 设置右侧占位控件尺寸与返回按钮一致。
    headerSpacer->setStyleSheet(QStringLiteral("background:transparent;")); // 设置右侧占位控件透明。
    appHeaderLayout->addWidget(backButton); // 把返回按钮加入应用标题栏。
    appHeaderLayout->addWidget(appTitleLabel, 1); // 把应用标题加入标题栏并占用中间空间。
    appHeaderLayout->addWidget(headerSpacer); // 把右侧占位控件加入标题栏。
    filePathEdit->setReadOnly(true); // 设置文件路径输入框只读，避免用户手动输入错误路径。
    filePathEdit->setMinimumHeight(40); // 设置文件路径输入框高度，方便触摸屏查看。
    chooseButton->setMinimumHeight(42); // 设置选择按钮高度，方便手指点击。
    chooseButton->setMinimumWidth(90); // 设置选择按钮宽度，方便手指点击。
    statusLabel->setAlignment(Qt::AlignCenter); // 设置状态文字水平和垂直居中。
    statusLabel->setWordWrap(true); // 允许状态文字自动换行。
    statusLabel->setStyleSheet(QStringLiteral("font-size:17px;background:transparent;")); // 设置状态文字样式。
    resultLabel->setWordWrap(true); // 允许结果文字自动换行。
    resultLabel->setStyleSheet(QStringLiteral("font-size:15px;background:transparent;")); // 设置结果文字样式。
    progressBar->setRange(0, 100); // 设置进度条范围为 0 到 100。
    progressBar->setValue(0); // 设置进度条初始值为 0。
    logEdit->setReadOnly(true); // 设置日志框只读，避免用户误改日志内容。
    logEdit->setMinimumHeight(132); // 设置日志框最小高度，适配 800x480 屏幕。
    startButton->setMinimumHeight(42); // 设置开始统计按钮高度，方便手指点击。
    stopButton->setMinimumHeight(42); // 设置取消任务按钮高度，方便手指点击。
    startButton->setEnabled(false); // 初始还没有选择文件，所以禁用开始统计按钮。
    stopButton->setEnabled(false); // 初始没有任务运行，所以禁用取消任务按钮。
    fileLayout->addWidget(fileLabel); // 把文件说明标签加入文件选择布局。
    fileLayout->addWidget(filePathEdit, 1); // 把文件路径显示框加入文件选择布局，并让它占用剩余宽度。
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
    cameraLayout->setContentsMargins(34, 18, 34, 22); // 设置相机页外边距，露出 iPad 风格壁纸边缘。
    cameraPanel->setMinimumHeight(398); // 设置相机面板最小高度，让预览区域更接近 iPad 相机应用。
    cameraPanelLayout->setContentsMargins(14, 12, 14, 14); // 设置相机面板内部边距，减少拥挤感。
    cameraPanelLayout->setSpacing(8); // 设置相机面板内部控件间距。
    cameraBackButton->setFixedSize(88, 38); // 设置相机页返回按钮尺寸，方便触摸。
    cameraBackButton->setStyleSheet(QStringLiteral("QPushButton{background:#eef6ff;color:#0a84ff;border:0;border-radius:12px;font-size:17px;font-weight:bold;}QPushButton:pressed{background:#dbeafe;}")); // 设置相机页返回按钮样式。
    cameraTitleLabel->setAlignment(Qt::AlignCenter); // 设置相机页标题居中。
    cameraTitleLabel->setStyleSheet(QStringLiteral("background:transparent;font-size:22px;font-weight:bold;")); // 设置相机页标题样式。
    cameraHeaderSpacer->setFixedSize(88, 38); // 设置相机页标题栏右侧占位控件尺寸。
    cameraHeaderSpacer->setStyleSheet(QStringLiteral("background:transparent;")); // 设置相机页标题栏右侧占位控件透明。
    cameraProcessButton->setMinimumHeight(44); // 设置相机子进程启动按钮高度，保持触摸界面排版稳定。
    cameraProcessButton->setStyleSheet(QStringLiteral("QPushButton{background:#e8f2ff;border:1px solid #b8d7ff;border-radius:14px;font-size:18px;font-weight:bold;color:#0a4f9c;}QPushButton:pressed{background:#d6eaff;}")); // 设置相机子进程启动按钮为浅蓝色提示块。
    cameraPreviewLabel->setMinimumHeight(210); // 设置主界面相机画面显示区域高度。
    cameraPreviewLabel->setAlignment(Qt::AlignCenter); // 设置主界面相机画面内容居中。
    cameraPreviewLabel->setWordWrap(true); // 允许主界面相机画面提示文字自动换行。
    cameraPreviewLabel->setScaledContents(false); // 不强制拉伸图片，避免画面比例变形。
    cameraPreviewLabel->setStyleSheet(QStringLiteral("background:#05070a;color:#f8fafc;border:2px solid #101820;border-radius:14px;font-size:22px;font-weight:bold;")); // 设置主界面相机画面区域为黑色取景框风格。
    openCameraButton->setMinimumHeight(44); // 设置启动相机按钮高度，方便触摸。
    takePhotoButton->setMinimumHeight(44); // 设置关闭相机按钮高度，方便触摸。
    takePhotoButton->setEnabled(false); // 初始还没有相机子进程，所以禁用关闭按钮。
    cameraStatusLabel->setAlignment(Qt::AlignCenter); // 设置相机状态提示居中。
    cameraStatusLabel->setWordWrap(true); // 允许相机状态提示自动换行。
    cameraStatusLabel->setStyleSheet(QStringLiteral("background:transparent;font-size:16px;color:#314155;")); // 设置相机状态提示样式。
    cameraHeaderLayout->addWidget(cameraBackButton); // 把相机页返回按钮加入标题栏。
    cameraHeaderLayout->addWidget(cameraTitleLabel, 1); // 把相机页标题加入标题栏并占用中间空间。
    cameraHeaderLayout->addWidget(cameraHeaderSpacer); // 把相机页标题栏右侧占位控件加入标题栏。
    cameraControlLayout->addWidget(cameraProcessButton, 1); // 把相机子进程启动按钮加入相机控制区并占用剩余宽度。
    cameraControlLayout->addWidget(openCameraButton); // 把启动相机按钮加入相机控制区。
    cameraControlLayout->addWidget(takePhotoButton); // 把关闭相机按钮加入相机控制区。
    cameraPanelLayout->addLayout(cameraHeaderLayout); // 把相机标题栏加入相机面板。
    cameraPanelLayout->addWidget(cameraPreviewLabel, 1); // 把主界面相机画面显示区域加入相机面板并占用主要空间。
    cameraPanelLayout->addWidget(cameraStatusLabel); // 把相机状态提示放在取景框下方。
    cameraPanelLayout->addLayout(cameraControlLayout); // 把相机进程控制区放在底部，形成相机 App 操作栏。
    cameraLayout->addWidget(cameraPanel); // 把相机面板加入相机应用页。
    settingsLayout->setContentsMargins(34, 18, 34, 22); // 设置设置页外边距，露出 iPad 风格壁纸边缘。
    settingsPanel->setMinimumHeight(390); // 设置设置面板最小高度，让它和文件统计应用页保持一致。
    settingsPanelLayout->setContentsMargins(22, 16, 22, 22); // 设置设置面板内部边距。
    settingsPanelLayout->setSpacing(18); // 设置设置面板内部控件间距。
    settingsBackButton->setFixedSize(88, 38); // 设置设置页返回按钮尺寸，方便触摸。
    settingsBackButton->setStyleSheet(QStringLiteral("QPushButton{background:#eef6ff;color:#0a84ff;border:0;border-radius:12px;font-size:17px;font-weight:bold;}QPushButton:pressed{background:#dbeafe;}")); // 设置设置页返回按钮样式。
    settingsTitleLabel->setAlignment(Qt::AlignCenter); // 设置设置页标题居中。
    settingsTitleLabel->setStyleSheet(QStringLiteral("background:transparent;font-size:22px;font-weight:bold;")); // 设置设置页标题样式。
    settingsHeaderSpacer->setFixedSize(88, 38); // 设置设置页标题栏右侧占位控件尺寸。
    settingsHeaderSpacer->setStyleSheet(QStringLiteral("background:transparent;")); // 设置设置页标题栏占位控件透明。
    brightnessTitleLabel->setStyleSheet(QStringLiteral("background:transparent;font-size:20px;font-weight:bold;")); // 设置亮度标题标签样式。
    brightnessSlider->setRange(5, 100); // 设置亮度滑块范围为 5% 到 100%，避免误滑到黑屏。
    brightnessSlider->setSingleStep(5); // 设置键盘或步进操作时每次改变 5%。
    brightnessSlider->setPageStep(10); // 设置页面步进操作时每次改变 10%。
    brightnessSlider->setMinimumHeight(48); // 设置滑块高度，方便触摸屏手指操作。
    brightnessSlider->setStyleSheet(QStringLiteral("QSlider::groove:horizontal{height:10px;background:#d5dbe3;border-radius:5px;}QSlider::sub-page:horizontal{background:#0a84ff;border-radius:5px;}QSlider::handle:horizontal{background:white;border:1px solid #8aa0b8;width:34px;margin:-13px 0;border-radius:17px;}")); // 设置亮度滑块为较大的触摸友好样式。
    brightnessValueLabel->setAlignment(Qt::AlignCenter); // 设置亮度百分比标签居中。
    brightnessValueLabel->setStyleSheet(QStringLiteral("background:transparent;font-size:28px;font-weight:bold;color:#0a84ff;")); // 设置亮度百分比标签样式。
    brightnessStatusLabel->setWordWrap(true); // 允许亮度状态提示自动换行。
    brightnessStatusLabel->setStyleSheet(QStringLiteral("background:transparent;font-size:16px;color:#314155;")); // 设置亮度状态提示样式。
    brightnessHintLabel->setWordWrap(true); // 允许亮度说明文字自动换行。
    brightnessHintLabel->setStyleSheet(QStringLiteral("background:transparent;font-size:14px;color:#6b7280;")); // 设置亮度说明文字样式。
    settingsHeaderLayout->addWidget(settingsBackButton); // 把设置页返回按钮加入标题栏。
    settingsHeaderLayout->addWidget(settingsTitleLabel, 1); // 把设置页标题加入标题栏并占用中间空间。
    settingsHeaderLayout->addWidget(settingsHeaderSpacer); // 把设置页标题栏右侧占位控件加入标题栏。
    settingsPanelLayout->addLayout(settingsHeaderLayout); // 把设置页标题栏加入设置面板。
    settingsPanelLayout->addWidget(brightnessTitleLabel); // 把亮度标题加入设置面板。
    settingsPanelLayout->addWidget(brightnessValueLabel); // 把亮度百分比标签加入设置面板。
    settingsPanelLayout->addWidget(brightnessSlider); // 把亮度滑块加入设置面板。
    settingsPanelLayout->addWidget(brightnessStatusLabel); // 把亮度状态提示加入设置面板。
    settingsPanelLayout->addWidget(brightnessHintLabel); // 把亮度说明文字加入设置面板。
    settingsPanelLayout->addStretch(); // 在设置面板底部加入弹性空白。
    gameLayout->setContentsMargins(34, 18, 34, 22); // 设置小游戏页外边距，露出 iPad 风格壁纸边缘。
    gamePanel->setMinimumHeight(390); // 设置小游戏面板最小高度，让页面适配 800x480 屏幕。
    gamePanelLayout->setContentsMargins(18, 14, 18, 18); // 设置小游戏面板内部边距。
    gamePanelLayout->setSpacing(8); // 设置小游戏面板内部控件间距。
    gameBackButton->setFixedSize(88, 38); // 设置小游戏页返回按钮尺寸，方便触摸。
    gameBackButton->setStyleSheet(QStringLiteral("QPushButton{background:#eef6ff;color:#0a84ff;border:0;border-radius:12px;font-size:17px;font-weight:bold;}QPushButton:pressed{background:#dbeafe;}")); // 设置小游戏页返回按钮样式。
    gameTitleLabel->setAlignment(Qt::AlignCenter); // 设置小游戏标题居中。
    gameTitleLabel->setStyleSheet(QStringLiteral("background:transparent;font-size:22px;font-weight:bold;")); // 设置小游戏标题样式。
    gameHeaderSpacer->setFixedSize(88, 38); // 设置小游戏标题栏右侧占位控件尺寸。
    gameHeaderSpacer->setStyleSheet(QStringLiteral("background:transparent;")); // 设置小游戏标题栏右侧占位控件透明。
    gameScoreLabel->setAlignment(Qt::AlignCenter); // 设置小游戏分数标签居中。
    gameScoreLabel->setStyleSheet(QStringLiteral("background:transparent;font-size:20px;font-weight:bold;color:#1f2937;")); // 设置小游戏分数标签样式。
    gameTimeLabel->setAlignment(Qt::AlignCenter); // 设置小游戏时间标签居中。
    gameTimeLabel->setStyleSheet(QStringLiteral("background:transparent;font-size:20px;font-weight:bold;color:#1f2937;")); // 设置小游戏时间标签样式。
    gameStartButton->setFixedSize(112, 44); // 设置小游戏开始按钮尺寸，方便触摸。
    gameStartButton->setStyleSheet(QStringLiteral("QPushButton{background:#ff2d55;color:white;border:0;border-radius:14px;font-size:18px;font-weight:bold;}QPushButton:pressed{background:#d92549;}QPushButton:disabled{background:#f1a6b6;color:white;}")); // 设置小游戏开始按钮样式。
    gameGridLayout->setContentsMargins(0, 0, 0, 0); // 去掉小游戏格子网格外边距。
    gameGridLayout->setHorizontalSpacing(12); // 设置小游戏格子横向间距。
    gameGridLayout->setVerticalSpacing(12); // 设置小游戏格子纵向间距。
    gameStatusLabel->setAlignment(Qt::AlignCenter); // 设置小游戏状态提示居中。
    gameStatusLabel->setWordWrap(true); // 允许小游戏状态提示自动换行。
    gameStatusLabel->setStyleSheet(QStringLiteral("background:transparent;font-size:16px;color:#314155;")); // 设置小游戏状态提示样式。
    for (int index = 0; index < 12; ++index) { // 遍历创建 12 个小游戏格子。
        QPushButton *tileButton = new QPushButton(QString(), gamePanel); // 创建一个小游戏格子按钮。
        tileButton->setFixedSize(96, 56); // 设置小游戏格子尺寸，适合手指点击。
        tileButton->setEnabled(false); // 游戏未开始时禁用格子按钮。
        tileButton->setStyleSheet(QStringLiteral("QPushButton{background:#edf2f7;border:1px solid #cbd5e1;border-radius:14px;font-size:20px;font-weight:bold;color:#1f2937;}QPushButton:pressed{background:#dbeafe;}QPushButton:disabled{background:#edf2f7;color:#94a3b8;}")); // 设置小游戏普通格子样式。
        gameButtons.append(tileButton); // 把当前格子按钮保存到小游戏按钮列表。
        gameGridLayout->addWidget(tileButton, index / 4, index % 4); // 把当前格子放到 4 列网格中的对应位置。
        connect(tileButton, &QPushButton::clicked, this, [this, index]() { // 点击当前格子时执行这个匿名函数。
            handleGameTile(index); // 把当前格子索引交给小游戏点击处理函数。
        }); // 小游戏格子点击信号连接结束。
    } // 小游戏格子创建循环结束。
    gameHeaderLayout->addWidget(gameBackButton); // 把小游戏返回按钮加入标题栏。
    gameHeaderLayout->addWidget(gameTitleLabel, 1); // 把小游戏标题加入标题栏并占用中间空间。
    gameHeaderLayout->addWidget(gameHeaderSpacer); // 把小游戏标题栏右侧占位控件加入标题栏。
    gameInfoLayout->addWidget(gameScoreLabel); // 把小游戏分数标签加入信息栏。
    gameInfoLayout->addWidget(gameTimeLabel); // 把小游戏倒计时标签加入信息栏。
    gameInfoLayout->addWidget(gameStartButton); // 把小游戏开始按钮加入信息栏。
    gamePanelLayout->addLayout(gameHeaderLayout); // 把小游戏标题栏加入小游戏面板。
    gamePanelLayout->addLayout(gameInfoLayout); // 把小游戏信息栏加入小游戏面板。
    gamePanelLayout->addLayout(gameGridLayout, 1); // 把小游戏格子网格加入小游戏面板并占用主要空间。
    gamePanelLayout->addWidget(gameStatusLabel); // 把小游戏状态提示加入小游戏面板底部。
    gameLayout->addWidget(gamePanel); // 把小游戏面板加入小游戏应用页。
    lockPage->setStyleSheet(QStringLiteral("QWidget#lockPage{background:#111827;color:white;}QLabel{background:transparent;color:white;}QLineEdit{background:white;color:#111827;border:0;border-radius:10px;padding:8px;font-size:20px;}QPushButton{background:#0a84ff;color:white;border:0;border-radius:12px;font-size:18px;font-weight:bold;padding:6px;}QPushButton:pressed{background:#0874df;}")); // 设置锁屏页深色背景和解锁控件样式。
    lockLayout->setContentsMargins(32, 12, 32, 14); // 设置锁屏页内边距，给数字键盘留出空间。
    lockLayout->setSpacing(6); // 设置锁屏页控件间距，避免 800x480 屏幕放不下。
    lockTitleLabel->setAlignment(Qt::AlignCenter); // 设置锁屏标题居中。
    lockTitleLabel->setStyleSheet(QStringLiteral("font-size:20px;font-weight:bold;")); // 设置锁屏标题字体样式。
    lockTimeLabel->setAlignment(Qt::AlignCenter); // 设置锁屏时间居中。
    lockTimeLabel->setStyleSheet(QStringLiteral("font-size:50px;font-weight:bold;")); // 设置锁屏时间为大号字体。
    lockDateLabel->setAlignment(Qt::AlignCenter); // 设置锁屏日期居中。
    lockDateLabel->setStyleSheet(QStringLiteral("font-size:18px;color:#d1d5db;")); // 设置锁屏日期字体样式。
    lockPasswordEdit->setFixedWidth(280); // 设置锁屏密码输入框宽度。
    lockPasswordEdit->setEchoMode(QLineEdit::Password); // 设置密码输入框隐藏输入内容。
    lockPasswordEdit->setAlignment(Qt::AlignCenter); // 设置密码输入内容居中。
    lockPasswordEdit->setPlaceholderText(QString::fromUtf8("输入密码")); // 设置密码输入框占位提示。
    unlockButton->setFixedWidth(280); // 设置解锁按钮宽度与密码框一致。
    unlockButton->setFixedHeight(38); // 设置解锁按钮高度，避免锁屏页过高。
    lockKeypadLayout->setHorizontalSpacing(8); // 设置锁屏数字键盘横向间距。
    lockKeypadLayout->setVerticalSpacing(6); // 设置锁屏数字键盘纵向间距。
    lockKeypadLayout->setContentsMargins(0, 0, 0, 0); // 去掉锁屏数字键盘外边距。
    lockKeypadLayout->setAlignment(Qt::AlignHCenter); // 让锁屏数字键盘整体水平居中。
    const QStringList lockKeyTexts = QStringList() << QStringLiteral("1") << QStringLiteral("2") << QStringLiteral("3") << QStringLiteral("4") << QStringLiteral("5") << QStringLiteral("6") << QStringLiteral("7") << QStringLiteral("8") << QStringLiteral("9") << QString::fromUtf8("清空") << QStringLiteral("0") << QString::fromUtf8("删除"); // 准备锁屏数字键盘按钮文字。
    for (int index = 0; index < lockKeyTexts.size(); ++index) { // 遍历创建锁屏数字键盘按钮。
        const QString keyText = lockKeyTexts.at(index); // 读取当前数字键盘按钮文字。
        QPushButton *keyButton = new QPushButton(keyText, lockPage); // 创建一个锁屏数字键盘按钮。
        keyButton->setFixedSize(78, 34); // 设置锁屏数字键盘按钮尺寸，适合触摸点击。
        keyButton->setStyleSheet(QStringLiteral("QPushButton{background:#1f2937;color:white;border:1px solid #4b5563;border-radius:10px;font-size:18px;font-weight:bold;padding:0;}QPushButton:pressed{background:#374151;}")); // 设置锁屏数字键盘按钮样式。
        lockKeypadLayout->addWidget(keyButton, index / 3, index % 3); // 把当前按钮放入三列数字键盘布局。
        connect(keyButton, &QPushButton::clicked, this, [this, keyText]() { // 点击数字键盘按钮时执行这个匿名函数。
            if (keyText == QString::fromUtf8("清空")) { // 如果点击的是清空按钮。
                lockPasswordEdit->clear(); // 清空当前锁屏密码输入。
                return; // 清空后直接返回。
            } // 清空按钮判断结束。
            if (keyText == QString::fromUtf8("删除")) { // 如果点击的是删除按钮。
                QString text = lockPasswordEdit->text(); // 读取当前锁屏密码文本。
                text.chop(1); // 删除当前密码文本最后一个字符。
                lockPasswordEdit->setText(text); // 把删除后的密码文本写回输入框。
                return; // 删除后直接返回。
            } // 删除按钮判断结束。
            lockPasswordEdit->setText(lockPasswordEdit->text() + keyText); // 把点击的数字追加到密码输入框。
        }); // 锁屏数字键盘按钮点击信号连接结束。
    } // 锁屏数字键盘按钮创建循环结束。
    lockStatusLabel->setAlignment(Qt::AlignCenter); // 设置锁屏状态提示居中。
    lockStatusLabel->setWordWrap(true); // 允许锁屏状态提示自动换行。
    lockStatusLabel->setStyleSheet(QStringLiteral("font-size:16px;color:#d1d5db;")); // 设置锁屏状态提示字体样式。
    lockLayout->addStretch(); // 在锁屏页顶部加入弹性空白，让内容垂直居中。
    lockLayout->addWidget(lockTitleLabel); // 把锁屏标题加入锁屏页。
    lockLayout->addWidget(lockTimeLabel); // 把锁屏大号时间加入锁屏页。
    lockLayout->addWidget(lockDateLabel); // 把锁屏日期加入锁屏页。
    lockLayout->addSpacing(6); // 在日期和密码框之间加入间距。
    lockLayout->addWidget(lockPasswordEdit, 0, Qt::AlignHCenter); // 把密码输入框居中加入锁屏页。
    lockLayout->addLayout(lockKeypadLayout); // 把触摸数字键盘加入锁屏页。
    lockLayout->addWidget(unlockButton, 0, Qt::AlignHCenter); // 把解锁按钮居中加入锁屏页。
    lockLayout->addWidget(lockStatusLabel); // 把锁屏状态提示加入锁屏页。
    lockLayout->addStretch(); // 在锁屏页底部加入弹性空白，让内容垂直居中。
    settingsLayout->addWidget(settingsPanel); // 把设置面板加入设置页。
    statsLayout->addWidget(appPanel); // 把应用面板加入文件统计应用页。
    pageStack->addWidget(homePage); // 把 iPad 主屏加入页面切换容器。
    pageStack->addWidget(statsPage); // 把文件统计应用页加入页面切换容器。
    pageStack->addWidget(cameraPage); // 把相机应用页加入页面切换容器。
    pageStack->addWidget(settingsPage); // 把设置应用页加入页面切换容器。
    pageStack->addWidget(gamePage); // 把小游戏应用页加入页面切换容器。
    pageStack->addWidget(lockPage); // 把锁屏页加入页面切换容器。
    rootLayout->addWidget(statusBar); // 把顶部状态栏加入根布局。
    rootLayout->addWidget(pageStack, 1); // 把页面切换容器加入根布局，并占用剩余高度。
    setCentralWidget(centralWidget); // 把中心控件设置为主窗口的主要显示区域。
    workerProcess->setProcessChannelMode(QProcess::SeparateChannels); // 设置工作子进程标准输出和标准错误分开，便于后续扩展调试。
    cameraProcess->setProcessChannelMode(QProcess::SeparateChannels); // 单独读取相机子进程输出，方便把启动失败原因显示到主界面。
    connect(statsIcon, &QPushButton::clicked, this, &MainWindow::showStatsPage); // 点击主屏文件统计图标时打开文件统计应用。
    connect(dockStatsButton, &QPushButton::clicked, this, &MainWindow::showStatsPage); // 点击 Dock 文件统计按钮时打开文件统计应用。
    connect(cameraIcon, &QPushButton::clicked, this, &MainWindow::showCameraPage); // 点击主屏相机图标时打开相机应用。
    connect(dockCameraButton, &QPushButton::clicked, this, &MainWindow::showCameraPage); // 点击 Dock 相机按钮时打开相机应用。
    connect(settingIcon, &QPushButton::clicked, this, &MainWindow::showSettingsPage); // 点击主屏设置图标时打开设置应用。
    connect(dockSettingsButton, &QPushButton::clicked, this, &MainWindow::showSettingsPage); // 点击 Dock 设置按钮时打开设置应用。
    connect(gameIcon, &QPushButton::clicked, this, &MainWindow::showGamePage); // 点击主屏小游戏图标时打开小游戏应用。
    connect(dockGameButton, &QPushButton::clicked, this, &MainWindow::showGamePage); // 点击 Dock 小游戏按钮时打开小游戏应用。
    connect(lockIcon, &QPushButton::clicked, this, &MainWindow::showLockPage); // 点击主屏锁屏图标时进入锁屏页面。
    connect(lockTopButton, &QPushButton::clicked, this, &MainWindow::showLockPage); // 点击顶部锁屏按钮时进入锁屏页面。
    connect(backButton, &QPushButton::clicked, this, &MainWindow::showHomePage); // 点击返回按钮时回到 iPad 主屏。
    connect(cameraBackButton, &QPushButton::clicked, this, &MainWindow::showHomePage); // 点击相机页返回按钮时回到 iPad 主屏。
    connect(settingsBackButton, &QPushButton::clicked, this, &MainWindow::showHomePage); // 点击设置页返回按钮时回到 iPad 主屏。
    connect(gameBackButton, &QPushButton::clicked, this, &MainWindow::showHomePage); // 点击小游戏页返回按钮时回到 iPad 主屏。
    connect(gameStartButton, &QPushButton::clicked, this, &MainWindow::startGame); // 点击小游戏开始按钮时启动一局游戏。
    connect(gameTimer, &QTimer::timeout, this, &MainWindow::updateGameCountdown); // 小游戏定时器超时时更新倒计时。
    connect(unlockButton, &QPushButton::clicked, this, &MainWindow::tryUnlock); // 点击解锁按钮时校验锁屏密码。
    connect(lockPasswordEdit, &QLineEdit::returnPressed, this, &MainWindow::tryUnlock); // 在密码框按回车时校验锁屏密码。
    connect(openCameraButton, &QPushButton::clicked, this, &MainWindow::startCameraProcess); // 点击启动相机按钮时启动独立相机子进程。
    connect(cameraProcessButton, &QPushButton::clicked, this, &MainWindow::startCameraProcess); // 点击相机子进程大按钮时也启动独立相机子进程。
    connect(takePhotoButton, &QPushButton::clicked, this, &MainWindow::stopCameraProcess); // 点击关闭相机按钮时请求独立相机子进程退出。
    connect(brightnessSlider, &QSlider::valueChanged, this, &MainWindow::applyBrightness); // 亮度滑块变化时立即应用屏幕亮度。
    connect(chooseButton, &QPushButton::clicked, this, &MainWindow::chooseInputFile); // 点击选择文件按钮时打开文件选择对话框。
    connect(startButton, &QPushButton::clicked, this, &MainWindow::startWorkerProcess); // 点击开始统计按钮时启动工作子进程。
    connect(stopButton, &QPushButton::clicked, this, &MainWindow::stopWorkerProcess); // 点击取消任务按钮时停止工作子进程。
    connect(localServer, &QLocalServer::newConnection, this, &MainWindow::acceptWorkerConnection); // 子进程连上本地服务时接收通信连接。
    connect(clockTimer, &QTimer::timeout, this, &MainWindow::updateClock); // 定时器超时时刷新顶部时间。
    connect(workerProcess, &QProcess::started, this, [this]() { // 工作子进程成功启动后执行这个匿名函数。
        statusLabel->setText(QString::fromUtf8("工作子进程已启动，PID：%1").arg(workerProcess->processId())); // 在状态标签显示子进程 PID。
    }); // 子进程启动信号连接结束。
    connect(workerProcess, QOverload<int, QProcess::ExitStatus>::of(&QProcess::finished), this, [this](int exitCode, QProcess::ExitStatus exitStatus) { // 子进程结束后执行这个匿名函数。
        const QString statusText = exitStatus == QProcess::NormalExit ? QString::fromUtf8("正常结束") : QString::fromUtf8("被强制结束"); // 根据退出状态生成状态文字。
        if (exitCode == 0 && progressBar->value() == 100) { // 如果子进程正常退出并且进度已经到 100。
            statusLabel->setText(QString::fromUtf8("文件统计完成")); // 在状态标签显示任务完成。
        } else { // 如果子进程不是完整完成。
            statusLabel->setText(QString::fromUtf8("子进程%1，退出码：%2").arg(statusText).arg(exitCode)); // 在状态标签显示退出状态和退出码。
        } // 子进程结束状态判断结束。
        logEdit->append(QString::fromUtf8("主进程：子进程退出，退出码：%1").arg(exitCode)); // 把子进程退出码追加到日志框。
        startButton->setEnabled(!filePathEdit->text().isEmpty()); // 子进程结束后，如果已经选择文件，就重新启用开始按钮。
        chooseButton->setEnabled(true); // 子进程结束后重新启用选择文件按钮。
        stopButton->setEnabled(false); // 子进程结束后禁用取消任务按钮。
        localServer->close(); // 子进程结束后关闭本地通信服务。
        QLocalServer::removeServer(serverName); // 删除可能残留的本地通信服务名。
    }); // 子进程结束信号连接结束。
    connect(workerProcess, &QProcess::errorOccurred, this, [this](QProcess::ProcessError error) { // 子进程发生错误时执行这个匿名函数。
        Q_UNUSED(error); // 标记 error 当前没有使用，避免编译警告。
        statusLabel->setText(QString::fromUtf8("子进程启动或运行失败")); // 在状态标签显示子进程失败。
        logEdit->append(workerProcess->errorString()); // 把子进程错误原因追加到日志框。
        startButton->setEnabled(!filePathEdit->text().isEmpty()); // 出错后如果已经选择文件，就重新启用开始按钮。
        chooseButton->setEnabled(true); // 出错后重新启用选择文件按钮。
        stopButton->setEnabled(false); // 出错后禁用取消任务按钮。
        localServer->close(); // 出错后关闭本地通信服务。
        QLocalServer::removeServer(serverName); // 删除可能残留的本地通信服务名。
    }); // 错误信号连接结束。
    connect(cameraProcess, &QProcess::started, this, [this]() { // 相机子进程成功启动后执行这个匿名函数。
        cameraStatusLabel->setText(QString::fromUtf8("相机子进程已启动，PID：%1").arg(cameraProcess->processId())); // 在相机页显示相机子进程 PID。
        openCameraButton->setEnabled(false); // 相机子进程运行时禁用启动按钮，防止重复启动。
        takePhotoButton->setEnabled(true); // 相机子进程运行时启用关闭按钮。
    }); // 相机子进程启动信号连接结束。
    connect(cameraProcess, QOverload<int, QProcess::ExitStatus>::of(&QProcess::finished), this, [this](int exitCode, QProcess::ExitStatus exitStatus) { // 相机子进程结束后执行这个匿名函数。
        const QString statusText = exitStatus == QProcess::NormalExit ? QString::fromUtf8("正常退出") : QString::fromUtf8("被强制结束"); // 根据相机子进程退出状态生成提示文字。
        const QString errorText = QString::fromLocal8Bit(cameraProcess->readAllStandardError()).trimmed(); // 读取相机子进程退出前残留的标准错误。
        const QString outputText = QString::fromLocal8Bit(cameraProcess->readAllStandardOutput()).trimmed(); // 读取相机子进程退出前残留的标准输出。
        if (!errorText.isEmpty()) { // 如果相机子进程退出时留下了错误文本。
            const QString message = QString::fromUtf8("相机子进程退出并报错：%1").arg(errorText.right(260)); // 生成相机子进程退出错误提示。
            cameraStatusLabel->setText(message); // 优先显示相机子进程错误文本。
            if (!cameraHasFrame) { // 如果子进程退出前没有回传过画面。
                cameraPreviewLabel->setText(message); // 把退出错误同步显示到预览框。
            } // 子进程是否回传画面判断结束。
        } else if (!outputText.isEmpty()) { // 如果相机子进程没有错误但留下了普通输出。
            const QString message = QString::fromUtf8("相机子进程输出：%1").arg(outputText.right(260)); // 生成相机子进程退出输出提示。
            cameraStatusLabel->setText(message); // 显示相机子进程普通输出文本。
            if (!cameraHasFrame) { // 如果子进程退出前没有回传过画面。
                cameraPreviewLabel->setText(message); // 把退出输出同步显示到预览框。
            } // 子进程是否回传画面判断结束。
        } else if (!cameraLastMessage.isEmpty()) { // 如果标准输出已经被读取过但保存了最后一条诊断消息。
            const QString message = (exitCode == 0 && !cameraHadError) ? cameraLastMessage : QString::fromUtf8("相机子进程退出码 %1：%2").arg(exitCode).arg(cameraLastMessage); // 根据退出码、错误标记和最后诊断生成更具体的提示。
            cameraStatusLabel->setText(message); // 显示最后一条相机诊断消息。
            if (!cameraHasFrame) { // 如果子进程退出前没有回传过画面。
                cameraPreviewLabel->setText(message); // 把最后诊断同步显示到预览框。
            } // 子进程是否回传画面判断结束。
        } else { // 如果相机子进程没有留下任何输出。
            const QString message = QString::fromUtf8("相机子进程已退出：%1，退出码：%2").arg(statusText).arg(exitCode); // 生成相机子进程退出状态提示。
            cameraStatusLabel->setText(message); // 在相机页显示相机子进程退出状态。
            if (!cameraHasFrame) { // 如果子进程退出前没有回传过画面。
                cameraPreviewLabel->setText(message); // 把退出状态同步显示到预览框。
            } // 子进程是否回传画面判断结束。
        } // 相机子进程退出输出判断结束。
        openCameraButton->setEnabled(true); // 相机子进程结束后重新启用启动按钮。
        takePhotoButton->setEnabled(false); // 相机子进程结束后禁用关闭按钮。
    }); // 相机子进程结束信号连接结束。
    connect(cameraProcess, &QProcess::errorOccurred, this, [this](QProcess::ProcessError error) { // 相机子进程启动或运行出错时执行这个匿名函数。
        Q_UNUSED(error); // 标记 error 当前没有直接使用，避免编译警告。
        const QString message = QString::fromUtf8("相机子进程启动失败：%1").arg(cameraProcess->errorString()); // 生成相机子进程启动失败提示。
        cameraHadError = true; // 标记相机子进程本次运行已经出现错误。
        cameraLastMessage = message; // 保存当前启动失败提示，避免退出时被退出码覆盖。
        cameraStatusLabel->setText(message); // 在相机页显示相机子进程错误原因。
        cameraPreviewLabel->setText(message); // 在预览框里同步显示启动失败原因。
        openCameraButton->setEnabled(true); // 相机子进程出错后重新启用启动按钮。
        takePhotoButton->setEnabled(false); // 相机子进程出错后禁用关闭按钮。
    }); // 相机子进程错误信号连接结束。
    connect(cameraProcess, &QProcess::readyReadStandardError, this, [this]() { // 相机子进程标准错误有内容时执行这个匿名函数。
        cameraReceivedOutput = true; // 标记相机子进程已经有输出，说明进程至少运行到了错误输出阶段。
        const QString text = QString::fromLocal8Bit(cameraProcess->readAllStandardError()).trimmed(); // 读取相机子进程标准错误文本。
        if (!text.isEmpty()) { // 如果标准错误文本不是空内容。
            const QString message = QString::fromUtf8("相机子进程错误：%1").arg(text.right(260)); // 生成相机子进程标准错误提示。
            cameraHadError = true; // 标记相机子进程本次运行已经出现错误。
            cameraLastMessage = message; // 保存当前标准错误提示，避免退出时被退出码覆盖。
            cameraStatusLabel->setText(message); // 把相机子进程错误显示到相机页。
            if (!cameraHasFrame) { // 如果当前还没有收到任何相机画面。
                cameraPreviewLabel->setText(message); // 把错误也显示到黑色预览框里，避免用户只看到等待提示。
            } // 未收到相机画面判断结束。
        } // 标准错误文本为空判断结束。
    }); // 相机子进程标准错误读取连接结束。
    connect(cameraProcess, &QProcess::readyReadStandardOutput, this, [this]() { // 相机子进程标准输出有内容时执行这个匿名函数。
        cameraReceivedOutput = true; // 标记相机子进程已经输出了标准输出消息。
        cameraOutputBuffer += QString::fromLocal8Bit(cameraProcess->readAllStandardOutput()); // 读取相机子进程标准输出并追加到缓冲区。
        int newlineIndex = cameraOutputBuffer.indexOf('\n'); // 查找相机输出缓冲区里的第一处换行符。
        while (newlineIndex != -1) { // 只要相机输出缓冲区里还有完整的一行。
            const QString line = cameraOutputBuffer.left(newlineIndex).trimmed(); // 取出换行符前面的一整行并去掉首尾空白。
            cameraOutputBuffer.remove(0, newlineIndex + 1); // 从相机输出缓冲区删除已经处理过的一行。
            if (!line.isEmpty()) { // 如果这一行不是空字符串。
                handleCameraLine(line); // 交给相机子进程消息处理函数解析。
            } // 空行判断结束。
            newlineIndex = cameraOutputBuffer.indexOf('\n'); // 继续查找下一处换行符。
        } // 完整相机输出行处理循环结束。
    }); // 相机子进程标准输出读取连接结束。
    updateClock(); // 立即刷新一次顶部时间，避免刚打开界面时时间为空。
    loadBrightness(); // 程序启动时读取当前屏幕亮度，初始化设置页面滑块。
    cameraStatusLabel->setText(QString::fromUtf8("点击“启动相机”会打开独立相机子进程。")); // 提示用户相机现在由独立子进程负责。
    clockTimer->start(1000); // 每 1 秒刷新一次顶部时间。
    showHomePage(); // 程序启动后默认显示 iPad 主屏。
} // 构造函数函数体结束。

MainWindow::~MainWindow() // 定义 MainWindow 析构函数。
{ // 析构函数函数体开始。
    if (cameraProcess->state() != QProcess::NotRunning) { // 如果窗口关闭时相机子进程还在运行。
        cameraProcess->kill(); // 直接结束相机子进程，避免摄像头进程留在后台。
        cameraProcess->waitForFinished(1000); // 最多等待 1 秒，让系统回收相机子进程。
    } // 相机子进程清理判断结束。
    if (workerProcess->state() != QProcess::NotRunning) { // 如果窗口关闭时子进程还在运行。
        workerProcess->kill(); // 强制结束子进程，避免留下后台进程。
        workerProcess->waitForFinished(1000); // 最多等待 1 秒，让系统回收子进程。
    } // 子进程清理判断结束。
    localServer->close(); // 关闭本地通信服务。
    QLocalServer::removeServer(serverName); // 删除可能残留的本地通信服务名。
} // 析构函数函数体结束。

void MainWindow::showHomePage() // 定义切换到 iPad 主屏的函数。
{ // showHomePage 函数体开始。
    if (gameTimer != nullptr && gameTimer->isActive()) { // 如果小游戏正在运行。
        finishGame(); // 离开小游戏页时结束本局，避免后台继续倒计时。
    } // 小游戏后台倒计时判断结束。
    pageStack->setCurrentIndex(0); // 把页面切换容器切换到主屏。
} // showHomePage 函数体结束。

void MainWindow::showStatsPage() // 定义切换到文件统计应用页的函数。
{ // showStatsPage 函数体开始。
    pageStack->setCurrentIndex(1); // 把页面切换容器切换到文件统计应用页。
} // showStatsPage 函数体结束。

void MainWindow::showCameraPage() // 定义切换到相机应用页的函数。
{ // showCameraPage 函数体开始。
    pageStack->setCurrentIndex(2); // 把页面切换容器切换到相机应用页。
} // showCameraPage 函数体结束。

void MainWindow::showSettingsPage() // 定义切换到设置应用页的函数。
{ // showSettingsPage 函数体开始。
    pageStack->setCurrentIndex(3); // 把页面切换容器切换到设置应用页。
    loadBrightness(); // 每次进入设置页时重新读取一次当前系统亮度。
} // showSettingsPage 函数体结束。

void MainWindow::showGamePage() // 定义切换到小游戏应用页的函数。
{ // showGamePage 函数体开始。
    pageStack->setCurrentIndex(4); // 把页面切换容器切换到小游戏应用页。
} // showGamePage 函数体结束。

void MainWindow::showLockPage() // 定义切换到桌面锁屏页的函数。
{ // showLockPage 函数体开始。
    if (gameTimer != nullptr && gameTimer->isActive()) { // 如果锁屏前小游戏正在运行。
        finishGame(); // 锁屏时结束小游戏，避免后台继续倒计时。
    } // 小游戏运行状态判断结束。
    lockPasswordEdit->clear(); // 清空上一次输入的锁屏密码。
    lockStatusLabel->setText(QString::fromUtf8("请输入密码解锁桌面")); // 重置锁屏页状态提示。
    updateClock(); // 立即刷新锁屏页时间和日期。
    pageStack->setCurrentIndex(5); // 把页面切换容器切换到锁屏页。
    lockPasswordEdit->setFocus(); // 把输入焦点放到密码框，方便直接输入密码。
} // showLockPage 函数体结束。

void MainWindow::tryUnlock() // 定义尝试解锁桌面的函数。
{ // tryUnlock 函数体开始。
    if (lockPasswordEdit->text() == QStringLiteral("1234")) { // 如果用户输入的密码等于默认密码 1234。
        lockPasswordEdit->clear(); // 解锁成功后清空密码输入框。
        lockStatusLabel->setText(QString::fromUtf8("解锁成功")); // 更新锁屏页状态提示。
        showHomePage(); // 解锁成功后回到主屏页面。
        return; // 直接返回，避免继续执行错误提示逻辑。
    } // 锁屏密码正确判断结束。
    lockPasswordEdit->clear(); // 密码错误后清空密码输入框。
    lockStatusLabel->setText(QString::fromUtf8("密码错误，请重新输入。")); // 显示密码错误提示。
    lockPasswordEdit->setFocus(); // 把焦点重新放回密码输入框。
} // tryUnlock 函数体结束。

void MainWindow::startGame() // 定义开始小游戏的函数。
{ // startGame 函数体开始。
    gameScore = 0; // 把小游戏分数重置为 0。
    gameTimeLeft = 30; // 把小游戏倒计时重置为 30 秒。
    gameTargetIndex = -1; // 先把当前目标格子重置为无效索引。
    gameScoreLabel->setText(QString::fromUtf8("分数：0")); // 更新小游戏分数显示。
    gameTimeLabel->setText(QString::fromUtf8("时间：30")); // 更新小游戏倒计时显示。
    gameStatusLabel->setText(QString::fromUtf8("点击亮起的格子，30 秒内尽量拿高分。")); // 更新小游戏状态提示。
    gameStartButton->setEnabled(false); // 游戏进行中禁用开始按钮，避免重复开始。
    const QString normalStyle = QStringLiteral("QPushButton{background:#edf2f7;border:1px solid #cbd5e1;border-radius:14px;font-size:20px;font-weight:bold;color:#1f2937;}QPushButton:pressed{background:#dbeafe;}QPushButton:disabled{background:#edf2f7;color:#94a3b8;}"); // 准备小游戏普通格子样式。
    for (QPushButton *button : gameButtons) { // 遍历小游戏里的所有格子按钮。
        button->setText(QString()); // 清空格子按钮文字。
        button->setEnabled(true); // 启用格子按钮，让用户可以点击。
        button->setStyleSheet(normalStyle); // 把格子恢复成普通样式。
    } // 小游戏格子启用循环结束。
    gameTimer->start(1000); // 启动 1 秒一次的小游戏倒计时。
    moveGameTarget(); // 随机点亮第一个目标格子。
} // startGame 函数体结束。

void MainWindow::finishGame() // 定义结束小游戏的函数。
{ // finishGame 函数体开始。
    gameTimer->stop(); // 停止小游戏倒计时定时器。
    gameTargetIndex = -1; // 清空当前目标格子索引。
    const QString normalStyle = QStringLiteral("QPushButton{background:#edf2f7;border:1px solid #cbd5e1;border-radius:14px;font-size:20px;font-weight:bold;color:#1f2937;}QPushButton:pressed{background:#dbeafe;}QPushButton:disabled{background:#edf2f7;color:#94a3b8;}"); // 准备小游戏普通格子样式。
    for (QPushButton *button : gameButtons) { // 遍历小游戏里的所有格子按钮。
        button->setText(QString()); // 清空格子按钮文字。
        button->setEnabled(false); // 禁用格子按钮，避免结束后继续加分。
        button->setStyleSheet(normalStyle); // 把格子恢复成普通样式。
    } // 小游戏格子禁用循环结束。
    gameTimeLabel->setText(QString::fromUtf8("时间：0")); // 把倒计时显示固定为 0。
    gameStatusLabel->setText(QString::fromUtf8("游戏结束，最终分数：%1").arg(gameScore)); // 显示小游戏最终得分。
    gameStartButton->setEnabled(true); // 游戏结束后重新启用开始按钮。
} // finishGame 函数体结束。

void MainWindow::handleGameTile(int index) // 定义处理小游戏格子点击的函数。
{ // handleGameTile 函数体开始。
    if (!gameTimer->isActive()) { // 如果小游戏当前没有运行。
        return; // 直接返回，避免未开始时处理点击。
    } // 小游戏运行状态判断结束。
    if (index != gameTargetIndex) { // 如果用户点击的不是当前点亮格子。
        gameStatusLabel->setText(QString::fromUtf8("点错了，继续找亮起的格子。")); // 提示用户点击错了。
        return; // 直接返回，不改变分数。
    } // 小游戏点击目标判断结束。
    ++gameScore; // 点击正确后分数加一。
    gameScoreLabel->setText(QString::fromUtf8("分数：%1").arg(gameScore)); // 更新小游戏分数显示。
    gameStatusLabel->setText(QString::fromUtf8("命中！继续。")); // 提示用户本次点击正确。
    moveGameTarget(); // 移动下一个需要点击的目标格子。
} // handleGameTile 函数体结束。

void MainWindow::moveGameTarget() // 定义移动小游戏目标格子的函数。
{ // moveGameTarget 函数体开始。
    if (gameButtons.isEmpty()) { // 如果小游戏按钮列表异常为空。
        return; // 直接返回，避免随机数范围无效。
    } // 小游戏按钮列表为空判断结束。
    const QString normalStyle = QStringLiteral("QPushButton{background:#edf2f7;border:1px solid #cbd5e1;border-radius:14px;font-size:20px;font-weight:bold;color:#1f2937;}QPushButton:pressed{background:#dbeafe;}QPushButton:disabled{background:#edf2f7;color:#94a3b8;}"); // 准备小游戏普通格子样式。
    const QString targetStyle = QStringLiteral("QPushButton{background:#34c759;border:0;border-radius:14px;font-size:20px;font-weight:bold;color:white;}QPushButton:pressed{background:#30b653;}"); // 准备小游戏目标格子样式。
    for (QPushButton *button : gameButtons) { // 遍历小游戏里的所有格子按钮。
        button->setText(QString()); // 清空格子文字，避免多个格子显示目标。
        button->setStyleSheet(normalStyle); // 把格子恢复成普通样式。
    } // 小游戏格子样式重置循环结束。
    gameTargetIndex = QRandomGenerator::global()->bounded(gameButtons.size()); // 随机生成新的目标格子索引。
    QPushButton *targetButton = gameButtons.at(gameTargetIndex); // 取出新的目标格子按钮。
    targetButton->setText(QString::fromUtf8("点我")); // 在目标格子上显示提示文字。
    targetButton->setStyleSheet(targetStyle); // 把目标格子设置成亮绿色样式。
} // moveGameTarget 函数体结束。

void MainWindow::updateGameCountdown() // 定义更新小游戏倒计时的函数。
{ // updateGameCountdown 函数体开始。
    if (gameTimeLeft <= 0) { // 如果倒计时已经没有剩余时间。
        finishGame(); // 结束当前小游戏。
        return; // 直接返回，避免继续减少时间。
    } // 倒计时剩余时间判断结束。
    --gameTimeLeft; // 把剩余时间减少 1 秒。
    gameTimeLabel->setText(QString::fromUtf8("时间：%1").arg(gameTimeLeft)); // 更新小游戏倒计时显示。
    if (gameTimeLeft <= 0) { // 如果本次减少后时间归零。
        finishGame(); // 结束当前小游戏。
    } // 倒计时归零判断结束。
} // updateGameCountdown 函数体结束。

void MainWindow::updateClock() // 定义更新顶部时间的函数。
{ // updateClock 函数体开始。
    timeLabel->setText(QDateTime::currentDateTime().toString(QStringLiteral("hh:mm"))); // 把当前时间按小时分钟格式显示到顶部状态栏。
    if (lockTimeLabel != nullptr) { // 如果锁屏页时间标签已经创建。
        lockTimeLabel->setText(QDateTime::currentDateTime().toString(QStringLiteral("hh:mm"))); // 把当前时间同步显示到锁屏页。
    } // 锁屏页时间标签判断结束。
    if (lockDateLabel != nullptr) { // 如果锁屏页日期标签已经创建。
        lockDateLabel->setText(QDateTime::currentDateTime().toString(QStringLiteral("MM月dd日 dddd"))); // 把当前日期同步显示到锁屏页。
    } // 锁屏页日期标签判断结束。
} // updateClock 函数体结束。

void MainWindow::loadBrightness() // 定义读取系统亮度的函数。
{ // loadBrightness 函数体开始。
    brightnessPath.clear(); // 清空旧的亮度文件路径，避免复用已经失效的设备路径。
    maxBrightnessValue = 0; // 清空旧的最大亮度值，避免后续换算错误。
    QDir backlightRoot(QStringLiteral("/sys/class/backlight")); // 创建 Linux 背光设备根目录对象。
    const QStringList devices = backlightRoot.entryList(QDir::Dirs | QDir::NoDotAndDotDot); // 读取背光设备目录下的设备列表。
    if (devices.isEmpty()) { // 如果没有找到任何背光设备。
        brightnessSlider->blockSignals(true); // 临时阻止滑块信号，避免设置默认值时触发写亮度。
        brightnessSlider->setValue(60); // 在非目标板环境下给滑块一个模拟默认亮度。
        brightnessSlider->blockSignals(false); // 恢复滑块信号。
        brightnessValueLabel->setText(QString::fromUtf8("亮度：60%")); // 显示模拟亮度百分比。
        brightnessStatusLabel->setText(QString::fromUtf8("未找到 /sys/class/backlight，当前为调试模拟模式。")); // 提示当前没有真实背光设备。
        return; // 直接返回，不再读取系统亮度。
    } // 背光设备为空判断结束。
    const QString devicePath = backlightRoot.absoluteFilePath(devices.first()); // 使用找到的第一个背光设备目录。
    QFile maxFile(devicePath + QStringLiteral("/max_brightness")); // 创建最大亮度文件对象。
    if (!maxFile.open(QIODevice::ReadOnly | QIODevice::Text)) { // 如果最大亮度文件打不开。
        brightnessStatusLabel->setText(QString::fromUtf8("无法读取最大亮度：%1").arg(maxFile.errorString())); // 显示读取最大亮度失败原因。
        return; // 直接返回，避免后续换算错误。
    } // 最大亮度文件打开失败判断结束。
    bool ok = false; // 创建转换成功标记。
    const int maxValue = QString::fromUtf8(maxFile.readAll()).trimmed().toInt(&ok); // 读取最大亮度文本并转换成整数。
    if (!ok || maxValue <= 0) { // 如果最大亮度不是有效正整数。
        brightnessStatusLabel->setText(QString::fromUtf8("最大亮度值无效。")); // 显示最大亮度无效提示。
        return; // 直接返回，避免除以 0 或写入错误。
    } // 最大亮度有效性判断结束。
    brightnessPath = devicePath + QStringLiteral("/brightness"); // 保存实际亮度文件路径。
    maxBrightnessValue = maxValue; // 保存实际最大亮度值。
    QFile currentFile(brightnessPath); // 创建当前亮度文件对象。
    if (!currentFile.open(QIODevice::ReadOnly | QIODevice::Text)) { // 如果当前亮度文件打不开。
        brightnessStatusLabel->setText(QString::fromUtf8("无法读取当前亮度：%1").arg(currentFile.errorString())); // 显示读取当前亮度失败原因。
        return; // 直接返回，避免显示错误亮度。
    } // 当前亮度文件打开失败判断结束。
    int currentValue = QString::fromUtf8(currentFile.readAll()).trimmed().toInt(&ok); // 读取当前亮度文本并转换成整数。
    if (!ok) { // 如果当前亮度不是有效整数。
        currentValue = maxBrightnessValue; // 使用最大亮度作为兜底值。
    } // 当前亮度有效性判断结束。
    int percent = currentValue * 100 / maxBrightnessValue; // 把系统亮度值换算成百分比。
    if (percent < 5) { // 如果换算后的亮度低于滑块下限。
        percent = 5; // 把显示亮度限制到 5%，避免滑块越界。
    } // 亮度下限判断结束。
    if (percent > 100) { // 如果换算后的亮度高于 100%。
        percent = 100; // 把显示亮度限制到 100%，避免滑块越界。
    } // 亮度上限判断结束。
    brightnessSlider->blockSignals(true); // 临时阻止滑块信号，避免读取亮度时反向写系统文件。
    brightnessSlider->setValue(percent); // 把滑块设置到当前系统亮度百分比。
    brightnessSlider->blockSignals(false); // 恢复滑块信号。
    brightnessValueLabel->setText(QString::fromUtf8("亮度：%1%").arg(percent)); // 显示当前亮度百分比。
    brightnessStatusLabel->setText(QString::fromUtf8("已连接背光设备：%1").arg(devices.first())); // 显示当前使用的背光设备名。
} // loadBrightness 函数体结束。

void MainWindow::applyBrightness(int value) // 定义应用屏幕亮度的函数。
{ // applyBrightness 函数体开始。
    brightnessValueLabel->setText(QString::fromUtf8("亮度：%1%").arg(value)); // 先更新界面上的亮度百分比。
    if (brightnessPath.isEmpty() || maxBrightnessValue <= 0) { // 如果当前没有可写的真实背光设备。
        brightnessStatusLabel->setText(QString::fromUtf8("调试模拟模式：目标板上会写入 /sys/class/backlight。")); // 提示当前只是模拟调节。
        return; // 直接返回，不执行系统写入。
    } // 背光设备可用性判断结束。
    int rawValue = value * maxBrightnessValue / 100; // 把百分比亮度换算成系统背光原始值。
    if (rawValue < 1) { // 如果换算出的原始亮度小于 1。
        rawValue = 1; // 把原始亮度限制为 1，避免屏幕完全变黑。
    } // 原始亮度下限判断结束。
    QFile brightnessFile(brightnessPath); // 创建亮度文件对象。
    if (!brightnessFile.open(QIODevice::WriteOnly | QIODevice::Text | QIODevice::Truncate)) { // 如果亮度文件无法写入。
        brightnessStatusLabel->setText(QString::fromUtf8("写入亮度失败：%1").arg(brightnessFile.errorString())); // 显示写入失败原因。
        return; // 直接返回，避免继续写入。
    } // 亮度文件打开失败判断结束。
    const QByteArray data = QByteArray::number(rawValue); // 把原始亮度值转换成字节数据。
    if (brightnessFile.write(data) == -1) { // 如果写入亮度文件失败。
        brightnessStatusLabel->setText(QString::fromUtf8("写入亮度失败：%1").arg(brightnessFile.errorString())); // 显示写入失败原因。
        return; // 直接返回，避免显示成功。
    } // 写入失败判断结束。
    brightnessFile.close(); // 关闭亮度文件，确保系统收到新亮度值。
    brightnessStatusLabel->setText(QString::fromUtf8("已设置亮度：%1%（原始值 %2/%3）").arg(value).arg(rawValue).arg(maxBrightnessValue)); // 显示亮度设置成功和实际写入值。
} // applyBrightness 函数体结束。

void MainWindow::startCameraProcess() // 定义启动独立相机子进程的函数。
{ // startCameraProcess 函数体开始。
    if (cameraProcess->state() != QProcess::NotRunning) { // 如果相机子进程已经在运行或正在启动。
        cameraStatusLabel->setText(QString::fromUtf8("相机子进程已经在运行。")); // 提示用户不要重复启动相机子进程。
        return; // 直接返回，避免重复创建相机子进程。
    } // 相机子进程状态判断结束。
    cameraStatusLabel->setText(QString::fromUtf8("正在启动相机子进程...")); // 在相机页显示正在启动提示。
    cameraPreviewLabel->setText(QString::fromUtf8("正在等待相机子进程采集画面...")); // 在画面区域提示正在等待第一帧。
    cameraOutputBuffer.clear(); // 清空上一次相机子进程残留的输出缓冲区。
    cameraReceivedOutput = false; // 重置相机子进程输出标记，准备检测本次启动是否有消息返回。
    cameraHasFrame = false; // 重置相机画面标记，准备等待本次启动的第一帧画面。
    cameraHadError = false; // 重置相机错误标记，准备记录本次启动的新错误。
    cameraLastMessage.clear(); // 清空上一次相机子进程留下的诊断消息。
    openCameraButton->setEnabled(false); // 禁用启动按钮，防止连续点击创建多个相机进程。
    takePhotoButton->setEnabled(true); // 启用关闭按钮，让用户可以中止正在启动的相机进程。
    cameraProcess->setWorkingDirectory(QCoreApplication::applicationDirPath()); // 把相机子进程工作目录设置为当前程序所在目录。
    cameraProcess->start(QCoreApplication::applicationFilePath(), QStringList() << QStringLiteral("--camera")); // 启动当前程序自身，并传入相机子进程模式参数。
    QTimer::singleShot(800, this, [this]() { // 800 毫秒后异步检查相机子进程启动状态。
        if (cameraProcess->state() == QProcess::Starting) { // 如果相机子进程仍处于启动中。
            cameraStatusLabel->setText(QString::fromUtf8("相机子进程仍在启动，请稍等或查看错误提示。")); // 提示用户子进程还在启动中。
        } // 相机子进程启动中判断结束。
    }); // 相机子进程异步启动检查结束。
    QTimer::singleShot(3000, this, [this]() { // 3 秒后检查相机子进程是否真的发回了诊断消息。
        if (cameraProcess->state() != QProcess::NotRunning && !cameraReceivedOutput) { // 如果子进程还在运行但没有任何输出。
            const QString errorText = QString::fromLocal8Bit(cameraProcess->readAllStandardError()).trimmed(); // 读取可能残留的标准错误文本。
            const QString message = errorText.isEmpty() ? QString::fromUtf8("相机子进程已启动，但 3 秒内没有输出；请检查程序是否部署了最新版本。") : QString::fromUtf8("相机子进程没有标准输出，错误：%1").arg(errorText.right(260)); // 生成无输出诊断提示。
            cameraStatusLabel->setText(message); // 把无输出诊断提示显示到状态栏。
            cameraPreviewLabel->setText(message); // 把无输出诊断提示也显示到黑色预览框。
        } // 相机子进程无输出判断结束。
    }); // 相机子进程输出超时检查结束。
} // startCameraProcess 函数体结束。

void MainWindow::stopCameraProcess() // 定义停止独立相机子进程的函数。
{ // stopCameraProcess 函数体开始。
    if (cameraProcess->state() == QProcess::NotRunning) { // 如果相机子进程已经没有运行。
        cameraStatusLabel->setText(QString::fromUtf8("相机子进程未运行。")); // 提示当前没有需要关闭的相机子进程。
        openCameraButton->setEnabled(true); // 确保启动按钮可用。
        takePhotoButton->setEnabled(false); // 确保关闭按钮不可用。
        return; // 直接返回，避免重复停止。
    } // 相机子进程停止状态判断结束。
    cameraStatusLabel->setText(QString::fromUtf8("正在关闭相机子进程...")); // 在相机页显示正在关闭提示。
    takePhotoButton->setEnabled(false); // 禁用关闭按钮，防止重复发送关闭请求。
    cameraProcess->terminate(); // 请求相机子进程正常退出。
    QTimer::singleShot(1000, this, [this]() { // 1 秒后检查相机子进程是否仍然没有退出。
        if (cameraProcess->state() != QProcess::NotRunning) { // 如果相机子进程仍在运行。
            cameraStatusLabel->setText(QString::fromUtf8("相机子进程无响应，正在强制结束。")); // 提示用户将强制结束卡住的相机子进程。
            cameraProcess->kill(); // 强制结束相机子进程，避免主界面等待卡死。
        } // 相机子进程仍运行判断结束。
    }); // 延迟强制结束检查结束。
} // stopCameraProcess 函数体结束。

void MainWindow::handleCameraLine(const QString &line) // 定义处理相机子进程输出消息的函数。
{ // handleCameraLine 函数体开始。
    if (line.startsWith(QStringLiteral("frame:"))) { // 如果这一行是相机子进程发来的画面文件路径。
        const QString filePath = line.mid(QStringLiteral("frame:").length()); // 取出 frame: 后面的图片路径。
        QPixmap pixmap(filePath); // 从图片路径加载相机子进程采集到的画面。
        if (pixmap.isNull()) { // 如果图片加载失败。
            const QString message = QString::fromUtf8("相机画面加载失败：%1").arg(filePath); // 生成相机画面加载失败提示。
            cameraHadError = true; // 标记相机本次运行已经出现错误。
            cameraLastMessage = message; // 保存当前加载失败提示，避免退出时被退出码覆盖。
            cameraStatusLabel->setText(message); // 在相机页显示图片加载失败路径。
            cameraPreviewLabel->setText(QString::fromUtf8("相机画面文件已生成，但主界面加载失败：%1").arg(filePath)); // 把图片加载失败原因显示到预览框。
            return; // 直接返回，不更新画面。
        } // 图片加载失败判断结束。
        cameraHasFrame = true; // 标记主界面已经成功收到过相机画面。
        cameraLastMessage = QString::fromUtf8("已接收相机子进程画面：%1").arg(filePath); // 保存当前成功接收画面的诊断消息。
        cameraPreviewLabel->setPixmap(pixmap.scaled(cameraPreviewLabel->size(), Qt::KeepAspectRatio, Qt::SmoothTransformation)); // 把图片按比例缩放后显示到相机画面区域。
        cameraStatusLabel->setText(cameraLastMessage); // 在相机页显示已经收到画面。
    } else if (line.startsWith(QStringLiteral("message:"))) { // 如果这一行是相机子进程普通消息。
        const QString message = line.mid(QStringLiteral("message:").length()); // 取出 message: 后面的相机子进程消息文本。
        cameraLastMessage = message; // 保存当前普通诊断消息，方便子进程退出后继续显示。
        cameraStatusLabel->setText(message); // 显示相机子进程普通消息。
        if (!cameraHasFrame) { // 如果还没有收到第一帧相机画面。
            cameraPreviewLabel->setText(message); // 把等待或诊断消息显示到预览框，避免预览框一直停在旧提示。
        } // 第一帧相机画面判断结束。
    } else if (line.startsWith(QStringLiteral("error:"))) { // 如果这一行是相机子进程错误消息。
        const QString message = line.mid(QStringLiteral("error:").length()); // 取出 error: 后面的相机子进程错误文本。
        cameraHadError = true; // 标记相机子进程本次运行已经报告错误。
        cameraLastMessage = message; // 保存当前错误消息，避免退出时被退出码覆盖。
        cameraStatusLabel->setText(message); // 显示相机子进程错误消息。
        cameraPreviewLabel->setText(message); // 把错误消息直接显示到预览框，让问题更明显。
    } else { // 如果这一行不是约定格式。
        cameraLastMessage = line.right(260); // 保存当前原始诊断输出的末尾内容。
        cameraStatusLabel->setText(cameraLastMessage); // 显示相机子进程原始输出末尾内容。
        if (!cameraHasFrame) { // 如果还没有收到第一帧相机画面。
            cameraPreviewLabel->setText(cameraLastMessage); // 把原始诊断输出显示到预览框。
        } // 第一帧相机画面判断结束。
    } // 相机消息类型判断结束。
} // handleCameraLine 函数体结束。

void MainWindow::chooseInputFile() // 定义选择输入文件的函数。
{ // chooseInputFile 函数体开始。
    const QString filePath = QFileDialog::getOpenFileName(this, QString::fromUtf8("选择要统计的文本文件"), QString(), QString::fromUtf8("文本文件 (*.txt *.log *.cpp *.h);;所有文件 (*.*)")); // 打开文件选择对话框并获取用户选择的文件路径。
    if (filePath.isEmpty()) { // 如果用户取消了文件选择。
        return; // 直接返回，不改变当前界面状态。
    } // 文件选择为空判断结束。
    filePathEdit->setText(filePath); // 把用户选择的文件路径显示到输入框里。
    progressBar->setValue(0); // 选择新文件后把进度条清零。
    resultLabel->setText(QString::fromUtf8("结果：未开始")); // 选择新文件后重置结果显示。
    statusLabel->setText(QString::fromUtf8("已选择文件，可以开始统计")); // 在状态标签提示可以开始统计。
    logEdit->clear(); // 选择新文件后清空旧日志。
    startButton->setEnabled(workerProcess->state() == QProcess::NotRunning); // 如果当前没有子进程运行，就启用开始统计按钮。
} // chooseInputFile 函数体结束。

void MainWindow::startWorkerProcess() // 定义启动工作子进程的函数。
{ // startWorkerProcess 函数体开始。
    if (workerProcess->state() != QProcess::NotRunning) { // 如果子进程已经在运行。
        return; // 直接返回，避免重复启动。
    } // 子进程运行状态判断结束。
    if (filePathEdit->text().isEmpty()) { // 如果用户还没有选择文件。
        statusLabel->setText(QString::fromUtf8("请先选择要统计的文本文件")); // 在状态标签提示先选择文件。
        return; // 直接返回，不启动子进程。
    } // 文件路径为空判断结束。
    if (workerSocket != nullptr) { // 如果上一次通信连接指针还存在。
        workerSocket->deleteLater(); // 安排 Qt 稍后删除旧通信连接对象。
        workerSocket = nullptr; // 把通信连接指针重置为空。
    } // 旧通信连接清理结束。
    serverName = QStringLiteral("untitled-worker-") + QUuid::createUuid().toString(QUuid::WithoutBraces); // 生成本次任务专用的本地通信服务名。
    QLocalServer::removeServer(serverName); // 删除同名残留服务，避免监听失败。
    if (!localServer->listen(serverName)) { // 如果主进程监听本地通信服务失败。
        statusLabel->setText(QString::fromUtf8("本地通信服务启动失败")); // 在状态标签显示通信服务启动失败。
        logEdit->append(localServer->errorString()); // 把监听失败原因追加到日志框。
        return; // 直接返回，不启动子进程。
    } // 本地通信服务监听失败判断结束。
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
} // startWorkerProcess 函数体结束。

void MainWindow::stopWorkerProcess() // 定义停止工作子进程的函数。
{ // stopWorkerProcess 函数体开始。
    if (workerProcess->state() == QProcess::NotRunning) { // 如果子进程已经没有运行。
        return; // 直接返回，避免重复停止。
    } // 子进程停止状态判断结束。
    logEdit->append(QString::fromUtf8("主进程：正在取消文件统计任务")); // 在日志中记录主进程正在取消任务。
    statusLabel->setText(QString::fromUtf8("正在取消子进程任务...")); // 在状态标签显示正在取消。
    workerProcess->terminate(); // 请求子进程正常结束。
    QTimer::singleShot(1000, this, [this]() { // 1 秒后检查工作子进程是否仍然没有退出。
        if (workerProcess->state() != QProcess::NotRunning) { // 如果工作子进程仍然在运行。
            logEdit->append(QString::fromUtf8("主进程：工作子进程无响应，强制结束")); // 在日志中记录强制结束动作。
            workerProcess->kill(); // 强制结束工作子进程，避免主界面等待卡住。
        } // 工作子进程仍运行判断结束。
    }); // 延迟强制结束检查结束。
} // stopWorkerProcess 函数体结束。

void MainWindow::acceptWorkerConnection() // 定义接收工作子进程通信连接的函数。
{ // acceptWorkerConnection 函数体开始。
    workerSocket = localServer->nextPendingConnection(); // 取出刚刚连上来的子进程套接字。
    if (workerSocket == nullptr) { // 如果没有拿到有效套接字。
        return; // 直接返回，避免访问空指针。
    } // 套接字为空判断结束。
    logEdit->append(QString::fromUtf8("主进程：已建立与子进程的通信连接")); // 在日志中记录通信连接已建立。
    connect(workerSocket, &QLocalSocket::readyRead, this, &MainWindow::readWorkerOutput); // 子进程发来数据时读取通信消息。
    connect(workerSocket, &QLocalSocket::disconnected, this, [this]() { // 子进程断开通信连接时执行这个匿名函数。
        if (workerSocket != nullptr) { // 如果通信连接指针仍然有效。
            workerSocket->deleteLater(); // 安排 Qt 稍后删除通信连接对象。
            workerSocket = nullptr; // 把通信连接指针重置为空。
        } // 通信连接指针判断结束。
    }); // 通信断开信号连接结束。
} // acceptWorkerConnection 函数体结束。

void MainWindow::readWorkerOutput() // 定义读取工作子进程通信消息的函数。
{ // readWorkerOutput 函数体开始。
    if (workerSocket == nullptr) { // 如果当前没有有效的通信连接。
        return; // 直接返回，避免访问空指针。
    } // 通信连接为空判断结束。
    socketBuffer += QString::fromUtf8(workerSocket->readAll()); // 读取子进程发来的数据并追加到缓冲区。
    int newlineIndex = socketBuffer.indexOf('\n'); // 查找缓冲区里的第一处换行符。
    while (newlineIndex != -1) { // 只要缓冲区里还有完整的一行。
        const QString line = socketBuffer.left(newlineIndex).trimmed(); // 取出换行符前面的一整行并去掉首尾空白。
        socketBuffer.remove(0, newlineIndex + 1); // 从缓冲区里删除已经处理过的一行。
        if (!line.isEmpty()) { // 如果这一行不是空字符串。
            handleWorkerLine(line); // 交给单行消息处理函数解析。
        } // 空行判断结束。
        newlineIndex = socketBuffer.indexOf('\n'); // 继续查找下一处换行符。
    } // 完整行处理循环结束。
} // readWorkerOutput 函数体结束。

void MainWindow::handleWorkerLine(const QString &line) // 定义处理工作子进程单行消息的函数。
{ // handleWorkerLine 函数体开始。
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
        } // 结果字段数量判断结束。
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
    } // 输出行类型判断结束。
} // handleWorkerLine 函数体结束。
