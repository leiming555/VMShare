#include "mainwindow.h" // 引入 MainWindow 类声明。
#include <QCoreApplication> // 引入应用程序路径相关功能。
#include <QFrame> // 引入框架控件类。
#include <QHBoxLayout> // 引入水平布局类。
#include <QLabel> // 引入文本标签控件。
#include <QLineEdit> // 引入单行输入框控件。
#include <QProcess> // 引入进程管理完整定义，用来启动和停止相机子进程。
#include <QPushButton> // 引入按钮控件。
#include <QTimer> // 引入定时器类。
#include <QVBoxLayout> // 引入垂直布局类。

void MainWindow::initCameraPage(QWidget *cameraPage) // 定义初始化相机应用页面的函数。
{
    QVBoxLayout *cameraLayout = new QVBoxLayout(cameraPage); // 创建相机应用页垂直布局。
    QFrame *cameraPanel = new QFrame(cameraPage); // 创建相机页白色面板。
    cameraPanel->setObjectName(QStringLiteral("appPanel")); // 让相机页面板复用应用面板的圆角白色样式。
    cameraPanel->setMinimumHeight(398); // 设置相机面板最小高度。
    QVBoxLayout *cameraPanelLayout = new QVBoxLayout(cameraPanel); // 创建相机页面板垂直布局。
    cameraPanelLayout->setContentsMargins(14, 12, 14, 14); // 设置相机面板内部边距。
    cameraPanelLayout->setSpacing(8); // 设置相机面板内部控件间距。
    QHBoxLayout *cameraHeaderLayout = new QHBoxLayout(); // 创建相机页标题栏水平布局。
    QLabel *cameraTitleLabel = new QLabel(QString::fromUtf8("相机"), cameraPanel); // 创建相机页标题标签。
    cameraBackButton = new QPushButton(QString::fromUtf8("返回"), cameraPanel); // 创建相机页返回主屏按钮。
    cameraBackButton->setFixedSize(88, 38); // 设置相机页返回按钮尺寸。
    cameraBackButton->setStyleSheet(QStringLiteral("QPushButton{background:#eef6ff;color:#0a84ff;border:0;border-radius:12px;font-size:17px;font-weight:bold;}QPushButton:pressed{background:#dbeafe;}")); // 设置相机页返回按钮样式。
    cameraTitleLabel->setAlignment(Qt::AlignCenter); // 设置相机页标题居中。
    cameraTitleLabel->setStyleSheet(QStringLiteral("background:transparent;font-size:22px;font-weight:bold;")); // 设置相机页标题样式。
    QLabel *cameraHeaderSpacer = new QLabel(cameraPanel); // 创建相机页标题栏右侧占位控件。
    cameraHeaderSpacer->setFixedSize(88, 38); // 设置相机页标题栏右侧占位控件尺寸。
    cameraHeaderSpacer->setStyleSheet(QStringLiteral("background:transparent;")); // 设置相机页标题栏右侧占位控件透明。
    QHBoxLayout *cameraControlLayout = new QHBoxLayout(); // 创建相机控制区水平布局。
    QPushButton *cameraProcessButton = new QPushButton(QString::fromUtf8("启动相机子进程"), cameraPanel); // 创建可点击的相机子进程启动按钮。
    cameraProcessButton->setMinimumHeight(44); // 设置相机子进程启动按钮高度。
    cameraProcessButton->setStyleSheet(QStringLiteral("QPushButton{background:#e8f2ff;border:1px solid #b8d7ff;border-radius:14px;font-size:18px;font-weight:bold;color:#0a4f9c;}QPushButton:pressed{background:#d6eaff;}")); // 设置相机子进程启动按钮为浅蓝色提示块。
    cameraPreviewLabel = new QLabel(QString::fromUtf8("启动后这里显示子进程采集到的画面"), cameraPanel); // 创建主界面相机画面显示标签。
    cameraPreviewLabel->setMinimumHeight(210); // 设置主界面相机画面显示区域高度。
    cameraPreviewLabel->setAlignment(Qt::AlignCenter); // 设置主界面相机画面内容居中。
    cameraPreviewLabel->setWordWrap(true); // 允许主界面相机画面提示文字自动换行。
    cameraPreviewLabel->setScaledContents(false); // 不强制拉伸图片，避免画面比例变形。
    cameraPreviewLabel->setStyleSheet(QStringLiteral("background:#05070a;color:#f8fafc;border:2px solid #101820;border-radius:14px;font-size:22px;font-weight:bold;")); // 设置主界面相机画面区域为黑色取景框风格。
    openCameraButton = new QPushButton(QString::fromUtf8("启动相机"), cameraPanel); // 创建启动相机子进程按钮。
    openCameraButton->setMinimumHeight(44); // 设置启动相机按钮高度。
    takePhotoButton = new QPushButton(QString::fromUtf8("关闭相机"), cameraPanel); // 创建关闭相机子进程按钮。
    takePhotoButton->setMinimumHeight(44); // 设置关闭相机按钮高度。
    takePhotoButton->setEnabled(false); // 初始还没有相机子进程，所以禁用关闭按钮。
    cameraStatusLabel = new QLabel(QString::fromUtf8("相机未启动，主界面不会直接打开摄像头。"), cameraPanel); // 创建相机进程状态提示标签。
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
    cameraPanelLayout->addLayout(cameraControlLayout); // 把相机进程控制区放在底部。
    cameraLayout->setContentsMargins(34, 18, 34, 22); // 设置相机页外边距。
    cameraLayout->addWidget(cameraPanel); // 把相机面板加入相机应用页。
    // 相机页内部信号连接
    connect(cameraBackButton, &QPushButton::clicked, this, &MainWindow::showHomePage); // 点击相机页返回按钮时回到 iPad 主屏。
    connect(openCameraButton, &QPushButton::clicked, this, &MainWindow::startCameraProcess); // 点击启动相机按钮时启动独立相机子进程。
    connect(cameraProcessButton, &QPushButton::clicked, this, &MainWindow::startCameraProcess); // 点击相机子进程大按钮时也启动独立相机子进程。
    connect(takePhotoButton, &QPushButton::clicked, this, &MainWindow::stopCameraProcess); // 点击关闭相机按钮时请求独立相机子进程退出。
}

