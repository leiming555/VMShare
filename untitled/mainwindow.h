#ifndef MAINWINDOW_H // 如果还没有定义 MAINWINDOW_H，就继续编译这个头文件。
#define MAINWINDOW_H // 定义 MAINWINDOW_H，防止这个头文件被重复包含。
#include <QMainWindow> // 引入 Qt 主窗口基类。
#include <QString> // 引入 Qt 字符串类。
#include <QTimer> // 引入 Qt 定时器类，用来声明 KEY0 和 LED 轮询定时器。
#include <QVector> // 引入 Qt 动态数组类，用来保存小游戏格子按钮。

class QLabel; // 提前声明 QLabel，表示后面会用到文本标签类。
class QLineEdit; // 提前声明 QLineEdit，表示后面会用到单行输入框类。
class QLocalServer; // 提前声明 QLocalServer，表示后面会用到本地通信服务类。
class QLocalSocket; // 提前声明 QLocalSocket，表示后面会用到本地通信连接类。
class QProcess; // 提前声明 QProcess，表示后面会用到进程管理类。
class QProgressBar; // 提前声明 QProgressBar，表示后面会用到进度条类。
class QPushButton; // 提前声明 QPushButton，表示后面会用到按钮类。
class QSlider; // 提前声明 QSlider，表示后面会用到滑块控件类。
class QStackedWidget; // 提前声明 QStackedWidget，表示后面会用到页面切换容器。
class QTextEdit; // 提前声明 QTextEdit，表示后面会用到多行文本框类。
class QTimer; // 提前声明 QTimer，表示后面会用到时钟刷新定时器。

class MainWindow : public QMainWindow // 定义 MainWindow 类，并继承 Qt 的 QMainWindow。
{ // MainWindow 类定义开始。
public: // 下面是外部可以访问的成员。
    MainWindow(QWidget *parent = nullptr); // 构造函数，用来创建主窗口，parent 默认没有父窗口。
    ~MainWindow(); // 析构函数，用来在主窗口销毁时释放相关资源。

private slots: // 下面是 Qt 信号可以连接到的内部槽函数。
    void updateKeyLedState(); // 定时读取 KEY0 状态，并根据按键状态控制 LED。

private: // 下面是类内部使用的成员。
    void showHomePage(); // 切换到类似 iPad 的主屏页面。
    void showStatsPage(); // 切换到文件统计应用页面。
    void showSettingsPage(); // 切换到设置应用页面。
    void showCameraPage(); // 切换到相机应用页面。
    void showGamePage(); // 切换到小游戏应用页面。
    void showLockPage(); // 切换到桌面锁屏页面。
    void tryUnlock(); // 校验锁屏密码并尝试解锁桌面。
    void updateClock(); // 更新顶部状态栏时间。
    void loadBrightness(); // 从系统读取当前屏幕亮度。
    void applyBrightness(int value); // 把滑块亮度值写入系统亮度文件。
    void startGame(); // 开始小游戏并重置分数和倒计时。
    void finishGame(); // 结束小游戏并锁定所有格子。
    void handleGameTile(int index); // 处理小游戏格子按钮点击。
    void moveGameTarget(); // 随机移动小游戏里需要点击的目标格子。
    void updateGameCountdown(); // 更新小游戏倒计时。
    void startCameraProcess(); // 启动独立相机子进程。
    void stopCameraProcess(); // 停止独立相机子进程。
    void handleCameraLine(const QString &line); // 处理相机子进程输出的一行消息。
    void chooseInputFile(); // 选择需要统计的文本文件。
    void startWorkerProcess(); // 启动工作子进程的函数。
    void stopWorkerProcess(); // 停止工作子进程的函数。
    void acceptWorkerConnection(); // 接收工作子进程通信连接的函数。
    void readWorkerOutput(); // 读取工作子进程通信消息的函数。
    void handleWorkerLine(const QString &line); // 处理工作子进程单行消息的函数。
    void toggleLedState(); // 手动切换 LED 开关状态。
    void initHomePage(QWidget *homePage); // 初始化 iPad 主屏页面 UI 和信号连接。
    void initStatsPage(QWidget *statsPage); // 初始化文件统计应用页面 UI 和信号连接。
    void initCameraPage(QWidget *cameraPage); // 初始化相机应用页面 UI 和信号连接。
    void initSettingsPage(QWidget *settingsPage); // 初始化设置应用页面 UI 和信号连接。
    void initGamePage(QWidget *gamePage); // 初始化小游戏应用页面 UI 和信号连接。
    void initLockPage(QWidget *lockPage); // 初始化桌面锁屏页面 UI 和信号连接。
    QTimer *keyLedTimer; // 指向 KEY0 和 LED 轮询定时器的指针。
    QPushButton *ledControlButton; // 指向主屏 LED 控制按钮的指针。
    bool lastKeyPressed; // 保存上一次 KEY0 是否按下的状态，避免重复写 LED。
    bool ledOn; // 保存主屏 LED 控制按钮当前认为的 LED 开关状态。
    bool writeKeyLedDevice(const QByteArray &data); // 向 /dev/keyled 写入 LED 控制数据。
    QByteArray readKeyLedDevice(); // 从 /dev/keyled 读取 KEY0 当前状态。

