#include "mainwindow.h" // 引入主窗口类的声明。
#include <QApplication> // 引入 Qt 应用程序类。
#include <QLabel> // 引入文本标签控件类。
#include <QString> // 引入 Qt 字符串类。
#include <QVBoxLayout> // 引入垂直布局类。
#include <QWidget> // 引入基础窗口控件类。

int main(int argc, char *argv[]) // 程序入口函数，argc 和 argv 保存启动参数。
{ // main 函数开始。
    QApplication a(argc, argv); // 创建 Qt 应用程序对象，主进程和子进程都需要它来显示窗口。
    if (argc > 1 && QString::fromLatin1(argv[1]) == QStringLiteral("--child")) { // 如果带有 "--child" 参数，就进入子进程窗口模式。
        QWidget childWindow; // 创建子进程自己的窗口对象。
        childWindow.resize(320, 200); // 设置子进程窗口的初始宽度和高度。
        childWindow.setWindowTitle(QString::fromUtf8("\xE5\xAD\x90\xE8\xBF\x9B\xE7\xA8\x8B")); // 设置子进程窗口标题为“子进程”。
        QVBoxLayout layout(&childWindow); // 创建垂直布局，并安装到子进程窗口上。
        QLabel label(QString::fromUtf8("\xE5\xAD\x90\xE8\xBF\x9B\xE7\xA8\x8B\xEF\xBC\x9A\xE4\xBD\xA0\xE5\xA5\xBD"), &childWindow); // 创建标签，显示“子进程：你好”。
        label.setAlignment(Qt::AlignCenter); // 设置标签文字水平和垂直居中。
        label.setStyleSheet("font-size: 32px;"); // 设置标签文字大小为 32 像素。
        layout.addWidget(&label); // 把标签加入子进程窗口的布局中。
        childWindow.show(); // 显示子进程窗口。
        return a.exec(); // 进入子进程窗口的事件循环，直到子进程窗口关闭。
    } // 子进程窗口模式判断结束。
    MainWindow w; // 创建主窗口对象。
    w.show(); // 显示主窗口。
    return a.exec(); // 进入主进程窗口的事件循环，让窗口持续响应用户操作。
} // main 函数结束。
