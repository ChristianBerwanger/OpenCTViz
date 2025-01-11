//
// Created by christian on 24.10.24.
//

#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QMainWindow>
#include <QFileDialog>
#include <QIntValidator>
#include <QMouseEvent>
#include "CTDataset.h"

#include <QDebug>

QT_BEGIN_NAMESPACE
namespace Ui {
    class MainWindow;
}
QT_END_NAMESPACE

enum class ui_mode {
    NONE,
    ROTATION,
    TRANSLATION,
    REGION_GROWING,
    LANDMARK,
};

class MainWindow : public QMainWindow
{
    Q_OBJECT

public:
    MainWindow(QWidget *parent = nullptr);
    ~MainWindow();

private:
    Ui::MainWindow *ui;
    CTDataset currentImage;// Store the currently loaded image
    int counterWindowing = 0;
    int counterLayering = 0;
    int timerWindowing = 0;
    int timerLayering = 0;
    ui_mode currentMode = ui_mode::NONE;
    QPoint startPos_;
    bool inRotation = false;

private slots:
    void loadImage();
    void updateWindowing();
    int render3D();

    void mousePressEvent(QMouseEvent *event) override;
    void mouseMoveEvent(QMouseEvent *event) override;
    void mouseReleaseEvent(QMouseEvent *event) override;
};
#endif // MAINWINDOW_H
