/******************************************************************
Copyright © Deng Zhimao Co., Ltd. 1990-2021. All rights reserved.
* @projectName   05_opencv_camera
* @brief         mainwindow.cpp
* @author        Deng Zhimao
* @email         1252699831@qq.com
* @net           www.openedv.com
* @date          2021-03-17
*******************************************************************/
#include "mainwindow.h"
#include <QGuiApplication>
#include <QScreen>
#include <QFile>
#include <QPixmap>
#include <QBuffer>
#include <QPainter>
#include <QDebug>
#include <QBuffer>
#include "camera.h"

/* =================================================================
 *  【新增】PhotoViewer 类的实现
 * ================================================================= */

PhotoViewer::PhotoViewer(QWidget *parent) : QWidget(parent), m_currentIndex(0)
{
    // 设置全屏、无边框、黑色背景
    this->setWindowFlags(Qt::Window | Qt::FramelessWindowHint);
    this->setWindowState(Qt::WindowFullScreen);
    this->setAttribute(Qt::WA_DeleteOnClose); // 关闭时自动释放内存
    this->setStyleSheet("background-color: black;");
}

void PhotoViewer::loadPhotos(const QString &folderPath)
{
    QDir dir(folderPath);
    // 扫描 PNG 和 JPG 文件
    QStringList filters;
    filters << "*.png" << "*.jpg" << "*.jpeg";

    // 获取文件列表，按时间倒序排列（最新的在前面）
    m_photoList = dir.entryInfoList(filters, QDir::Files, QDir::Time);

    if (m_photoList.isEmpty()) {
        qDebug() << "目录为空，没有照片";
        // 可以显示一个默认的文本，或者直接关闭
    } else {
        m_currentIndex = 0; // 默认显示最新的一张
        showImage(m_currentIndex);
    }
}

void PhotoViewer::showImage(int index)
{
    if (index >= 0 && index < m_photoList.size()) {
        QString path = m_photoList.at(index).absoluteFilePath();
        QPixmap pix(path);

        // 获取屏幕尺寸
        QScreen *screen = QGuiApplication::primaryScreen();

        // 缩放图片适应屏幕，保持比例
        if (!pix.isNull()) {
            m_currentPixmap = pix.scaled(screen->size(), Qt::KeepAspectRatio, Qt::SmoothTransformation);
            this->update(); // 触发 paintEvent 重绘
        }
    }
}

void PhotoViewer::paintEvent(QPaintEvent *)
{
    QPainter painter(this);

    if (m_currentPixmap.isNull()) {
        painter.setPen(Qt::white);
        painter.drawText(rect(), Qt::AlignCenter, "没有照片\n点击屏幕退出");
        return;
    }

    // 将图片绘制在屏幕中央
    int x = (this->width() - m_currentPixmap.width()) / 2;
    int y = (this->height() - m_currentPixmap.height()) / 2;
    painter.drawPixmap(x, y, m_currentPixmap);

    // 绘制一些提示文字 (如：1/5)
    painter.setPen(Qt::green);
    QString info = QString("%1 / %2").arg(m_currentIndex + 1).arg(m_photoList.size());
    painter.drawText(20, 40, info);
    painter.drawText(20, 70, "左右滑动切换，点击顶部退出");
}

// 鼠标按下：记录起始点
void PhotoViewer::mousePressEvent(QMouseEvent *event)
{
    m_startPos = event->pos();

    // 如果点击了屏幕最上方区域 (例如前50像素)，则退出查看器
    if (event->pos().y() < 50) {
        this->close();
    }
}

// 鼠标释放：计算滑动距离，判断是上一张还是下一张
void PhotoViewer::mouseReleaseEvent(QMouseEvent *event)
{
    int deltaX = event->pos().x() - m_startPos.x();
    int threshold = 50; // 滑动超过 50 像素才算有效

    if (qAbs(deltaX) > threshold) {
        if (deltaX > 0) {
            // 向右滑 -> 上一张 (Previous)
            // 注意：因为列表是按时间倒序（最新的在0），所以上一张意味着“更新的”还是“更旧的”取决于你的习惯。
            // 这里我们逻辑是：index减小
            if (m_currentIndex > 0) {
                m_currentIndex--;
                showImage(m_currentIndex);
            } else {
                qDebug() << "已经是第一张了";
            }
        } else {
            // 向左滑 -> 下一张 (Next)
            if (m_currentIndex < m_photoList.size() - 1) {
                m_currentIndex++;
                showImage(m_currentIndex);
            } else {
                qDebug() << "已经是最后一张了";
            }
        }
    }
}



MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent)
{
    /* 布局初始化 */
    layoutInit();

    /* 扫描摄像头 */
    scanCameraDevice();
}

MainWindow::~MainWindow()
{
}

void MainWindow::layoutInit()
{
    /* 获取屏幕的分辨率，Qt官方建议使用这
     * 种方法获取屏幕分辨率，防上多屏设备导致对应不上
     * 注意，这是获取整个桌面系统的分辨率
     */
    QList <QScreen *> list_screen =  QGuiApplication::screens();

    /* 如果是ARM平台，直接设置大小为屏幕的大小 */
#if __arm__
    /* 重设大小 */
    this->resize(list_screen.at(0)->geometry().width(),
                 list_screen.at(0)->geometry().height());
#else
    /* 否则则设置主窗体大小为800x480 */
    this->resize(800, 480);
#endif

    /* 实例化与布局，常规操作 */
    mainWidget = new QWidget();
    photoLabel = new QLabel();
    rightWidget = new QWidget();
    comboBox = new QComboBox();
    pushButton[0] = new QPushButton();
    pushButton[1] = new QPushButton();
    scrollArea = new QScrollArea();
    displayLabel = new QLabel(scrollArea);
    vboxLayout = new QVBoxLayout();
    hboxLayout = new QHBoxLayout();

    vboxLayout->addWidget(photoLabel);
    vboxLayout->addWidget(comboBox);
    vboxLayout->addWidget(pushButton[0]);
    vboxLayout->addWidget(pushButton[1]);

    rightWidget->setLayout(vboxLayout);

    hboxLayout->addWidget(scrollArea);
    hboxLayout->addWidget(rightWidget);
    mainWidget->setLayout(hboxLayout);

    this->setCentralWidget(mainWidget);

    pushButton[0]->setMaximumHeight(40);
    pushButton[0]->setMaximumWidth(200);

    pushButton[1]->setMaximumHeight(40);
    pushButton[1]->setMaximumWidth(200);

    comboBox->setMaximumHeight(40);
    comboBox->setMaximumWidth(200);
    photoLabel->setMaximumSize(100, 75);
    scrollArea->setMinimumWidth(this->width()
                                - comboBox->width());

    /* 显示图像最大画面为xx */
    displayLabel->setMinimumWidth(scrollArea->width() * 1);
    displayLabel->setMinimumHeight(scrollArea->height() * 1);
    scrollArea->setWidget(displayLabel);

    /* 居中显示 */
    scrollArea->setAlignment(Qt::AlignCenter);

    /* 自动拉伸 */
    photoLabel->setScaledContents(true);
    displayLabel->setScaledContents(true);


    // 【重要】安装过滤器
        photoLabel->installEventFilter(this);

    // 【新增】给 photoLabel 安装事件过滤器，以便捕获点击事件
    photoLabel->installEventFilter(this);

    /* 设置一些属性 */
    pushButton[0]->setText("拍照");
    pushButton[0]->setEnabled(false);
    pushButton[1]->setText("开始");
    pushButton[1]->setCheckable(true);

    /* 摄像头 */
    camera = new Camera(this);

    /* 信号连接槽 */
    connect(camera, SIGNAL(readyImage(QImage)),
            this, SLOT(showImage(QImage)));
    connect(pushButton[1], SIGNAL(clicked(bool)),
            camera, SLOT(cameraProcess(bool)));
    connect(pushButton[1], SIGNAL(clicked(bool)),
            this, SLOT(setButtonText(bool)));
    connect(pushButton[0], SIGNAL(clicked()),
            this, SLOT(saveImageToLocal()));

}

