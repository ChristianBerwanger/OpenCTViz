//
// Created by christian on 24.10.24.
//

#include "mainwindow.h"

#include <qguiapplication.h>
#include <qtimer.h>

#include "ui_mainwindow.h"

MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent)
      , ui(new Ui::MainWindow) {
    ui->setupUi(this);
    customUISetup(); // Add UI Setup, which is not possible/Too much effort in the Designer
    // Connect Signals and Slots
    // Simple Updates are done in signal/slot connections
    // More complex features are implemented in a function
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
        currentImage.setLayer(value-1);
        ui->drawingArea->setImage(QPixmap::fromImage(currentImage.toQImage()));
        ui->layerValue->setText(QString::number(value));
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

    connect(ui->render3D_button, &QPushButton::clicked, this, [this] () {currentImage.setRenderingActive(1); render3D();});
    connect(ui->renderingThresholdSlider, &QSlider::valueChanged, [this](const int value) {
        ui->renderingThresholdValue->setText(QString::number(value));
        currentImage.setRenderingThreshold(value);
        render3D();
    });
    connect(ui->renderingThresholdValue, &QLineEdit::editingFinished, [this]() {
        const int value = ui->renderingThresholdValue->text().toInt();
        ui->renderingThresholdSlider->setValue(value);
        currentImage.setRenderingThreshold(value);
        render3D();
    });
    connect(ui->regionGrowing_Button, &QPushButton::clicked, this, [this] () {currentMode = ui_mode::REGION_GROWING;});
    connect(ui->regionGrowingThresholdSlider, &QSlider::valueChanged, [this](const int value) {
        ui->regionGrowingThresholdValue->setText(QString::number(value));
        currentImage.setRegionGrowingThreshold(value);
    });
    connect(ui->regionGrowingThresholdValue, &QLineEdit::editingFinished, [this]() {
        const int value = ui->regionGrowingThresholdValue->text().toInt();
        ui->regionGrowingThresholdSlider->setValue(value);
        currentImage.setRegionGrowingThreshold(value);
    });
    connect(ui->setLandmarks_button, &QPushButton::clicked, this, [this] () {currentMode = ui_mode::LANDMARK;});
    connect(ui->deleteLandmarks_button, &QPushButton::clicked, this, &MainWindow::clearLandmarks);

    elapsedTimer_.start();
    lastUpdateTime_ = elapsedTimer_.elapsed();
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
    CTDataset ctImage;
    if(ctImage.readImage(fileName, 512, 512, 256) != ReturnCode::OK) {
        QMessageBox::critical(this, "Error", "Could not load Image");
        return;
    }
    currentImage = ctImage;
    // Update Layer Slider according to new Image Depth
    ui->layerSlider->setMaximum(currentImage.getImageDims().depth);
    ui->layerValue->setValidator(new QIntValidator(1, currentImage.getImageDims().depth, this));
    //Set Image to loaded Image
    ui->drawingArea->setImage(QPixmap::fromImage(currentImage.toQImage()));
}

void MainWindow::updateWindowing() {
    // 1. Get current windowing values and Update Ui
    const int windowCenter = ui->windowCenterSlider->value();
    const int windowWidth = ui->windowWidthSlider->value();
    ui->windowingCenterValue->setText(QString::number(windowCenter));
    ui->windowingWidthValue->setText(QString::number(windowWidth));
    // 2. Update the image in the viewer
    currentImage.setWindowingParameters(windowCenter, windowWidth);
    ui->drawingArea->setImage(QPixmap::fromImage(currentImage.toQImage()));
}

int MainWindow::render3D() {
    qint64 currentTime = elapsedTimer_.elapsed();
    if(currentImage.isRenderingActive() == 0) {
        return 1; // Rendering is not active
    } else if (currentTime - lastUpdateTime_ > 100) {
        QElapsedTimer timer;
        timer.start();
        lastUpdateTime_ = currentTime;
        CTDataset::calculateDepthMap(currentImage.getData(), currentImage.getImageDims(), currentImage.getRenderingThreshold(), currentImage.getDepthMap());
        CTDataset::renderDepthBuffer(currentImage.getDepthMap(), currentImage.getImageDims(), 2, currentImage.getShadedBuffer());
        ui->drawingArea_3D->setImage(QPixmap::fromImage(currentImage.shadedBufferToQImage()));
        qDebug() << "Frequency: " << 1000000000.0/static_cast<double>(timer.nsecsElapsed()) << "1/s";
    }
    return 0;
}

