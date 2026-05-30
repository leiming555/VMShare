#include "mainwindow.h" // 引入 MainWindow 类声明。
#include <QCoreApplication> // 引入应用程序路径相关功能。
#include <QLabel> // 引入文本标签控件。
#include <QProcess> // 引入 Qt 进程管理类。
#include <QPushButton> // 引入按钮控件。
#include <QString> // 引入 Qt 字符串类。
#include <QStringList> // 引入 Qt 字符串列表类。
#include <QVBoxLayout> // 引入垂直布局类。
#include <QWidget> // 引入基础窗口控件类。

MainWindow::MainWindow(QWidget *parent) // 定义 MainWindow 构造函数，parent 是父窗口指针。
    : QMainWindow(parent), // 调用 QMainWindow 的构造函数。
      messageLabel(nullptr), // 初始化文字标签指针为空。
      startButton(nullptr), // 初始化按钮指针为空。
      childProcess(nullptr) // 初始化子进程指针为空。
{ // 构造函数函数体开始。
    resize(420, 300); // 设置主窗口的初始宽度和高度。
    setWindowTitle(QString::fromUtf8("\xE4\xB8\xBB\xE8\xBF\x9B\xE7\xA8\x8B")); // 设置窗口标题为“主进程”。
    QWidget *centralWidget = new QWidget(this); // 创建中心控件，并把主窗口作为父对象。
    QVBoxLayout *layout = new QVBoxLayout(centralWidget); // 创建垂直布局，并安装到中心控件上。
    messageLabel = new QLabel(QString::fromUtf8("\xE4\xB8\xBB\xE8\xBF\x9B\xE7\xA8\x8B\xEF\xBC\x9A\xE4\xBD\xA0\xE5\xA5\xBD"), centralWidget); // 创建文字标签，初始显示“主进程：你好”。
    messageLabel->setAlignment(Qt::AlignCenter); // 设置标签文字水平和垂直居中。
    messageLabel->setWordWrap(true); // 允许标签文字自动换行，避免状态文字太长显示不全。
    messageLabel->setStyleSheet("font-size: 24px;"); // 设置标签文字大小为 24 像素。
    startButton = new QPushButton(QString::fromUtf8("\xE5\x90\xAF\xE5\x8A\xA8\xE5\xAD\x90\xE8\xBF\x9B\xE7\xA8\x8B"), centralWidget); // 创建“启动子进程”按钮。
    startButton->setMinimumHeight(40); // 设置按钮的最小高度。
    startButton->setMaximumWidth(160); // 设置按钮的最大宽度。
    childProcess = new QProcess(this); // 创建 QProcess 对象，用来启动和管理子进程。
    layout->addStretch(); // 在上方加入弹性空白，让内容整体居中。
    layout->addWidget(messageLabel); // 把文字标签加入垂直布局。
    layout->addSpacing(20); // 在文字标签和按钮之间加入 20 像素间距。
    layout->addWidget(startButton, 0, Qt::AlignCenter); // 把按钮加入布局，并让按钮水平居中。
    layout->addStretch(); // 在下方加入弹性空白，让内容整体居中。
    setCentralWidget(centralWidget); // 把中心控件设置为主窗口的主要显示区域。
    connect(startButton, &QPushButton::clicked, this, &MainWindow::startChildProcess); // 点击按钮时调用 startChildProcess 函数。
    connect(childProcess, &QProcess::started, this, [this]() { // 当子进程成功启动时执行这个匿名函数。
        messageLabel->setText(QString::fromUtf8("\xE5\xB7\xB2\xE5\x90\xAF\xE5\x8A\xA8\xE5\xAD\x90\xE8\xBF\x9B\xE7\xA8\x8B\nPID: %1").arg(childProcess->processId())); // 在主窗口显示子进程已经启动和进程号。
    }); // 子进程启动信号连接结束。
    connect(childProcess, QOverload<int, QProcess::ExitStatus>::of(&QProcess::finished), // 监听子进程结束信号。
            this, [this](int exitCode, QProcess::ExitStatus exitStatus) { // 子进程结束后执行这个匿名函数。
        const QString statusText = exitStatus == QProcess::NormalExit ? QString::fromUtf8("\xE6\xAD\xA3\xE5\xB8\xB8\xE9\x80\x80\xE5\x87\xBA") : QString::fromUtf8("\xE5\xBC\x82\xE5\xB8\xB8\xE9\x80\x80\xE5\x87\xBA"); // 根据退出状态生成“正常退出”或“异常退出”。
        messageLabel->setText(QString::fromUtf8("\xE5\xAD\x90\xE8\xBF\x9B\xE7\xA8\x8B\xE5\xB7\xB2\xE7\xBB\x93\xE6\x9D\x9F\n%1\xEF\xBC\x8C\xE9\x80\x80\xE5\x87\xBA\xE7\xA0\x81\xEF\xBC\x9A%2").arg(statusText).arg(exitCode)); // 在主窗口显示子进程结束状态和退出码。
        startButton->setEnabled(true); // 子进程结束后重新启用按钮。
    }); // 子进程结束信号连接结束。
    connect(childProcess, &QProcess::errorOccurred, this, [this](QProcess::ProcessError error) { // 当子进程发生错误时执行这个匿名函数。
        Q_UNUSED(error); // 标记 error 当前没有使用，避免编译警告。
        messageLabel->setText(QString::fromUtf8("\xE5\xAD\x90\xE8\xBF\x9B\xE7\xA8\x8B\xE5\x90\xAF\xE5\x8A\xA8\xE5\xA4\xB1\xE8\xB4\xA5\n%1").arg(childProcess->errorString())); // 在主窗口显示启动失败和错误原因。
        startButton->setEnabled(true); // 出错后重新启用按钮。
    }); // 错误信号连接结束。
} // 构造函数函数体结束。

MainWindow::~MainWindow() // 定义 MainWindow 析构函数。
{ // 析构函数函数体开始。
} // 析构函数函数体结束。

void MainWindow::startChildProcess() // 定义启动子进程的函数。
{ // startChildProcess 函数体开始。
    if (childProcess->state() != QProcess::NotRunning) { // 如果子进程已经在运行，就不重复启动。
        return; // 直接返回，避免重复启动多个子进程。
    } // 子进程运行状态判断结束。
    messageLabel->setText(QString::fromUtf8("\xE6\xAD\xA3\xE5\x9C\xA8\xE5\x90\xAF\xE5\x8A\xA8\xE5\xAD\x90\xE8\xBF\x9B\xE7\xA8\x8B...")); // 在界面上显示“正在启动子进程...”。
    startButton->setEnabled(false); // 禁用按钮，防止子进程运行期间重复点击。
    childProcess->start(QCoreApplication::applicationFilePath(), QStringList() << QStringLiteral("--child")); // 启动当前程序自身，并传入 "--child" 参数进入子进程窗口模式。
} // startChildProcess 函数体结束。
