#ifndef MAINWINDOW_H // 如果还没有定义 MAINWINDOW_H，就继续编译这个头文件。
#define MAINWINDOW_H // 定义 MAINWINDOW_H，防止这个头文件被重复包含。

#include <QMainWindow> // 引入 Qt 主窗口基类。

class QLabel; // 提前声明 QLabel，表示后面会用到文本标签类。
class QProcess; // 提前声明 QProcess，表示后面会用到进程管理类。
class QPushButton; // 提前声明 QPushButton，表示后面会用到按钮类。

class MainWindow : public QMainWindow // 定义 MainWindow 类，并继承 Qt 的 QMainWindow。
{ // MainWindow 类定义开始。
public: // 下面是外部可以访问的成员。
    MainWindow(QWidget *parent = nullptr); // 构造函数，用来创建主窗口，parent 默认没有父窗口。
    ~MainWindow(); // 析构函数，用来在主窗口销毁时释放相关资源。

private: // 下面是类内部使用的成员。
    void startChildProcess(); // 启动子进程的函数。
    QLabel *messageLabel; // 指向界面文字标签的指针。
    QPushButton *startButton; // 指向“启动子进程”按钮的指针。
    QProcess *childProcess; // 指向子进程管理对象的指针。
}; // MainWindow 类定义结束。

#endif // MAINWINDOW_H // 结束头文件防重复包含判断。