void MainWindow::clearLandmarks() {
    currentImage.clearLandmarks();
    ui->drawingArea->setImage(QPixmap::fromImage(currentImage.toQImage()));
    if(currentImage.isRenderingActive()) {
        ui->drawingArea_3D->setImage(QPixmap::fromImage(currentImage.shadedBufferToQImage()));
    }
}

void MainWindow::mousePressEvent(QMouseEvent *event) {
    QPoint globalPos = event->pos();
    // Get Positions in 2D and 3D Image
    QPoint pos_3d = ui->drawingArea_3D->mapFromParent(globalPos);
    QPoint pos_2d = ui->drawingArea->mapFromParent(globalPos);
    // Compensate for scaled Image
    double scalingFactor = static_cast<double>(currentImage.getImageDims().width)/static_cast<double>(qMin(ui->drawingArea_3D->width(), ui->drawingArea_3D->height()));
    // Check in which mode the UI is
    if (event->buttons() == Qt::RightButton) {
        // Rotation
        if (ui->drawingArea_3D->rect().contains(pos_3d)) {
            if (!inRotation) {
                startPos_ = pos_3d;
                inRotation = true;
            }
        }
    } else if (event->buttons() == Qt::LeftButton) {
        switch (currentMode) {
            case ui_mode::NONE: {
                QElapsedTimer timer;
                timer.start();
                //currentImage.rotate(0, -10);
                //CTDataset::calculateSparseDepthMap(currentImage.getRotatedSparseIsolatedRegion(), currentImage.getImageDims(), currentImage.getDepthMap());
                currentImage.rotate_and_calcSparseDepthMap(currentImage.getSparseIsolatedRegion(), currentImage.getImageDims(), 0, -10, currentImage.getDepthMap());
                CTDataset::renderDepthBuffer(currentImage.getDepthMap(), currentImage.getImageDims(), 2, currentImage.getShadedBuffer());
                int elpst = timer.nsecsElapsed();
                qDebug() << "Frequency: " << 1000000000.0/static_cast<double>(elpst) << "1/s";
                break;
            }
            case ui_mode::REGION_GROWING:
                if (ui->drawingArea_3D->rect().contains(pos_3d)) {
                    int z = currentImage.getDepthMapValue(round(pos_3d.x()*scalingFactor), round(pos_3d.y()*scalingFactor));
                    Eigen::Vector3i seed(static_cast<int>(round(pos_3d.x()*scalingFactor)), static_cast<int>(round(pos_3d.y()*scalingFactor)), z);
                    //Eigen::Vector3i seed(262,280,18);
                    currentImage.regionGrowing_Hollow(seed);
                    CTDataset::calculateDepthMap(currentImage.getIsolatedRegion(), currentImage.getImageDims(), 0, currentImage.getDepthMap());
                    CTDataset::renderDepthBuffer(currentImage.getDepthMap(), currentImage.getImageDims(), 2, currentImage.getShadedBuffer());
                    currentMode = ui_mode::NONE;
                } else if (ui->drawingArea->rect().contains(pos_2d)) {
                    Eigen::Vector3i seed(static_cast<int>(round(pos_2d.x()*scalingFactor)), static_cast<int>(round(pos_2d.y()*scalingFactor)), currentImage.getLayer());
                    //Eigen::Vector3i seed(262,280,18);
                    currentImage.regionGrowing_Hollow(seed);
                    CTDataset::calculateDepthMap(currentImage.getIsolatedRegion(), currentImage.getImageDims(), 0, currentImage.getDepthMap());
                    CTDataset::renderDepthBuffer(currentImage.getDepthMap(), currentImage.getImageDims(), 2, currentImage.getShadedBuffer());
                    currentMode = ui_mode::NONE;
                }
            break;
            case ui_mode::LANDMARK:
                // Add Landmark if position on 2D or 3D Image could be recognized
                    if (ui->drawingArea_3D->rect().contains(pos_3d)) {
                        int z = currentImage.getDepthMapValue(round(pos_3d.x()*scalingFactor), round(pos_3d.y()*scalingFactor));
                        QVector4D landmark(round(pos_3d.x()*scalingFactor), round(pos_3d.y()*scalingFactor), z, currentImage.getLandmarkCount());
                        currentImage.addLandmark(landmark);
                    } else if (ui->drawingArea->rect().contains(pos_2d)) {
                        QVector4D landmark(pos_2d.x()*scalingFactor, pos_2d.y()*scalingFactor, currentImage.getLayer(), currentImage.getLandmarkCount());
                        currentImage.addLandmark(landmark);
                    }
            break;
        }
    }
    // Updates views after operation
    ui->drawingArea->setImage(QPixmap::fromImage(currentImage.toQImage()));
    if(currentImage.isRenderingActive()) {
        // Old Depth Map is reused
        ui->drawingArea_3D->setImage(QPixmap::fromImage(currentImage.shadedBufferToQImage()));
        //ui->drawingArea_3D->setImage(QPixmap::fromImage(currentImage.isolatedAreaImage()));
    }

}