    QLabel *timeLabel; // 指向顶部时间标签的指针。
    QLabel *statusLabel; // 指向状态文字标签的指针。
    QLabel *resultLabel; // 指向统计结果标签的指针。
    QLineEdit *filePathEdit; // 指向文件路径输入框的指针。
    QProgressBar *progressBar; // 指向任务进度条的指针。
    QTextEdit *logEdit; // 指向日志显示框的指针。
    QPushButton *backButton; // 指向应用页返回主屏按钮的指针。
    QPushButton *settingsBackButton; // 指向设置页返回主屏按钮的指针。
    QPushButton *cameraBackButton; // 指向相机页返回主屏按钮的指针。
    QPushButton *chooseButton; // 指向“选择文件”按钮的指针。
    QPushButton *startButton; // 指向“开始统计”按钮的指针。
    QPushButton *stopButton; // 指向“取消任务”按钮的指针。
    QLabel *cameraStatusLabel; // 指向相机状态提示标签的指针。
    QPushButton *openCameraButton; // 指向“启动相机进程”按钮的指针。
    QPushButton *takePhotoButton; // 指向“关闭相机进程”按钮的指针。
    QProcess *cameraProcess; // 指向独立相机子进程管理对象的指针。
    QLabel *cameraPreviewLabel; // 指向主界面相机画面显示标签的指针。
    QSlider *brightnessSlider; // 指向屏幕亮度滑块的指针。
    QLabel *brightnessValueLabel; // 指向亮度百分比显示标签的指针。
    QLabel *brightnessStatusLabel; // 指向亮度设置状态提示标签的指针。
    QPushButton *gameBackButton; // 指向小游戏页返回主屏按钮的指针。
    QPushButton *gameStartButton; // 指向小游戏开始按钮的指针。
    QLabel *gameScoreLabel; // 指向小游戏分数标签的指针。
    QLabel *gameTimeLabel; // 指向小游戏倒计时标签的指针。
    QLabel *gameStatusLabel; // 指向小游戏状态提示标签的指针。
    QVector<QPushButton *> gameButtons; // 保存小游戏页面中的全部格子按钮。
    QTimer *gameTimer; // 指向小游戏倒计时定时器的指针。
    QLabel *lockTimeLabel; // 指向锁屏页大号时间标签的指针。
    QLabel *lockDateLabel; // 指向锁屏页日期标签的指针。
    QLabel *lockStatusLabel; // 指向锁屏页状态提示标签的指针。
    QLineEdit *lockPasswordEdit; // 指向锁屏页密码输入框的指针。
    QStackedWidget *pageStack; // 指向主屏和应用页切换容器的指针。
    QTimer *clockTimer; // 指向顶部时钟刷新定时器的指针。
    QProcess *workerProcess; // 指向工作子进程管理对象的指针。
    QLocalServer *localServer; // 指向主进程本地通信服务的指针。
    QLocalSocket *workerSocket; // 指向工作子进程通信连接的指针。
    QString brightnessPath; // 保存 Linux 背光亮度文件路径。
    int maxBrightnessValue; // 保存 Linux 背光最大亮度值。
    int gameScore; // 保存小游戏当前分数。
    int gameTimeLeft; // 保存小游戏剩余秒数。
    int gameTargetIndex; // 保存小游戏当前目标格子的索引。
    bool cameraReceivedOutput; // 保存相机子进程是否已经输出过诊断消息。
    bool cameraHasFrame; // 保存相机子进程是否已经成功回传过画面。
    bool cameraHadError; // 保存相机子进程本次运行是否已经报告过错误。
    QString socketBuffer; // 保存套接字尚未拼成完整一行的残留数据。
    QString serverName; // 保存本次任务使用的本地通信服务名。
    QString cameraOutputBuffer; // 保存相机子进程尚未拼成完整一行的输出数据。
    QString cameraLastMessage; // 保存相机子进程本次运行最后一条诊断消息。
}; // MainWindow 类定义结束。

#endif // MAINWINDOW_H // 结束头文件防重复包含判断。
