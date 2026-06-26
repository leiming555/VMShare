#include "mainwindow.h" // 引入 MainWindow 类声明。
#include <QDir> // 引入目录类，用来查找 Linux 背光设备目录。
#include <QFile> // 引入文件类，用来读写 Linux 背光亮度文件。
#include <QFrame> // 引入框架控件类。
#include <QHBoxLayout> // 引入水平布局类。
#include <QLabel> // 引入文本标签控件。
#include <QSlider> // 引入滑块控件，用来调节屏幕亮度。
#include <QPushButton> // 引入按钮控件。
#include <QVBoxLayout> // 引入垂直布局类。

void MainWindow::initSettingsPage(QWidget *settingsPage) // 定义初始化设置应用页面的函数。
{
    QVBoxLayout *settingsLayout = new QVBoxLayout(settingsPage); // 创建设置应用页垂直布局。
    QFrame *settingsPanel = new QFrame(settingsPage); // 创建设置页白色面板。
    settingsPanel->setObjectName(QStringLiteral("appPanel")); // 让设置页面板复用应用面板的圆角白色样式。
    settingsPanel->setMinimumHeight(390); // 设置设置面板最小高度。
    QVBoxLayout *settingsPanelLayout = new QVBoxLayout(settingsPanel); // 创建设置页面板垂直布局。
    settingsPanelLayout->setContentsMargins(22, 16, 22, 22); // 设置设置面板内部边距。
    settingsPanelLayout->setSpacing(18); // 设置设置面板内部控件间距。
    QHBoxLayout *settingsHeaderLayout = new QHBoxLayout(); // 创建设置页标题栏水平布局。
    QLabel *settingsTitleLabel = new QLabel(QString::fromUtf8("设置"), settingsPanel); // 创建设置页标题标签。
    settingsBackButton = new QPushButton(QString::fromUtf8("返回"), settingsPanel); // 创建设置页返回主屏按钮。
    settingsBackButton->setFixedSize(88, 38); // 设置设置页返回按钮尺寸。
    settingsBackButton->setStyleSheet(QStringLiteral("QPushButton{background:#eef6ff;color:#0a84ff;border:0;border-radius:12px;font-size:17px;font-weight:bold;}QPushButton:pressed{background:#dbeafe;}")); // 设置设置页返回按钮样式。
    settingsTitleLabel->setAlignment(Qt::AlignCenter); // 设置设置页标题居中。
    settingsTitleLabel->setStyleSheet(QStringLiteral("background:transparent;font-size:22px;font-weight:bold;")); // 设置设置页标题样式。
    QLabel *settingsHeaderSpacer = new QLabel(settingsPanel); // 创建设置页标题栏右侧占位控件。
    settingsHeaderSpacer->setFixedSize(88, 38); // 设置设置页标题栏右侧占位控件尺寸。
    settingsHeaderSpacer->setStyleSheet(QStringLiteral("background:transparent;")); // 设置设置页标题栏占位控件透明。
    QLabel *brightnessTitleLabel = new QLabel(QString::fromUtf8("屏幕亮度"), settingsPanel); // 创建亮度设置标题标签。
    brightnessTitleLabel->setStyleSheet(QStringLiteral("background:transparent;font-size:20px;font-weight:bold;")); // 设置亮度标题标签样式。
    brightnessSlider = new QSlider(Qt::Horizontal, settingsPanel); // 创建水平亮度滑块。
    brightnessSlider->setRange(5, 100); // 设置亮度滑块范围为 5% 到 100%。
    brightnessSlider->setSingleStep(5); // 设置键盘或步进操作时每次改变 5%。
    brightnessSlider->setPageStep(10); // 设置页面步进操作时每次改变 10%。
    brightnessSlider->setMinimumHeight(48); // 设置滑块高度，方便触摸屏手指操作。
    brightnessSlider->setStyleSheet(QStringLiteral("QSlider::groove:horizontal{height:10px;background:#d5dbe3;border-radius:5px;}QSlider::sub-page:horizontal{background:#0a84ff;border-radius:5px;}QSlider::handle:horizontal{background:white;border:1px solid #8aa0b8;width:34px;margin:-13px 0;border-radius:17px;}")); // 设置亮度滑块为较大的触摸友好样式。
    brightnessValueLabel = new QLabel(QString::fromUtf8("亮度：--%"), settingsPanel); // 创建亮度百分比显示标签。
    brightnessValueLabel->setAlignment(Qt::AlignCenter); // 设置亮度百分比标签居中。
    brightnessValueLabel->setStyleSheet(QStringLiteral("background:transparent;font-size:28px;font-weight:bold;color:#0a84ff;")); // 设置亮度百分比标签样式。
    brightnessStatusLabel = new QLabel(QString::fromUtf8("正在读取背光设备..."), settingsPanel); // 创建亮度状态提示标签。
    brightnessStatusLabel->setWordWrap(true); // 允许亮度状态提示自动换行。
    brightnessStatusLabel->setStyleSheet(QStringLiteral("background:transparent;font-size:16px;color:#314155;")); // 设置亮度状态提示样式。
    QLabel *brightnessHintLabel = new QLabel(QString::fromUtf8("i.MX6ULL 上通过 /sys/class/backlight 写入亮度；如果失败，请检查运行权限。"), settingsPanel); // 创建亮度设置说明标签。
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
    settingsLayout->setContentsMargins(34, 18, 34, 22); // 设置设置页外边距。
    settingsLayout->addWidget(settingsPanel); // 把设置面板加入设置页。
    // 设置页内部信号连接
    connect(settingsBackButton, &QPushButton::clicked, this, &MainWindow::showHomePage); // 点击设置页返回按钮时回到 iPad 主屏。
    connect(brightnessSlider, &QSlider::valueChanged, this, &MainWindow::applyBrightness); // 亮度滑块变化时立即应用屏幕亮度。
}

