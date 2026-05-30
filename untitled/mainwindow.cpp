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
      chooseButton(nullptr), // 初始化选择文件按钮指针为空。
      startButton(nullptr), // 初始化开始统计按钮指针为空。
      stopButton(nullptr), // 初始化取消任务按钮指针为空。
      brightnessSlider(nullptr), // 初始化亮度滑块指针为空。
      brightnessValueLabel(nullptr), // 初始化亮度百分比标签指针为空。
      brightnessStatusLabel(nullptr), // 初始化亮度状态标签指针为空。
      pageStack(nullptr), // 初始化页面切换容器指针为空。
      clockTimer(nullptr), // 初始化时钟定时器指针为空。
      workerProcess(nullptr), // 初始化工作子进程指针为空。
      localServer(nullptr), // 初始化本地通信服务指针为空。
      workerSocket(nullptr), // 初始化工作子进程通信连接指针为空。
      maxBrightnessValue(0) // 初始化背光最大亮度值为 0。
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
    pageStack = new QStackedWidget(centralWidget); // 创建页面切换容器，用来切换主屏和应用页。
    QWidget *homePage = new QWidget(pageStack); // 创建 iPad 主屏页面。
    QVBoxLayout *homeLayout = new QVBoxLayout(homePage); // 创建主屏垂直布局。
    QLabel *homeDateLabel = new QLabel(QDateTime::currentDateTime().toString(QStringLiteral("MM月dd日 dddd")), homePage); // 创建主屏日期标签。
    QGridLayout *iconGrid = new QGridLayout(); // 创建主屏应用图标网格布局。
    QPushButton *statsIcon = new QPushButton(QString::fromUtf8("文件\n统计"), homePage); // 创建文件统计应用图标按钮。
    QPushButton *monitorIcon = new QPushButton(QString::fromUtf8("系统\n监控"), homePage); // 创建系统监控应用图标按钮。
    QPushButton *settingIcon = new QPushButton(QString::fromUtf8("设置"), homePage); // 创建设置应用图标按钮。
    QPushButton *aboutIcon = new QPushButton(QString::fromUtf8("关于\n设备"), homePage); // 创建关于设备应用图标按钮。
    QFrame *dockFrame = new QFrame(homePage); // 创建底部 Dock 区域。
    QHBoxLayout *dockLayout = new QHBoxLayout(dockFrame); // 创建 Dock 水平布局。
    QPushButton *dockStatsButton = new QPushButton(QString::fromUtf8("文件统计"), dockFrame); // 创建 Dock 中的文件统计快捷按钮。
    QPushButton *dockSettingsButton = new QPushButton(QString::fromUtf8("设置"), dockFrame); // 创建 Dock 中的设置快捷按钮。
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
    workerProcess = new QProcess(this); // 创建 QProcess 对象，用来启动和管理工作子进程。
    localServer = new QLocalServer(this); // 创建本地通信服务对象，用来接收子进程连接。
    clockTimer = new QTimer(this); // 创建顶部时钟刷新定时器。
    centralWidget->setObjectName(QStringLiteral("wallpaper")); // 给中心控件设置对象名，方便作为壁纸背景设置样式。
    statusBar->setObjectName(QStringLiteral("statusBar")); // 给顶部状态栏设置对象名，方便样式表单独控制。
    dockFrame->setObjectName(QStringLiteral("dockFrame")); // 给 Dock 设置对象名，方便样式表单独控制。
    appPanel->setObjectName(QStringLiteral("appPanel")); // 给应用面板设置对象名，方便样式表单独控制。
    settingsPanel->setObjectName(QStringLiteral("appPanel")); // 让设置页面板复用应用面板的圆角白色样式。
    centralWidget->setStyleSheet(QString::fromUtf8("QWidget#wallpaper{background:qlineargradient(x1:0,y1:0,x2:1,y2:1,stop:0 #d9f0ff,stop:0.45 #f2e7ff,stop:1 #fff6d6);color:#18202a;font-family:Microsoft YaHei,Arial;}QFrame#statusBar{background:rgba(255,255,255,110);border:0;}QFrame#dockFrame{background:rgba(255,255,255,150);border:1px solid rgba(255,255,255,190);border-radius:22px;}QFrame#appPanel{background:rgba(255,255,255,230);border:1px solid rgba(255,255,255,210);border-radius:18px;}QPushButton{background:#ffffff;border:1px solid rgba(130,145,165,120);border-radius:10px;padding:8px;font-size:18px;}QPushButton:pressed{background:#dbeafe;}QPushButton:disabled{color:#8995a3;background:#edf2f7;}QLineEdit{background:#ffffff;border:1px solid #b7c6d6;border-radius:8px;padding:8px;font-size:16px;}QTextEdit{background:#ffffff;border:1px solid #b7c6d6;border-radius:8px;font-size:14px;}QProgressBar{border:1px solid #93a4b5;border-radius:8px;text-align:center;height:24px;background:#ffffff;}QProgressBar::chunk{background:#34c759;border-radius:7px;}")); // 设置类似 iPad 的浅色壁纸、半透明 Dock 和圆角应用面板样式。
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
    statusLayout->addWidget(deviceLabel); // 把设备名称标签加入状态栏。
    statusLayout->addStretch(); // 在设备名称和时间之间加入弹性空白。
    statusLayout->addWidget(timeLabel); // 把时间标签加入状态栏。
    statusLayout->addStretch(); // 在时间和网络电量之间加入弹性空白。
    statusLayout->addWidget(signalLabel); // 把网络电量标签加入状态栏。
    homeLayout->setContentsMargins(46, 14, 46, 18); // 设置主屏内部边距，给图标和 Dock 留出空间。
    homeLayout->setSpacing(10); // 设置主屏控件间距。
    homeDateLabel->setAlignment(Qt::AlignCenter); // 设置主屏日期标签居中。
    homeDateLabel->setStyleSheet(QStringLiteral("background:transparent;font-size:20px;color:#314155;font-weight:bold;")); // 设置主屏日期标签样式。
    iconGrid->setHorizontalSpacing(34); // 设置应用图标横向间距。
    iconGrid->setVerticalSpacing(18); // 设置应用图标纵向间距。
    statsIcon->setFixedSize(118, 92); // 设置文件统计图标按钮尺寸，适合 800x480 触摸屏。
    monitorIcon->setFixedSize(118, 92); // 设置系统监控图标按钮尺寸，适合 800x480 触摸屏。
    settingIcon->setFixedSize(118, 92); // 设置设置图标按钮尺寸，适合 800x480 触摸屏。
    aboutIcon->setFixedSize(118, 92); // 设置关于设备图标按钮尺寸，适合 800x480 触摸屏。
    statsIcon->setStyleSheet(QStringLiteral("QPushButton{background:qlineargradient(x1:0,y1:0,x2:1,y2:1,stop:0 #34c759,stop:1 #0a84ff);color:white;border:0;border-radius:22px;font-size:20px;font-weight:bold;}QPushButton:pressed{background:#30b653;}")); // 设置文件统计图标为 iPad 风格圆角渐变图标。
    monitorIcon->setStyleSheet(QStringLiteral("QPushButton{background:qlineargradient(x1:0,y1:0,x2:1,y2:1,stop:0 #5ac8fa,stop:1 #007aff);color:white;border:0;border-radius:22px;font-size:20px;font-weight:bold;}")); // 设置系统监控图标为蓝色圆角图标。
    settingIcon->setStyleSheet(QStringLiteral("QPushButton{background:qlineargradient(x1:0,y1:0,x2:1,y2:1,stop:0 #d1d5db,stop:1 #6b7280);color:white;border:0;border-radius:22px;font-size:20px;font-weight:bold;}")); // 设置设置图标为灰色圆角图标。
    aboutIcon->setStyleSheet(QStringLiteral("QPushButton{background:qlineargradient(x1:0,y1:0,x2:1,y2:1,stop:0 #ffcc00,stop:1 #ff9500);color:white;border:0;border-radius:22px;font-size:20px;font-weight:bold;}")); // 设置关于设备图标为橙色圆角图标。
    monitorIcon->setEnabled(false); // 系统监控图标暂时作为首页占位功能。
    settingIcon->setEnabled(true); // 启用设置图标，让用户进入屏幕亮度设置页面。
    aboutIcon->setEnabled(false); // 关于设备图标暂时作为首页占位功能。
    iconGrid->addWidget(statsIcon, 0, 0, Qt::AlignCenter); // 把文件统计图标放到第一行第一列。
    iconGrid->addWidget(monitorIcon, 0, 1, Qt::AlignCenter); // 把系统监控图标放到第一行第二列。
    iconGrid->addWidget(settingIcon, 0, 2, Qt::AlignCenter); // 把设置图标放到第一行第三列。
    iconGrid->addWidget(aboutIcon, 0, 3, Qt::AlignCenter); // 把关于设备图标放到第一行第四列。
    dockFrame->setFixedHeight(78); // 设置底部 Dock 高度。
    dockFrame->setMaximumWidth(420); // 设置 Dock 最大宽度，让它像 iPad Dock 一样居中。
    dockLayout->setContentsMargins(18, 10, 18, 10); // 设置 Dock 内部边距。
    dockLayout->setSpacing(16); // 设置 Dock 按钮间距。
    dockStatsButton->setMinimumSize(150, 52); // 设置 Dock 文件统计按钮尺寸。
    dockSettingsButton->setMinimumSize(150, 52); // 设置 Dock 设置按钮尺寸。
    dockStatsButton->setStyleSheet(QStringLiteral("QPushButton{background:#ffffff;border:0;border-radius:16px;font-size:18px;font-weight:bold;}QPushButton:pressed{background:#e5f0ff;}")); // 设置 Dock 文件统计按钮样式。
    dockSettingsButton->setStyleSheet(QStringLiteral("QPushButton{background:#ffffff;border:0;border-radius:16px;font-size:18px;font-weight:bold;}")); // 设置 Dock 设置按钮样式。
    dockSettingsButton->setEnabled(true); // 启用 Dock 设置按钮，让用户快速进入设置页面。
    dockLayout->addWidget(dockStatsButton); // 把文件统计快捷按钮加入 Dock。
    dockLayout->addWidget(dockSettingsButton); // 把设置快捷按钮加入 Dock。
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
    settingsLayout->addWidget(settingsPanel); // 把设置面板加入设置页。
    statsLayout->addWidget(appPanel); // 把应用面板加入文件统计应用页。
    pageStack->addWidget(homePage); // 把 iPad 主屏加入页面切换容器。
    pageStack->addWidget(statsPage); // 把文件统计应用页加入页面切换容器。
    pageStack->addWidget(settingsPage); // 把设置应用页加入页面切换容器。
    rootLayout->addWidget(statusBar); // 把顶部状态栏加入根布局。
    rootLayout->addWidget(pageStack, 1); // 把页面切换容器加入根布局，并占用剩余高度。
    setCentralWidget(centralWidget); // 把中心控件设置为主窗口的主要显示区域。
    workerProcess->setProcessChannelMode(QProcess::SeparateChannels); // 设置子进程标准输出和标准错误分开，便于后续扩展调试。
    connect(statsIcon, &QPushButton::clicked, this, &MainWindow::showStatsPage); // 点击主屏文件统计图标时打开文件统计应用。
    connect(dockStatsButton, &QPushButton::clicked, this, &MainWindow::showStatsPage); // 点击 Dock 文件统计按钮时打开文件统计应用。
    connect(settingIcon, &QPushButton::clicked, this, &MainWindow::showSettingsPage); // 点击主屏设置图标时打开设置应用。
    connect(dockSettingsButton, &QPushButton::clicked, this, &MainWindow::showSettingsPage); // 点击 Dock 设置按钮时打开设置应用。
    connect(backButton, &QPushButton::clicked, this, &MainWindow::showHomePage); // 点击返回按钮时回到 iPad 主屏。
    connect(settingsBackButton, &QPushButton::clicked, this, &MainWindow::showHomePage); // 点击设置页返回按钮时回到 iPad 主屏。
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
    updateClock(); // 立即刷新一次顶部时间，避免刚打开界面时时间为空。
    loadBrightness(); // 程序启动时读取当前屏幕亮度，初始化设置页面滑块。
    clockTimer->start(1000); // 每 1 秒刷新一次顶部时间。
    showHomePage(); // 程序启动后默认显示 iPad 主屏。
} // 构造函数函数体结束。

