#include "mainwindow.h" // 引入 MainWindow 类声明。
#include <QFrame> // 引入框架控件类。
#include <QGridLayout> // 引入网格布局类，用来摆放小游戏格子。
#include <QHBoxLayout> // 引入水平布局类。
#include <QLabel> // 引入文本标签控件。
#include <QPushButton> // 引入按钮控件。
#include <QRandomGenerator> // 引入随机数生成器，用来随机选择小游戏目标格子。
#include <QTimer> // 引入定时器完整定义，用来启动和停止小游戏倒计时。
#include <QVBoxLayout> // 引入垂直布局类。

void MainWindow::initGamePage(QWidget *gamePage) // 定义初始化小游戏应用页面的函数。
{
    QVBoxLayout *gameLayout = new QVBoxLayout(gamePage); // 创建小游戏应用页垂直布局。
    QFrame *gamePanel = new QFrame(gamePage); // 创建小游戏页白色面板。
    gamePanel->setObjectName(QStringLiteral("appPanel")); // 让小游戏页面板复用应用面板的圆角白色样式。
    gamePanel->setMinimumHeight(390); // 设置小游戏面板最小高度。
    QVBoxLayout *gamePanelLayout = new QVBoxLayout(gamePanel); // 创建小游戏面板垂直布局。
    gamePanelLayout->setContentsMargins(18, 14, 18, 18); // 设置小游戏面板内部边距。
    gamePanelLayout->setSpacing(8); // 设置小游戏面板内部控件间距。
    QHBoxLayout *gameHeaderLayout = new QHBoxLayout(); // 创建小游戏标题栏水平布局。
    QLabel *gameTitleLabel = new QLabel(QString::fromUtf8("点亮格子"), gamePanel); // 创建小游戏标题标签。
    gameBackButton = new QPushButton(QString::fromUtf8("返回"), gamePanel); // 创建小游戏页返回主屏按钮。
    gameBackButton->setFixedSize(88, 38); // 设置小游戏页返回按钮尺寸。
    gameBackButton->setStyleSheet(QStringLiteral("QPushButton{background:#eef6ff;color:#0a84ff;border:0;border-radius:12px;font-size:17px;font-weight:bold;}QPushButton:pressed{background:#dbeafe;}")); // 设置小游戏页返回按钮样式。
    gameTitleLabel->setAlignment(Qt::AlignCenter); // 设置小游戏标题居中。
    gameTitleLabel->setStyleSheet(QStringLiteral("background:transparent;font-size:22px;font-weight:bold;")); // 设置小游戏标题样式。
    QLabel *gameHeaderSpacer = new QLabel(gamePanel); // 创建小游戏标题栏右侧占位控件。
    gameHeaderSpacer->setFixedSize(88, 38); // 设置小游戏标题栏右侧占位控件尺寸。
    gameHeaderSpacer->setStyleSheet(QStringLiteral("background:transparent;")); // 设置小游戏标题栏右侧占位控件透明。
    QHBoxLayout *gameInfoLayout = new QHBoxLayout(); // 创建小游戏分数和时间信息布局。
    gameScoreLabel = new QLabel(QString::fromUtf8("分数：0"), gamePanel); // 创建小游戏分数显示标签。
    gameScoreLabel->setAlignment(Qt::AlignCenter); // 设置小游戏分数标签居中。
    gameScoreLabel->setStyleSheet(QStringLiteral("background:transparent;font-size:20px;font-weight:bold;color:#1f2937;")); // 设置小游戏分数标签样式。
    gameTimeLabel = new QLabel(QString::fromUtf8("时间：30"), gamePanel); // 创建小游戏倒计时显示标签。
    gameTimeLabel->setAlignment(Qt::AlignCenter); // 设置小游戏时间标签居中。
    gameTimeLabel->setStyleSheet(QStringLiteral("background:transparent;font-size:20px;font-weight:bold;color:#1f2937;")); // 设置小游戏时间标签样式。
    gameStartButton = new QPushButton(QString::fromUtf8("开始"), gamePanel); // 创建小游戏开始按钮。
    gameStartButton->setFixedSize(112, 44); // 设置小游戏开始按钮尺寸。
    gameStartButton->setStyleSheet(QStringLiteral("QPushButton{background:#ff2d55;color:white;border:0;border-radius:14px;font-size:18px;font-weight:bold;}QPushButton:pressed{background:#d92549;}QPushButton:disabled{background:#f1a6b6;color:white;}")); // 设置小游戏开始按钮样式。
    QGridLayout *gameGridLayout = new QGridLayout(); // 创建小游戏格子网格布局。
    gameGridLayout->setContentsMargins(0, 0, 0, 0); // 去掉小游戏格子网格外边距。
    gameGridLayout->setHorizontalSpacing(12); // 设置小游戏格子横向间距。
    gameGridLayout->setVerticalSpacing(12); // 设置小游戏格子纵向间距。
    gameStatusLabel = new QLabel(QString::fromUtf8("点击开始，追踪亮起的格子。"), gamePanel); // 创建小游戏状态提示标签。
    gameStatusLabel->setAlignment(Qt::AlignCenter); // 设置小游戏状态提示居中。
    gameStatusLabel->setWordWrap(true); // 允许小游戏状态提示自动换行。
    gameStatusLabel->setStyleSheet(QStringLiteral("background:transparent;font-size:16px;color:#314155;")); // 设置小游戏状态提示样式。
    const QString normalStyle = QStringLiteral("QPushButton{background:#edf2f7;border:1px solid #cbd5e1;border-radius:14px;font-size:20px;font-weight:bold;color:#1f2937;}QPushButton:pressed{background:#dbeafe;}QPushButton:disabled{background:#edf2f7;color:#94a3b8;}");
    for (int index = 0; index < 12; ++index) { // 遍历创建 12 个小游戏格子。
        QPushButton *tileButton = new QPushButton(QString(), gamePanel); // 创建一个小游戏格子按钮。
        tileButton->setFixedSize(96, 56); // 设置小游戏格子尺寸。
        tileButton->setEnabled(false); // 游戏未开始时禁用格子按钮。
        tileButton->setStyleSheet(normalStyle); // 设置小游戏普通格子样式。
        gameButtons.append(tileButton); // 把当前格子按钮保存到小游戏按钮列表。
        gameGridLayout->addWidget(tileButton, index / 4, index % 4); // 把当前格子放到 4 列网格中的对应位置。
        connect(tileButton, &QPushButton::clicked, this, [this, index]() { // 点击当前格子时执行这个匿名函数。
            handleGameTile(index); // 把当前格子索引交给小游戏点击处理函数。
        });
    }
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
    gameLayout->setContentsMargins(34, 18, 34, 22); // 设置小游戏页外边距。
    gameLayout->addWidget(gamePanel); // 把小游戏面板加入小游戏应用页。
    // 小游戏页内部信号连接
    connect(gameBackButton, &QPushButton::clicked, this, &MainWindow::showHomePage); // 点击小游戏页返回按钮时回到 iPad 主屏。
    connect(gameStartButton, &QPushButton::clicked, this, &MainWindow::startGame); // 点击小游戏开始按钮时启动一局游戏。
}

