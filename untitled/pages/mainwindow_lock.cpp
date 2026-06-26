#include "mainwindow.h" // 引入 MainWindow 类声明。
#include <QGridLayout> // 引入网格布局类，用来摆放锁屏数字键盘。
#include <QLabel> // 引入文本标签控件。
#include <QLineEdit> // 引入单行输入框控件。
#include <QPushButton> // 引入按钮控件。
#include <QStringList> // 引入 Qt 字符串列表类。
#include <QVBoxLayout> // 引入垂直布局类。

void MainWindow::initLockPage(QWidget *lockPage) // 定义初始化桌面锁屏页面的函数。
{
    QVBoxLayout *lockLayout = new QVBoxLayout(lockPage); // 创建锁屏页垂直布局。
    QLabel *lockTitleLabel = new QLabel(QString::fromUtf8("桌面已锁定"), lockPage); // 创建锁屏页标题标签。
    lockTitleLabel->setAlignment(Qt::AlignCenter); // 设置锁屏标题居中。
    lockTitleLabel->setStyleSheet(QStringLiteral("font-size:20px;font-weight:bold;")); // 设置锁屏标题字体样式。
    lockTimeLabel = new QLabel(lockPage); // 创建锁屏页大号时间标签。
    lockTimeLabel->setAlignment(Qt::AlignCenter); // 设置锁屏时间居中。
    lockTimeLabel->setStyleSheet(QStringLiteral("font-size:50px;font-weight:bold;")); // 设置锁屏时间为大号字体。
    lockDateLabel = new QLabel(lockPage); // 创建锁屏页日期标签。
    lockDateLabel->setAlignment(Qt::AlignCenter); // 设置锁屏日期居中。
    lockDateLabel->setStyleSheet(QStringLiteral("font-size:18px;color:#d1d5db;")); // 设置锁屏日期字体样式。
    lockPasswordEdit = new QLineEdit(lockPage); // 创建锁屏页密码输入框。
    lockPasswordEdit->setFixedWidth(280); // 设置锁屏密码输入框宽度。
    lockPasswordEdit->setEchoMode(QLineEdit::Password); // 设置密码输入框隐藏输入内容。
    lockPasswordEdit->setAlignment(Qt::AlignCenter); // 设置密码输入内容居中。
    lockPasswordEdit->setPlaceholderText(QString::fromUtf8("输入密码")); // 设置密码输入框占位提示。
    QPushButton *unlockButton = new QPushButton(QString::fromUtf8("解锁"), lockPage); // 创建锁屏页解锁按钮。
    unlockButton->setFixedWidth(280); // 设置解锁按钮宽度与密码框一致。
    unlockButton->setFixedHeight(38); // 设置解锁按钮高度。
    QGridLayout *lockKeypadLayout = new QGridLayout(); // 创建锁屏页触摸数字键盘布局。
    lockKeypadLayout->setHorizontalSpacing(8); // 设置锁屏数字键盘横向间距。
    lockKeypadLayout->setVerticalSpacing(6); // 设置锁屏数字键盘纵向间距。
    lockKeypadLayout->setContentsMargins(0, 0, 0, 0); // 去掉锁屏数字键盘外边距。
    lockKeypadLayout->setAlignment(Qt::AlignHCenter); // 让锁屏数字键盘整体水平居中。
    lockStatusLabel = new QLabel(QString::fromUtf8("请输入密码解锁桌面"), lockPage); // 创建锁屏页状态提示标签。
    lockStatusLabel->setAlignment(Qt::AlignCenter); // 设置锁屏状态提示居中。
    lockStatusLabel->setWordWrap(true); // 允许锁屏状态提示自动换行。
    lockStatusLabel->setStyleSheet(QStringLiteral("font-size:16px;color:#d1d5db;")); // 设置锁屏状态提示字体样式。
    const QStringList lockKeyTexts = QStringList() << QStringLiteral("1") << QStringLiteral("2") << QStringLiteral("3") << QStringLiteral("4") << QStringLiteral("5") << QStringLiteral("6") << QStringLiteral("7") << QStringLiteral("8") << QStringLiteral("9") << QString::fromUtf8("清空") << QStringLiteral("0") << QString::fromUtf8("删除"); // 准备锁屏数字键盘按钮文字。
    for (int index = 0; index < lockKeyTexts.size(); ++index) { // 遍历创建锁屏数字键盘按钮。
        const QString keyText = lockKeyTexts.at(index); // 读取当前数字键盘按钮文字。
        QPushButton *keyButton = new QPushButton(keyText, lockPage); // 创建一个锁屏数字键盘按钮。
        keyButton->setFixedSize(78, 34); // 设置锁屏数字键盘按钮尺寸。
        keyButton->setStyleSheet(QStringLiteral("QPushButton{background:#1f2937;color:white;border:1px solid #4b5563;border-radius:10px;font-size:18px;font-weight:bold;padding:0;}QPushButton:pressed{background:#374151;}")); // 设置锁屏数字键盘按钮样式。
        lockKeypadLayout->addWidget(keyButton, index / 3, index % 3); // 把当前按钮放入三列数字键盘布局。
        connect(keyButton, &QPushButton::clicked, this, [this, keyText]() { // 点击数字键盘按钮时执行这个匿名函数。
            if (keyText == QString::fromUtf8("清空")) { // 如果点击的是清空按钮。
                lockPasswordEdit->clear(); // 清空当前锁屏密码输入。
                return;
            }
            if (keyText == QString::fromUtf8("删除")) { // 如果点击的是删除按钮。
                QString text = lockPasswordEdit->text(); // 读取当前锁屏密码文本。
                text.chop(1); // 删除当前密码文本最后一个字符。
                lockPasswordEdit->setText(text); // 把删除后的密码文本写回输入框。
                return;
            }
            lockPasswordEdit->setText(lockPasswordEdit->text() + keyText); // 把点击的数字追加到密码输入框。
        });
    }
    lockLayout->setContentsMargins(32, 12, 32, 14); // 设置锁屏页内边距。
    lockLayout->setSpacing(6); // 设置锁屏页控件间距。
    lockLayout->addStretch(); // 在锁屏页顶部加入弹性空白。
    lockLayout->addWidget(lockTitleLabel); // 把锁屏标题加入锁屏页。
    lockLayout->addWidget(lockTimeLabel); // 把锁屏大号时间加入锁屏页。
    lockLayout->addWidget(lockDateLabel); // 把锁屏日期加入锁屏页。
    lockLayout->addSpacing(6); // 在日期和密码框之间加入间距。
    lockLayout->addWidget(lockPasswordEdit, 0, Qt::AlignHCenter); // 把密码输入框居中加入锁屏页。
    lockLayout->addLayout(lockKeypadLayout); // 把触摸数字键盘加入锁屏页。
    lockLayout->addWidget(unlockButton, 0, Qt::AlignHCenter); // 把解锁按钮居中加入锁屏页。
    lockLayout->addWidget(lockStatusLabel); // 把锁屏状态提示加入锁屏页。
    lockLayout->addStretch(); // 在锁屏页底部加入弹性空白。
    // 锁屏页内部信号连接
    connect(unlockButton, &QPushButton::clicked, this, &MainWindow::tryUnlock); // 点击解锁按钮时校验锁屏密码。
    connect(lockPasswordEdit, &QLineEdit::returnPressed, this, &MainWindow::tryUnlock); // 在密码框按回车时校验锁屏密码。
}

void MainWindow::tryUnlock() // 定义尝试解锁桌面的函数。
{
    if (lockPasswordEdit->text() == QStringLiteral("1234")) { // 如果用户输入的密码等于默认密码 1234。
        lockPasswordEdit->clear(); // 解锁成功后清空密码输入框。
        lockStatusLabel->setText(QString::fromUtf8("解锁成功")); // 更新锁屏页状态提示。
        showHomePage(); // 解锁成功后回到主屏页面。
        return;
    }
    lockPasswordEdit->clear(); // 密码错误后清空密码输入框。
    lockStatusLabel->setText(QString::fromUtf8("密码错误，请重新输入。")); // 显示密码错误提示。
    lockPasswordEdit->setFocus(); // 把焦点重新放回密码输入框。
}
