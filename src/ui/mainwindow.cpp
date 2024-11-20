//
// Created by christian on 24.10.24.
//

#include "mainwindow.h"
#include "mainwindow.h"

#include <qguiapplication.h>

#include "ui_mainwindow.h"

MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent)
      , ui(new Ui::MainWindow), currentImage() {
    ui->setupUi(this);
    ui->windowingCenterValue->setValidator(new QIntValidator(-1024, 3095, this));
    ui->windowingWidthValue->setValidator(new QIntValidator(1, 2059, this));
    ui->layerValue->setValidator(new QIntValidator(1, 1, this));
    connect(ui->loadImageButton, &QPushButton::clicked, this, &MainWindow::loadImage);
    connect(ui->windowCenterSlider, &QSlider::valueChanged, this, &MainWindow::updateWindowing);
    connect(ui->windowWidthSlider, &QSlider::valueChanged, this, &MainWindow::updateWindowing);
    connect(ui->windowingCenterValue, &QLineEdit::editingFinished, [this]() {
        ui->windowCenterSlider->setValue(ui->windowingCenterValue->text().toInt());
    });
    connect(ui->windowingWidthValue, &QLineEdit::editingFinished, [this]() {
        ui->windowWidthSlider->setValue(ui->windowingWidthValue->text().toInt());
    });
    connect(ui->layerSlider, &QSlider::valueChanged, [this](const int value) {
        QElapsedTimer timer;
        timer.start();
        currentImage.setLayer(value-1);
        ui->drawingArea->setImage(QPixmap::fromImage(currentImage.toQImage()));
        ui->layerValue->setText(QString::number(value));
        timerLayering += timer.nsecsElapsed();
        qDebug() << timer.nsecsElapsed() << "ns";
    });
    connect(ui->layerValue, &QLineEdit::editingFinished, [this]() {
        currentImage.setLayer(ui->layerValue->text().toInt()-1);
        ui->drawingArea->setImage(QPixmap::fromImage(currentImage.toQImage()));
        ui->layerSlider->setValue(ui->layerValue->text().toInt());
    });
    connect(ui->segmentationCheckbox, &QCheckBox::checkStateChanged, [this](const int state) {
    currentImage.setSegmentationActive(state == Qt::Checked);
    ui->drawingArea->setImage(QPixmap::fromImage(currentImage.toQImage()));
    });
    connect(ui->segmentationThresholdSlider, &QSlider::valueChanged, [this](const int value) {
        ui->segmentationThresholdValue->setText(QString::number(value));
        currentImage.setSegmentationThreshold(value);
        ui->drawingArea->setImage(QPixmap::fromImage(currentImage.toQImage()));
    });
    connect(ui->segmentationThresholdValue, &QLineEdit::editingFinished, [this]() {
        ui->segmentationThresholdSlider->setValue(ui->segmentationThresholdValue->text().toInt());
        currentImage.setSegmentationThreshold(ui->segmentationThresholdValue->text().toInt());
        ui->drawingArea->setImage(QPixmap::fromImage(currentImage.toQImage()));
    });

    connect(ui->calculateDepthMapButton, &QPushButton::clicked, this, &MainWindow::calculateDepthBuffer);
    connect(ui->render3D_button, &QPushButton::clicked, this, &MainWindow::render3D);
}

MainWindow::~MainWindow() {
    delete ui;
}
void MainWindow::loadImage() {
    const QString fileName = QFileDialog::getOpenFileName(this, "Open Image", QCoreApplication::applicationDirPath(), "Image Files (*.raw)");
    CTDataset ctImage;
    if(int res = ctImage.readImage(fileName, 512, 512, 130); res != 0) {
        ErrorHandler errorHandler;
        errorHandler.handleError(static_cast<ErrorCode>(res));
        return;
    }
    currentImage = ctImage;
    ui->layerSlider->setMaximum(currentImage.getImageDims().depth_);
    ui->layerValue->setValidator(new QIntValidator(1, currentImage.getImageDims().depth_, this));

    ui->drawingArea->setImage(QPixmap::fromImage(ctImage.toQImage()));
}

void MainWindow::updateWindowing() {
    // 1. Get current windowing values
    const int windowCenter = ui->windowCenterSlider->value();
    const int windowWidth = ui->windowWidthSlider->value();
    ui->windowingCenterValue->setText(QString::number(windowCenter));
    ui->windowingWidthValue->setText(QString::number(windowWidth));
    currentImage.setWindowingParameters(windowCenter, windowWidth);
    // 2. Update the image in the viewer
    ui->drawingArea->setImage(QPixmap::fromImage(currentImage.toQImage()));
}

int MainWindow::calculateDepthBuffer(){//short* inputData, int width, int height, int layers, int threshold, short* depthBuffer){
    // Input variables are ignored as they are taken from the currentImage
    QElapsedTimer timer;
    timer.start();
    currentImage.calculateDepthMap();
    ui->drawingArea_3D->setImage(QPixmap::fromImage(currentImage.depthMapToQImage()));
    //qDebug() << "Calculate Depth Buffer Called. To be implemented";
    qDebug() << "Time to get Depthmap: " << timer.nsecsElapsed() << "ns";
    return 1;
}

int MainWindow::render3D() {
    currentImage.calculateDepthMap();
    currentImage.renderDepthBuffer();
    ui->drawingArea_3D->setImage(QPixmap::fromImage(currentImage.shadedBufferToQImage()));
    return 0;
}

void MainWindow::mousePressEvent(QMouseEvent *event) {
    QPoint globalPos = event->pos();
    QPoint pos_3d = ui->drawingArea_3D->mapFromParent(globalPos);
    QPoint pos_2d = ui->drawingArea->mapFromParent(globalPos);
    double scalingFactor = static_cast<double>(currentImage.getImageDims().width_)/static_cast<double>(qMin(ui->drawingArea_3D->width(), ui->drawingArea_3D->height()));
    if (ui->drawingArea_3D->rect().contains(pos_3d)) {
        int z = currentImage.getDepthMapValue(round(pos_3d.x()*scalingFactor), round(pos_3d.y()*scalingFactor));
        QVector4D landmark(round(pos_3d.x()*scalingFactor), round(pos_3d.y()*scalingFactor), z, currentImage.getLandmarkCount());
        currentImage.addLandmark(landmark);
    } else if (ui->drawingArea->rect().contains(pos_2d)) {
        QVector4D landmark(pos_2d.x()*scalingFactor, pos_2d.y()*scalingFactor, currentImage.getLayer(), currentImage.getLandmarkCount());
        currentImage.addLandmark(landmark);
    }
    ui->drawingArea->setImage(QPixmap::fromImage(currentImage.toQImage()));
    ui->drawingArea_3D->setImage(QPixmap::fromImage(currentImage.shadedBufferToQImage()));

}

int MainWindow::update_landmarks() {
    // Naive Approach - Unoptimized
    // Define Colors
    QColor baseColors[6] = {Qt::red, Qt::green, Qt::blue, Qt::yellow, Qt::magenta, Qt::cyan};
    QColor hiddenColors[6] = {Qt::darkRed, Qt::darkGreen, Qt::darkBlue, Qt::darkYellow, Qt::darkMagenta, Qt::darkCyan};
    // On 3D Image:

    // On 2D Image:

    return 0;
}