void MainWindow::scanCameraDevice()
{
    /* 如果是Windows系统，一般是摄像头0 */
#if win32
    comboBox->addItem("windows摄像头0");
    connect(comboBox,
            SIGNAL(currentIndexChanged(int)),
            camera, SLOT(selectCameraDevice(int)));
#else
    /* QFile文件指向/dev/video0 */
    QFile file("/dev/video0");

    /* 如果文件存在 */
    if (file.exists())
        comboBox->addItem("video0");
    else {
        displayLabel->setText("无摄像头设备");
        return;
    }

    file.setFileName("/dev/video1");

    if (file.exists()) {
        comboBox->addItem("video1");
        /* 开发板ov5640等设备是1 */
        comboBox->setCurrentIndex(1);
    }

    file.setFileName("/dev/video2");

    if (file.exists())
        /* 开发板USB摄像头设备是2 */
        comboBox->addItem("video2");

#if !__arm__
    /* ubuntu的USB摄像头一般是0 */
    comboBox->setCurrentIndex(0);
#endif

    connect(comboBox,
            SIGNAL(currentIndexChanged(int)),
            camera, SLOT(selectCameraDevice(int)));
#endif
}

void MainWindow::showImage(const QImage &image)
{
    /* 显示图像 */
    displayLabel->setPixmap(QPixmap::fromImage(image));
    saveImage = image;

    /* 判断图像是否为空，空则设置拍照按钮不可用 */
    if (!saveImage.isNull())
        pushButton[0]->setEnabled(true);
    else
        pushButton[0]->setEnabled(false);
}

void MainWindow::setButtonText(bool bl)
{
    if (bl) {
        /* 设置摄像头设备 */
        camera->selectCameraDevice(comboBox->currentIndex());
        pushButton[1]->setText("关闭");
    } else {
        /* 若关闭了摄像头则禁用拍照按钮 */
        pushButton[0]->setEnabled(false);
        pushButton[1]->setText("开始");
    }
}

void MainWindow::saveImageToLocal()
{
    /* 判断图像是否为空 */
    if (!saveImage.isNull()) {

        // 1. 确定保存目录：在程序目录下创建一个 photos 文件夹
        QString dirPath = QCoreApplication::applicationDirPath() + "/photos";
        QDir dir(dirPath);
        if (!dir.exists()) {
            dir.mkpath(dirPath); // 如果文件夹不存在，自动创建
        }

        // 2. 使用当前系统时间生成唯一的文件名
        // 格式例如：20260113_123001.png
        QString currentName = QDateTime::currentDateTime().toString("yyyyMMdd_hhmmss") + ".png";

        // 3. 组合完整路径
        QString fullPath = dirPath + "/" + currentName;

        qDebug() << "正在保存图片到：" << fullPath;

        /* save(arg1，arg2，arg3)重载函数 */
        // 保存图片
        bool success = saveImage.save(fullPath, "PNG", -1);

        if (success) {
            /* 设置拍照的图像为显示在photoLabel上 */
            photoLabel->setPixmap(QPixmap::fromImage(QImage(fullPath)));

            // 【关键】更新最近一次保存的路径，给全屏查看用
            lastSavedPhotoPath = fullPath;

            qDebug() << "保存完成！";
        } else {
            qDebug() << "保存失败！请检查磁盘空间或权限。";
        }
    }
}

bool MainWindow::eventFilter(QObject *watched, QEvent *event)
{
    // 监听 photoLabel 的鼠标按下事件
    if (watched == photoLabel && event->type() == QEvent::MouseButtonPress) {

        // 1. 获取存放照片的文件夹路径
        QString dirPath = QCoreApplication::applicationDirPath() + "/photos";
        QDir dir(dirPath);

        // 2. 检查文件夹是否存在，以及里面是否有照片
        // 扫描 .png, .jpg, .jpeg 格式
        QStringList filters;
        filters << "*.png" << "*.jpg" << "*.jpeg";

        if (dir.exists() && !dir.entryList(filters, QDir::Files).isEmpty()) {

            // 3. 【关键修改】这里不再创建 QLabel，而是创建支持滑动的 PhotoViewer
            // 注意：一定要确保你在 mainwindow.h 里声明了 PhotoViewer 类
            PhotoViewer *viewer = new PhotoViewer();

            // 4. 让查看器加载该目录下的所有照片
            viewer->loadPhotos(dirPath);

            // 5. 显示全屏查看器
            viewer->show();

        } else {
            qDebug() << "没有找到 photos 文件夹，或者文件夹里没有照片！";
        }

        return true; // 事件已处理
    }

    // 这部分旧代码可以删掉，因为 PhotoViewer 内部处理了关闭逻辑
    // 但保留着也无害，只是不会被触发了
    return QMainWindow::eventFilter(watched, event);
}
