/******************************************************************
Copyright © Deng Zhimao Co., Ltd. 1990-2021. All rights reserved.
* @projectName   05_opencv_camera
* @brief         mainwindow.h
* @author        Deng Zhimao
* @email         1252699831@qq.com
* @net           www.openedv.com
* @date          2021-03-17
*******************************************************************/
#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QMainWindow>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QComboBox>
#include <QPushButton>
#include <QVBoxLayout>
#include <QLabel>
#include <QScrollArea>
#include <QDebug>

#include <QEvent>
// 【新增】引入时间日期和目录操作头文件
#include <QDateTime>
#include <QDir>

#include <QMainWindow>
#include <QLabel>
#include <QPushButton>
#include <QScrollArea>
#include <QComboBox>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QEvent>
#include <QMouseEvent>
#include <QDir>
#include <QFileInfoList>
#include <QDateTime>

class Camera;


/* =========================================================
 *  【新增类】PhotoViewer：专门用于全屏查看和滑动切换照片
 * ========================================================= */
class PhotoViewer : public QWidget {
    Q_OBJECT
public:
    explicit PhotoViewer(QWidget *parent = nullptr);
    void loadPhotos(const QString &folderPath); // 加载照片列表

protected:
    // 重写绘制事件（显示图片）
    void paintEvent(QPaintEvent *event) override;
    // 重写鼠标事件（实现滑动）
    void mousePressEvent(QMouseEvent *event) override;
    void mouseReleaseEvent(QMouseEvent *event) override;

private:
    QFileInfoList m_photoList; // 存储所有照片文件的信息
    int m_currentIndex;        // 当前显示第几张
    QPoint m_startPos;         // 记录鼠标按下的位置（用于计算滑动）
    QPixmap m_currentPixmap;   // 当前显示的图片缓存

    void showImage(int index); // 显示指定索引的图片
};



class MainWindow : public QMainWindow
{
    Q_OBJECT

public:
    MainWindow(QWidget *parent = nullptr);
    ~MainWindow();

private:
    /* 主容器，Widget也可以当作一种容器 */
    QWidget *mainWidget;

    /* 滚动区域，方便开发高分辨率 */
    QScrollArea *scrollArea;

    /* 将采集到的图像使用Widget显示 */
    QLabel *displayLabel;

    /* 界面右侧区域布局 */
    QHBoxLayout *hboxLayout;

    /* 界面右侧区域布局 */
    QVBoxLayout *vboxLayout;

    /* 界面右侧区域容器 */
    QWidget *rightWidget;

    /* 界面右侧区域显示拍照的图片 */
    QLabel *photoLabel;

    /* 界面右侧区域摄像头设备下拉选择框 */
    QComboBox *comboBox;

    /* 两个按钮，一个为拍照按钮，另一个是开启摄像头按钮 */
    QPushButton *pushButton[2];

    /* 拍照保存的照片 */
    QImage saveImage;

    /* 摄像头设备 */
    Camera *camera;

    /* 布局初始化 */
    void layoutInit();

    /* 扫描是否存在摄像头 */
    void scanCameraDevice();

    // 【新增】用来记录当前最新保存的照片路径
    QString lastSavedPhotoPath;

private slots:
    /* 显示图像 */
    void showImage(const QImage&);

    /* 设置按钮文本 */
    void setButtonText(bool);

    /* 保存照片到本地 */
    void saveImageToLocal();

protected:
    // 【新增】重写事件过滤器函数
    bool eventFilter(QObject *watched, QEvent *event) override;
};
#endif // MAINWINDOW_H
