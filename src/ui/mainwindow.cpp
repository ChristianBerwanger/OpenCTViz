//
// Created by christian on 24.10.24.
//

#include "mainwindow.h"

#include <qguiapplication.h>

#include "ui_mainwindow.h"


MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent)
      , ui(new Ui::MainWindow) {
    ui->setupUi(this);
    ui->windowingCenterValue->setValidator(new QIntValidator(-1024, 3095, this));
    ui->windowingWidthValue->setValidator(new QIntValidator(1, 2059, this));
    ui->layerValue->setValidator(new QIntValidator(1, 1, this));
    // Connect Signals and Slots
    // Simple Updates are done in signal/slot connections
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
        currentImage->setLayer(value-1);
        ui->drawingArea->setImage(QPixmap::fromImage(currentImage->toQImage()));
        ui->layerValue->setText(QString::number(value));
    });
    connect(ui->layerValue, &QLineEdit::editingFinished, [this]() {
        currentImage->setLayer(ui->layerValue->text().toInt()-1);
        ui->drawingArea->setImage(QPixmap::fromImage(currentImage->toQImage()));
        ui->layerSlider->setValue(ui->layerValue->text().toInt());
    });
    connect(ui->segmentationCheckbox, &QCheckBox::checkStateChanged, [this](const int state) {
        currentImage->setSegmentationActive(state == Qt::Checked);
        ui->drawingArea->setImage(QPixmap::fromImage(currentImage->toQImage()));
    });
    connect(ui->segmentationThresholdSlider, &QSlider::valueChanged, [this](const int value) {
        ui->segmentationThresholdValue->setText(QString::number(value));
        currentImage->setSegmentationThreshold(value);
        ui->drawingArea->setImage(QPixmap::fromImage(currentImage->toQImage()));
    });
    connect(ui->segmentationThresholdValue, &QLineEdit::editingFinished, [this]() {
        ui->segmentationThresholdSlider->setValue(ui->segmentationThresholdValue->text().toInt());
        currentImage->setSegmentationThreshold(ui->segmentationThresholdValue->text().toInt());
        ui->drawingArea->setImage(QPixmap::fromImage(currentImage->toQImage()));
    });

    connect(ui->render3D_button, &QPushButton::clicked, this, [this] () {currentImage->setRenderingActive(1); render3D();});
    connect(ui->renderingThresholdSlider, &QSlider::valueChanged, [this](const int value) {
        ui->renderingThresholdValue->setText(QString::number(value));
        currentImage->setRenderingThreshold(value);
        render3D();
    });
    connect(ui->renderingThresholdValue, &QLineEdit::editingFinished, [this]() {
        ui->renderingThresholdSlider->setValue(ui->renderingThresholdValue->text().toInt());
        currentImage->setRenderingThreshold(ui->renderingThresholdValue->text().toInt());
        render3D();
    });
}

MainWindow::~MainWindow() {
    delete ui;
}
void MainWindow::loadImage() {
    // As soon as something is drawn the program crashes when opening the FileDialog. This took way too long
    ui->drawingArea->clear();
    ui->drawingArea_3D->clear();
    const QString fileName = QFileDialog::getOpenFileName(this, "Open Image", QCoreApplication::applicationDirPath(), "Image Files (*.raw)");
    //CTDataset ctImage;
    std::unique_ptr<CTDataset> ctImage = std::make_unique<CTDataset>();
    if(ctImage->readImage(fileName, 512, 512, 130) != ReturnCode::OK) {
        QMessageBox::critical(this, "Error", "Could not load Image");
        return;
    }
    currentImage = std::move(ctImage);
    // Update Layer Slider according to new Image Depth
    ui->layerSlider->setMaximum(currentImage->getImageDims().depth_);
    ui->layerValue->setValidator(new QIntValidator(1, currentImage->getImageDims().depth_, this));
    //Set Image to loaded Image
    ui->drawingArea->setImage(QPixmap::fromImage(currentImage->toQImage()));
}

void MainWindow::updateWindowing() {
    // 1. Get current windowing values and Update Ui
    const int windowCenter = ui->windowCenterSlider->value();
    const int windowWidth = ui->windowWidthSlider->value();
    ui->windowingCenterValue->setText(QString::number(windowCenter));
    ui->windowingWidthValue->setText(QString::number(windowWidth));
    // 2. Update the image in the viewer
    currentImage->setWindowingParameters(windowCenter, windowWidth);
    ui->drawingArea->setImage(QPixmap::fromImage(currentImage->toQImage()));
}

int MainWindow::render3D() {
    if(currentImage->isRenderingActive() == 0) {
        return 1; // Rendering is not active
    }
    currentImage->calculateDepthMap();
    currentImage->renderDepthBuffer();
    ui->drawingArea_3D->setImage(QPixmap::fromImage(currentImage->shadedBufferToQImage()));
    return 0;
}

void MainWindow::mousePressEvent(QMouseEvent *event) {
    QPoint globalPos = event->pos();
    // Get Positions in 2D and 3D Image
    QPoint pos_3d = ui->drawingArea_3D->mapFromParent(globalPos);
    QPoint pos_2d = ui->drawingArea->mapFromParent(globalPos);
    // Compensate for scaled Image
    double scalingFactor = static_cast<double>(currentImage->getImageDims().width_)/static_cast<double>(qMin(ui->drawingArea_3D->width(), ui->drawingArea_3D->height()));
    // Add Landmark if position on 2D or 3D Image could be recognized
    if (ui->drawingArea_3D->rect().contains(pos_3d)) {
        int z = currentImage->getDepthMapValue(round(pos_3d.x()*scalingFactor), round(pos_3d.y()*scalingFactor));
        QVector4D landmark(round(pos_3d.x()*scalingFactor), round(pos_3d.y()*scalingFactor), z, currentImage->getLandmarkCount());
        currentImage->addLandmark(landmark);
    } else if (ui->drawingArea->rect().contains(pos_2d)) {
        QVector4D landmark(pos_2d.x()*scalingFactor, pos_2d.y()*scalingFactor, currentImage->getLayer(), currentImage->getLandmarkCount());
        currentImage->addLandmark(landmark);
    }
    // Updates views with new Landmark
    ui->drawingArea->setImage(QPixmap::fromImage(currentImage->toQImage()));
    if(currentImage->isRenderingActive()) {
        // Old Depth Map is reused
        ui->drawingArea_3D->setImage(QPixmap::fromImage(currentImage->shadedBufferToQImage()));
    }

}