void MainWindow::startCameraProcess() // 定义启动独立相机子进程的函数。
{
    if (cameraProcess->state() != QProcess::NotRunning) { // 如果相机子进程已经在运行或正在启动。
        cameraStatusLabel->setText(QString::fromUtf8("相机子进程已经在运行。")); // 提示用户不要重复启动相机子进程。
        return; // 直接返回，避免重复创建相机子进程。
    }
    cameraStatusLabel->setText(QString::fromUtf8("正在启动相机子进程...")); // 在相机页显示正在启动提示。
    cameraPreviewLabel->setText(QString::fromUtf8("正在等待相机子进程采集画面...")); // 在画面区域提示正在等待第一帧。
    cameraOutputBuffer.clear(); // 清空上一次相机子进程残留的输出缓冲区。
    cameraReceivedOutput = false; // 重置相机子进程输出标记。
    cameraHasFrame = false; // 重置相机画面标记。
    cameraHadError = false; // 重置相机错误标记。
    cameraLastMessage.clear(); // 清空上一次相机子进程留下的诊断消息。
    openCameraButton->setEnabled(false); // 禁用启动按钮。
    takePhotoButton->setEnabled(true); // 启用关闭按钮。
    cameraProcess->setWorkingDirectory(QCoreApplication::applicationDirPath()); // 把相机子进程工作目录设置为当前程序所在目录。
    cameraProcess->start(QCoreApplication::applicationFilePath(), QStringList() << QStringLiteral("--camera")); // 启动当前程序自身，并传入相机子进程模式参数。
    QTimer::singleShot(800, this, [this]() { // 800 毫秒后异步检查相机子进程启动状态。
        if (cameraProcess->state() == QProcess::Starting) { // 如果相机子进程仍处于启动中。
            cameraStatusLabel->setText(QString::fromUtf8("相机子进程仍在启动，请稍等或查看错误提示。"));
        }
    });
    QTimer::singleShot(3000, this, [this]() { // 3 秒后检查相机子进程是否真的发回了诊断消息。
        if (cameraProcess->state() != QProcess::NotRunning && !cameraReceivedOutput) { // 如果子进程还在运行但没有任何输出。
            const QString errorText = QString::fromLocal8Bit(cameraProcess->readAllStandardError()).trimmed();
            const QString message = errorText.isEmpty() ? QString::fromUtf8("相机子进程已启动，但 3 秒内没有输出；请检查程序是否部署了最新版本。") : QString::fromUtf8("相机子进程没有标准输出，错误：%1").arg(errorText.right(260));
            cameraStatusLabel->setText(message);
            cameraPreviewLabel->setText(message);
        }
    });
}