MainWindow::~MainWindow() // 定义 MainWindow 析构函数。
{ // 析构函数函数体开始。
    if (workerProcess->state() != QProcess::NotRunning) { // 如果窗口关闭时子进程还在运行。
        workerProcess->kill(); // 强制结束子进程，避免留下后台进程。
        workerProcess->waitForFinished(1000); // 最多等待 1 秒，让系统回收子进程。
    } // 子进程清理判断结束。
    localServer->close(); // 关闭本地通信服务。
    QLocalServer::removeServer(serverName); // 删除可能残留的本地通信服务名。
} // 析构函数函数体结束。

void MainWindow::showHomePage() // 定义切换到 iPad 主屏的函数。
{ // showHomePage 函数体开始。
    pageStack->setCurrentIndex(0); // 把页面切换容器切换到主屏。
} // showHomePage 函数体结束。

void MainWindow::showStatsPage() // 定义切换到文件统计应用页的函数。
{ // showStatsPage 函数体开始。
    pageStack->setCurrentIndex(1); // 把页面切换容器切换到文件统计应用页。
} // showStatsPage 函数体结束。

void MainWindow::showSettingsPage() // 定义切换到设置应用页的函数。
{ // showSettingsPage 函数体开始。
    pageStack->setCurrentIndex(2); // 把页面切换容器切换到设置应用页。
    loadBrightness(); // 每次进入设置页时重新读取一次当前系统亮度。
} // showSettingsPage 函数体结束。

void MainWindow::updateClock() // 定义更新顶部时间的函数。
{ // updateClock 函数体开始。
    timeLabel->setText(QDateTime::currentDateTime().toString(QStringLiteral("hh:mm"))); // 把当前时间按小时分钟格式显示到顶部状态栏。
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
    if (!workerProcess->waitForFinished(1000)) { // 如果 1 秒内子进程没有结束。
        workerProcess->kill(); // 强制杀掉子进程。
    } // 等待正常结束判断结束。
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
