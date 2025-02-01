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
    REGION_GROWING,
    LANDMARK,
    FEMORAL_HEAD_CENTER,
    CUTTING_PLANE,
};

class MainWindow : public QMainWindow
{
    Q_OBJECT

public:
    MainWindow(QWidget *parent = nullptr);
    ~MainWindow();

private:
    void customUISetup();

    Ui::MainWindow *ui;
    CTDataset currentImage;// Store the currently loaded image
    qint64 updateTime_ = 33; // Update Time in ms 33 ms = 30 fps
    int counterWindowing = 0;
    int counterLayering = 0;
    int timerWindowing = 0;
    int timerLayering = 0;
    ui_mode currentMode = ui_mode::NONE;
    QPoint startPos_;
    bool inRotation = false;
    qint64 lastUpdateTime_;
    QElapsedTimer elapsedTimer_;
    bool isUIFree = true;
    double rotationSensitivity_ = 1.0;

private slots:
    void loadImage();
    void updateWindowing();
    int render3D();
    void clearLandmarks();
    void calculatePlaningCoordinates();
    void savePlanning();
    void calcAufklappWinkel();

    void mousePressEvent(QMouseEvent *event) override;
    void mouseMoveEvent(QMouseEvent *event) override;
    void mouseReleaseEvent(QMouseEvent *event) override;
    void keyReleaseEvent(QKeyEvent *event) override;

};
#endif // MAINWINDOW_H