void MainWindow::stopCameraProcess() // 定义停止独立相机子进程的函数。
{
    if (cameraProcess->state() == QProcess::NotRunning) { // 如果相机子进程已经没有运行。
        cameraStatusLabel->setText(QString::fromUtf8("相机子进程未运行。"));
        openCameraButton->setEnabled(true); // 确保启动按钮可用。
        takePhotoButton->setEnabled(false); // 确保关闭按钮不可用。
        return; // 直接返回，避免重复停止。
    }
    cameraStatusLabel->setText(QString::fromUtf8("正在关闭相机子进程...")); // 在相机页显示正在关闭提示。
    takePhotoButton->setEnabled(false); // 禁用关闭按钮。
    cameraProcess->terminate(); // 请求相机子进程正常退出。
    QTimer::singleShot(1000, this, [this]() { // 1 秒后检查相机子进程是否仍然没有退出。
        if (cameraProcess->state() != QProcess::NotRunning) { // 如果相机子进程仍在运行。
            cameraStatusLabel->setText(QString::fromUtf8("相机子进程无响应，正在强制结束。"));
            cameraProcess->kill(); // 强制结束相机子进程。
        }
    });
}

void MainWindow::handleCameraLine(const QString &line) // 定义处理相机子进程输出消息的函数。
{
    if (line.startsWith(QStringLiteral("frame:"))) { // 如果这一行是相机子进程发来的画面文件路径。
        const QString filePath = line.mid(QStringLiteral("frame:").length()); // 取出 frame: 后面的图片路径。
        QPixmap pixmap(filePath); // 从图片路径加载相机子进程采集到的画面。
        if (pixmap.isNull()) { // 如果图片加载失败。
            const QString message = QString::fromUtf8("相机画面加载失败：%1").arg(filePath);
            cameraHadError = true;
            cameraLastMessage = message;
            cameraStatusLabel->setText(message);
            cameraPreviewLabel->setText(QString::fromUtf8("相机画面文件已生成，但主界面加载失败：%1").arg(filePath));
            return;
        }
        cameraHasFrame = true; // 标记主界面已经成功收到过相机画面。
        cameraLastMessage = QString::fromUtf8("已接收相机子进程画面：%1").arg(filePath);
        cameraPreviewLabel->setPixmap(pixmap.scaled(cameraPreviewLabel->size(), Qt::KeepAspectRatio, Qt::SmoothTransformation)); // 把图片按比例缩放后显示到相机画面区域。
        cameraStatusLabel->setText(cameraLastMessage); // 在相机页显示已经收到画面。
    } else if (line.startsWith(QStringLiteral("message:"))) { // 如果这一行是相机子进程普通消息。
        const QString message = line.mid(QStringLiteral("message:").length());
        cameraLastMessage = message;
        cameraStatusLabel->setText(message);
        if (!cameraHasFrame) { // 如果还没有收到第一帧相机画面。
            cameraPreviewLabel->setText(message);
        }
    } else if (line.startsWith(QStringLiteral("error:"))) { // 如果这一行是相机子进程错误消息。
        const QString message = line.mid(QStringLiteral("error:").length());
        cameraHadError = true;
        cameraLastMessage = message;
        cameraStatusLabel->setText(message);
        cameraPreviewLabel->setText(message); // 把错误消息直接显示到预览框。
    } else { // 如果这一行不是约定格式。
        cameraLastMessage = line.right(260);
        cameraStatusLabel->setText(cameraLastMessage);
        if (!cameraHasFrame) {
            cameraPreviewLabel->setText(cameraLastMessage);
        }
    }
}