void MainWindow::loadBrightness() // 定义读取系统亮度的函数。
{
    brightnessPath.clear(); // 清空旧的亮度文件路径。
    maxBrightnessValue = 0; // 清空旧的最大亮度值。
    QDir backlightRoot(QStringLiteral("/sys/class/backlight")); // 创建 Linux 背光设备根目录对象。
    const QStringList devices = backlightRoot.entryList(QDir::Dirs | QDir::NoDotAndDotDot); // 读取背光设备目录下的设备列表。
    if (devices.isEmpty()) { // 如果没有找到任何背光设备。
        brightnessSlider->blockSignals(true); // 临时阻止滑块信号。
        brightnessSlider->setValue(60); // 在非目标板环境下给滑块一个模拟默认亮度。
        brightnessSlider->blockSignals(false); // 恢复滑块信号。
        brightnessValueLabel->setText(QString::fromUtf8("亮度：60%")); // 显示模拟亮度百分比。
        brightnessStatusLabel->setText(QString::fromUtf8("未找到 /sys/class/backlight，当前为调试模拟模式。")); // 提示当前没有真实背光设备。
        return;
    }
    const QString devicePath = backlightRoot.absoluteFilePath(devices.first()); // 使用找到的第一个背光设备目录。
    QFile maxFile(devicePath + QStringLiteral("/max_brightness")); // 创建最大亮度文件对象。
    if (!maxFile.open(QIODevice::ReadOnly | QIODevice::Text)) { // 如果最大亮度文件打不开。
        brightnessStatusLabel->setText(QString::fromUtf8("无法读取最大亮度：%1").arg(maxFile.errorString()));
        return;
    }
    bool ok = false; // 创建转换成功标记。
    const int maxValue = QString::fromUtf8(maxFile.readAll()).trimmed().toInt(&ok); // 读取最大亮度文本并转换成整数。
    if (!ok || maxValue <= 0) { // 如果最大亮度不是有效正整数。
        brightnessStatusLabel->setText(QString::fromUtf8("最大亮度值无效。"));
        return;
    }
    brightnessPath = devicePath + QStringLiteral("/brightness"); // 保存实际亮度文件路径。
    maxBrightnessValue = maxValue; // 保存实际最大亮度值。
    QFile currentFile(brightnessPath); // 创建当前亮度文件对象。
    if (!currentFile.open(QIODevice::ReadOnly | QIODevice::Text)) { // 如果当前亮度文件打不开。
        brightnessStatusLabel->setText(QString::fromUtf8("无法读取当前亮度：%1").arg(currentFile.errorString()));
        return;
    }
    int currentValue = QString::fromUtf8(currentFile.readAll()).trimmed().toInt(&ok); // 读取当前亮度文本并转换成整数。
    if (!ok) { // 如果当前亮度不是有效整数。
        currentValue = maxBrightnessValue; // 使用最大亮度作为兜底值。
    }
    int percent = currentValue * 100 / maxBrightnessValue; // 把系统亮度值换算成百分比。
    if (percent < 5) { // 如果换算后的亮度低于滑块下限。
        percent = 5;
    }
    if (percent > 100) { // 如果换算后的亮度高于 100%。
        percent = 100;
    }
    brightnessSlider->blockSignals(true); // 临时阻止滑块信号，避免读取亮度时反向写系统文件。
    brightnessSlider->setValue(percent); // 把滑块设置到当前系统亮度百分比。
    brightnessSlider->blockSignals(false); // 恢复滑块信号。
    brightnessValueLabel->setText(QString::fromUtf8("亮度：%1%").arg(percent)); // 显示当前亮度百分比。
    brightnessStatusLabel->setText(QString::fromUtf8("已连接背光设备：%1").arg(devices.first())); // 显示当前使用的背光设备名。
}

void MainWindow::applyBrightness(int value) // 定义应用屏幕亮度的函数。
{
    brightnessValueLabel->setText(QString::fromUtf8("亮度：%1%").arg(value)); // 先更新界面上的亮度百分比。
    if (brightnessPath.isEmpty() || maxBrightnessValue <= 0) { // 如果当前没有可写的真实背光设备。
        brightnessStatusLabel->setText(QString::fromUtf8("调试模拟模式：目标板上会写入 /sys/class/backlight。"));
        return;
    }
    int rawValue = value * maxBrightnessValue / 100; // 把百分比亮度换算成系统背光原始值。
    if (rawValue < 1) { // 如果换算出的原始亮度小于 1。
        rawValue = 1;
    }
    QFile brightnessFile(brightnessPath); // 创建亮度文件对象。
    if (!brightnessFile.open(QIODevice::WriteOnly | QIODevice::Text | QIODevice::Truncate)) { // 如果亮度文件无法写入。
        brightnessStatusLabel->setText(QString::fromUtf8("写入亮度失败：%1").arg(brightnessFile.errorString()));
        return;
    }
    const QByteArray data = QByteArray::number(rawValue); // 把原始亮度值转换成字节数据。
    if (brightnessFile.write(data) == -1) { // 如果写入亮度文件失败。
        brightnessStatusLabel->setText(QString::fromUtf8("写入亮度失败：%1").arg(brightnessFile.errorString()));
        return;
    }
    brightnessFile.close(); // 关闭亮度文件。
    brightnessStatusLabel->setText(QString::fromUtf8("已设置亮度：%1%（原始值 %2/%3）").arg(value).arg(rawValue).arg(maxBrightnessValue)); // 显示亮度设置成功和实际写入值。
}