void MainWindow::mouseMoveEvent(QMouseEvent *event) {
    if (inRotation) {
        qint64 currentTime = elapsedTimer_.elapsed();
        if (currentTime - lastUpdateTime_ > updateTime_) {
            lastUpdateTime_ = currentTime;
            QPoint globalPos = event->pos();
            QPoint pos_3d = ui->drawingArea_3D->mapFromParent(globalPos);
            //QPoint center = QPoint(ui->drawingArea_3D->width() / 2, ui->drawingArea_3D->height() / 2);
            QPoint relativePos = pos_3d - startPos_;
            double rotX = static_cast<double>(relativePos.y()) / rotationSensitivity_;
            double rotY = -static_cast<double>(relativePos.x()) / rotationSensitivity_;
            currentImage.rotate_and_calcSparseDepthMap(currentImage.getSparseIsolatedRegion(), currentImage.getImageDims(), rotX, rotY, currentImage.getDepthMap());
            CTDataset::renderDepthBuffer(currentImage.getDepthMap(), currentImage.getImageDims(), 2, currentImage.getShadedBuffer());
            //qreal startAngle = atan2(relativePos.y(), relativePos.x());
            // Updates views after operation
            ui->drawingArea->setImage(QPixmap::fromImage(currentImage.toQImage()));
            startPos_ = pos_3d;
            if(currentImage.isRenderingActive()) {
                ui->drawingArea_3D->setImage(QPixmap::fromImage(currentImage.shadedBufferToQImage()));
            }
        }
    }
}

void MainWindow::mouseReleaseEvent(QMouseEvent *event) {
    if (inRotation) {
        inRotation = false;
    }
}


void MainWindow::customUISetup() {
    // Set Color of Landmark Labels
    ui->redLandmark_Label->setColor({255,0,0});
    ui->greenLandmark_Label->setColor({0,255,0});
    ui->blueLandmark_Label->setColor({0,0,255});
    // Set options for Landmark ComboBoxes
    ui->redLandmark_Combobox->addItem("Posterior Medial Condyle");
    ui->redLandmark_Combobox->addItem("Posterior Lateral Condyle");
    ui->redLandmark_Combobox->addItem("Trochanter Minor");
    ui->greenLandmark_Combobox->addItem("Posterior Medial Condyle");
    ui->greenLandmark_Combobox->addItem("Posterior Lateral Condyle");
    ui->greenLandmark_Combobox->addItem("Trochanter Minor");
    ui->blueLandmark_Combobox->addItem("Posterior Medial Condyle");
    ui->blueLandmark_Combobox->addItem("Posterior Lateral Condyle");
    ui->blueLandmark_Combobox->addItem("Trochanter Minor");
    //Set Validators for LineEdits
    ui->windowingCenterValue->setValidator(new QIntValidator(-1024, 3095, this));
    ui->windowingWidthValue->setValidator(new QIntValidator(1, 2059, this));
    ui->layerValue->setValidator(new QIntValidator(1, 1, this));
}