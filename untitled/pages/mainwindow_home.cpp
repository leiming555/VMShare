#include "mainwindow.h" // 引入 MainWindow 类声明。
#include <QDateTime> // 引入日期时间类，用来显示主屏日期。
#include <QFrame> // 引入框架控件类。
#include <QGridLayout> // 引入网格布局类，用来摆放主屏应用图标。
#include <QHBoxLayout> // 引入水平布局类。
#include <QLabel> // 引入文本标签控件。
#include <QPushButton> // 引入按钮控件。
#include <QVBoxLayout> // 引入垂直布局类。

void MainWindow::initHomePage(QWidget *homePage) // 定义初始化 iPad 主屏页面的函数。
{
    QVBoxLayout *homeLayout = new QVBoxLayout(homePage); // 创建主屏垂直布局。
    QLabel *homeDateLabel = new QLabel(QDateTime::currentDateTime().toString(QStringLiteral("MM月dd日 dddd")), homePage); // 创建主屏日期标签。
    QGridLayout *iconGrid = new QGridLayout(); // 创建主屏应用图标网格布局。
    QPushButton *statsIcon = new QPushButton(QString::fromUtf8("文件\n统计"), homePage); // 创建文件统计应用图标按钮。
    QPushButton *cameraIcon = new QPushButton(QString::fromUtf8("相机\n拍照"), homePage); // 创建相机拍照应用图标按钮。
    QPushButton *settingIcon = new QPushButton(QString::fromUtf8("设置"), homePage); // 创建设置应用图标按钮。
    QPushButton *gameIcon = new QPushButton(QString::fromUtf8("小游戏"), homePage); // 创建小游戏应用图标按钮。
    QPushButton *lockIcon = new QPushButton(QString::fromUtf8("锁屏"), homePage); // 创建桌面锁屏应用图标按钮。
    ledControlButton = new QPushButton(QString::fromUtf8("LED\n关闭"), homePage); // 创建主屏 LED 手动控制按钮。
    QFrame *dockFrame = new QFrame(homePage); // 创建底部 Dock 区域。
    QHBoxLayout *dockLayout = new QHBoxLayout(dockFrame); // 创建 Dock 水平布局。
    QPushButton *dockStatsButton = new QPushButton(QString::fromUtf8("文件统计"), dockFrame); // 创建 Dock 中的文件统计快捷按钮。
    QPushButton *dockCameraButton = new QPushButton(QString::fromUtf8("相机"), dockFrame); // 创建 Dock 中的相机快捷按钮。
    QPushButton *dockSettingsButton = new QPushButton(QString::fromUtf8("设置"), dockFrame); // 创建 Dock 中的设置快捷按钮。
    QPushButton *dockGameButton = new QPushButton(QString::fromUtf8("小游戏"), dockFrame); // 创建 Dock 中的小游戏快捷按钮。

    // 主屏内部边距和间距
    homeLayout->setContentsMargins(46, 14, 46, 18); // 设置主屏内部边距。
    homeLayout->setSpacing(10); // 设置主屏控件间距。

    // 日期标签样式
    homeDateLabel->setAlignment(Qt::AlignCenter); // 设置主屏日期标签居中。
    homeDateLabel->setStyleSheet(QStringLiteral("background:transparent;font-size:20px;color:#314155;font-weight:bold;")); // 设置主屏日期标签样式。

    // 图标网格间距
    iconGrid->setHorizontalSpacing(34); // 设置应用图标横向间距。
    iconGrid->setVerticalSpacing(18); // 设置应用图标纵向间距。

    // 应用图标按钮尺寸和样式
    statsIcon->setFixedSize(118, 92); // 设置文件统计图标按钮尺寸。
    cameraIcon->setFixedSize(118, 92); // 设置相机图标按钮尺寸。
    settingIcon->setFixedSize(118, 92); // 设置设置图标按钮尺寸。
    gameIcon->setFixedSize(118, 92); // 设置小游戏图标按钮尺寸。
    lockIcon->setFixedSize(118, 92); // 设置锁屏图标按钮尺寸。
    ledControlButton->setFixedSize(118, 92); // 设置 LED 控制按钮尺寸。

    statsIcon->setStyleSheet(QStringLiteral("QPushButton{background:#34c759;color:white;border:0;border-radius:22px;font-size:20px;font-weight:bold;}QPushButton:pressed{background:#30b653;}")); // 设置文件统计图标为纯色圆角图标。
    cameraIcon->setStyleSheet(QStringLiteral("QPushButton{background:#0a84ff;color:white;border:0;border-radius:22px;font-size:20px;font-weight:bold;}QPushButton:pressed{background:#0874df;}")); // 设置相机图标为纯蓝色圆角图标。
    settingIcon->setStyleSheet(QStringLiteral("QPushButton{background:#6b7280;color:white;border:0;border-radius:22px;font-size:20px;font-weight:bold;}QPushButton:pressed{background:#555d6b;}")); // 设置设置图标为纯灰色圆角图标。
    gameIcon->setStyleSheet(QStringLiteral("QPushButton{background:#ff2d55;color:white;border:0;border-radius:22px;font-size:20px;font-weight:bold;}QPushButton:pressed{background:#d92549;}")); // 设置小游戏图标为亮红色圆角图标。
    lockIcon->setStyleSheet(QStringLiteral("QPushButton{background:#111827;color:white;border:0;border-radius:22px;font-size:20px;font-weight:bold;}QPushButton:pressed{background:#374151;}")); // 设置锁屏图标为深色圆角图标。
    ledControlButton->setStyleSheet(QStringLiteral("QPushButton{background:#f59e0b;color:white;border:0;border-radius:22px;font-size:20px;font-weight:bold;}QPushButton:pressed{background:#d97706;}")); // 设置 LED 控制按钮为橙色圆角图标。

    cameraIcon->setEnabled(true); // 启用相机图标。
    settingIcon->setEnabled(true); // 启用设置图标。
    gameIcon->setEnabled(true); // 启用小游戏图标。
    lockIcon->setEnabled(true); // 启用锁屏图标。
    ledControlButton->setEnabled(true); // 启用 LED 控制按钮。

    iconGrid->addWidget(statsIcon, 0, 0, Qt::AlignCenter); // 把文件统计图标放到第一行第一列。
    iconGrid->addWidget(cameraIcon, 0, 1, Qt::AlignCenter); // 把相机图标放到第一行第二列。
    iconGrid->addWidget(settingIcon, 0, 2, Qt::AlignCenter); // 把设置图标放到第一行第三列。
    iconGrid->addWidget(gameIcon, 0, 3, Qt::AlignCenter); // 把小游戏图标放到第一行第四列。
    iconGrid->addWidget(lockIcon, 1, 0, Qt::AlignCenter); // 把锁屏图标放到第二行第一列。
    iconGrid->addWidget(ledControlButton, 1, 1, Qt::AlignCenter); // 把 LED 控制按钮放到第二行第二列。

    // Dock 区域布局和样式
    dockFrame->setObjectName(QStringLiteral("dockFrame")); // 给 Dock 设置对象名。
    dockFrame->setFixedHeight(78); // 设置底部 Dock 高度。
    dockFrame->setMaximumWidth(720); // 设置 Dock 最大宽度。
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

    dockSettingsButton->setEnabled(true); // 启用 Dock 设置按钮。
    dockGameButton->setEnabled(true); // 启用 Dock 小游戏按钮。

    dockLayout->addWidget(dockStatsButton); // 把文件统计快捷按钮加入 Dock。
    dockLayout->addWidget(dockCameraButton); // 把相机快捷按钮加入 Dock。
    dockLayout->addWidget(dockSettingsButton); // 把设置快捷按钮加入 Dock。
    dockLayout->addWidget(dockGameButton); // 把小游戏快捷按钮加入 Dock。

    homeLayout->addWidget(homeDateLabel); // 把主屏日期标签加入主屏布局。
    homeLayout->addSpacing(10); // 在日期和图标网格之间加入间距。
    homeLayout->addLayout(iconGrid); // 把应用图标网格加入主屏布局。
    homeLayout->addStretch(); // 在图标网格和 Dock 之间加入弹性空白。
    homeLayout->addWidget(dockFrame, 0, Qt::AlignHCenter); // 把 Dock 居中放到主屏底部。

    // 主屏页面信号连接（图标按钮和 Dock 快捷按钮导航到对应页面）
    connect(statsIcon, &QPushButton::clicked, this, &MainWindow::showStatsPage); // 点击主屏文件统计图标时打开文件统计应用。
    connect(dockStatsButton, &QPushButton::clicked, this, &MainWindow::showStatsPage); // 点击 Dock 文件统计按钮时打开文件统计应用。
    connect(cameraIcon, &QPushButton::clicked, this, &MainWindow::showCameraPage); // 点击主屏相机图标时打开相机应用。
    connect(dockCameraButton, &QPushButton::clicked, this, &MainWindow::showCameraPage); // 点击 Dock 相机按钮时打开相机应用。
    connect(settingIcon, &QPushButton::clicked, this, &MainWindow::showSettingsPage); // 点击主屏设置图标时打开设置应用。
    connect(dockSettingsButton, &QPushButton::clicked, this, &MainWindow::showSettingsPage); // 点击 Dock 设置按钮时打开设置应用。
    connect(gameIcon, &QPushButton::clicked, this, &MainWindow::showGamePage); // 点击主屏小游戏图标时打开小游戏应用。
    connect(dockGameButton, &QPushButton::clicked, this, &MainWindow::showGamePage); // 点击 Dock 小游戏按钮时打开小游戏应用。
    connect(lockIcon, &QPushButton::clicked, this, &MainWindow::showLockPage); // 点击主屏锁屏图标时进入锁屏页面。
    connect(ledControlButton, &QPushButton::clicked, this, &MainWindow::toggleLedState); // 点击主屏 LED 控制按钮时切换 LED 开关。
}