void MainWindow::startGame() // 定义开始小游戏的函数。
{
    gameScore = 0; // 把小游戏分数重置为 0。
    gameTimeLeft = 30; // 把小游戏倒计时重置为 30 秒。
    gameTargetIndex = -1; // 先把当前目标格子重置为无效索引。
    gameScoreLabel->setText(QString::fromUtf8("分数：0")); // 更新小游戏分数显示。
    gameTimeLabel->setText(QString::fromUtf8("时间：30")); // 更新小游戏倒计时显示。
    gameStatusLabel->setText(QString::fromUtf8("点击亮起的格子，30 秒内尽量拿高分。")); // 更新小游戏状态提示。
    gameStartButton->setEnabled(false); // 游戏进行中禁用开始按钮。
    const QString normalStyle = QStringLiteral("QPushButton{background:#edf2f7;border:1px solid #cbd5e1;border-radius:14px;font-size:20px;font-weight:bold;color:#1f2937;}QPushButton:pressed{background:#dbeafe;}QPushButton:disabled{background:#edf2f7;color:#94a3b8;}");
    for (QPushButton *button : gameButtons) { // 遍历小游戏里的所有格子按钮。
        button->setText(QString()); // 清空格子按钮文字。
        button->setEnabled(true); // 启用格子按钮。
        button->setStyleSheet(normalStyle); // 把格子恢复成普通样式。
    }
    gameTimer->start(1000); // 启动 1 秒一次的小游戏倒计时。
    moveGameTarget(); // 随机点亮第一个目标格子。
}

void MainWindow::finishGame() // 定义结束小游戏的函数。
{
    gameTimer->stop(); // 停止小游戏倒计时定时器。
    gameTargetIndex = -1; // 清空当前目标格子索引。
    const QString normalStyle = QStringLiteral("QPushButton{background:#edf2f7;border:1px solid #cbd5e1;border-radius:14px;font-size:20px;font-weight:bold;color:#1f2937;}QPushButton:pressed{background:#dbeafe;}QPushButton:disabled{background:#edf2f7;color:#94a3b8;}");
    for (QPushButton *button : gameButtons) { // 遍历小游戏里的所有格子按钮。
        button->setText(QString()); // 清空格子按钮文字。
        button->setEnabled(false); // 禁用格子按钮。
        button->setStyleSheet(normalStyle); // 把格子恢复成普通样式。
    }
    gameTimeLabel->setText(QString::fromUtf8("时间：0")); // 把倒计时显示固定为 0。
    gameStatusLabel->setText(QString::fromUtf8("游戏结束，最终分数：%1").arg(gameScore)); // 显示小游戏最终得分。
    gameStartButton->setEnabled(true); // 游戏结束后重新启用开始按钮。
}

void MainWindow::handleGameTile(int index) // 定义处理小游戏格子点击的函数。
{
    if (!gameTimer->isActive()) { // 如果小游戏当前没有运行。
        return; // 直接返回。
    }
    if (index != gameTargetIndex) { // 如果用户点击的不是当前点亮格子。
        gameStatusLabel->setText(QString::fromUtf8("点错了，继续找亮起的格子。"));
        return;
    }
    ++gameScore; // 点击正确后分数加一。
    gameScoreLabel->setText(QString::fromUtf8("分数：%1").arg(gameScore)); // 更新小游戏分数显示。
    gameStatusLabel->setText(QString::fromUtf8("命中！继续。")); // 提示用户本次点击正确。
    moveGameTarget(); // 移动下一个需要点击的目标格子。
}

void MainWindow::moveGameTarget() // 定义移动小游戏目标格子的函数。
{
    if (gameButtons.isEmpty()) { // 如果小游戏按钮列表异常为空。
        return;
    }
    const QString normalStyle = QStringLiteral("QPushButton{background:#edf2f7;border:1px solid #cbd5e1;border-radius:14px;font-size:20px;font-weight:bold;color:#1f2937;}QPushButton:pressed{background:#dbeafe;}QPushButton:disabled{background:#edf2f7;color:#94a3b8;}");
    const QString targetStyle = QStringLiteral("QPushButton{background:#34c759;border:0;border-radius:14px;font-size:20px;font-weight:bold;color:white;}QPushButton:pressed{background:#30b653;}");
    for (QPushButton *button : gameButtons) { // 遍历小游戏里的所有格子按钮。
        button->setText(QString()); // 清空格子文字。
        button->setStyleSheet(normalStyle); // 把格子恢复成普通样式。
    }
    gameTargetIndex = QRandomGenerator::global()->bounded(gameButtons.size()); // 随机生成新的目标格子索引。
    QPushButton *targetButton = gameButtons.at(gameTargetIndex); // 取出新的目标格子按钮。
    targetButton->setText(QString::fromUtf8("点我")); // 在目标格子上显示提示文字。
    targetButton->setStyleSheet(targetStyle); // 把目标格子设置成亮绿色样式。
}

void MainWindow::updateGameCountdown() // 定义更新小游戏倒计时的函数。
{
    if (gameTimeLeft <= 0) { // 如果倒计时已经没有剩余时间。
        finishGame(); // 结束当前小游戏。
        return;
    }
    --gameTimeLeft; // 把剩余时间减少 1 秒。
    gameTimeLabel->setText(QString::fromUtf8("时间：%1").arg(gameTimeLeft)); // 更新小游戏倒计时显示。
    if (gameTimeLeft <= 0) { // 如果本次减少后时间归零。
        finishGame(); // 结束当前小游戏。
    }
}
