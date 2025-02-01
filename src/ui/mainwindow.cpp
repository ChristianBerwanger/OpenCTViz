//
// Created by christian on 24.10.24.
//

#include "mainwindow.h"

#include <qguiapplication.h>
#include <qtimer.h>
#include <QtTest/qtestcase.h>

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

    connect(ui->render3D_button, &QPushButton::clicked, this, [this] () {
        currentImage.setRenderingActive(1);
        if (render3D()==0)
            ui->regionGrowingGroupBox->setEnabled(true);
    });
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
    connect(ui->calcPlaningCoords_Button, &QPushButton::clicked, this, &MainWindow::calculatePlaningCoordinates);
    connect(ui->femurkopfzentrum_anpassen_pushbutton, &QPushButton::clicked, [this] () {currentMode = ui_mode::FEMORAL_HEAD_CENTER;});
    connect(ui->schnittebene_bestimmen_Button, &QPushButton::clicked, [this] () {currentMode = ui_mode::CUTTING_PLANE;});
    connect(ui->calc_aufklappwinkel_Pushbutton, &QPushButton::clicked, this, &MainWindow::calcAufklappWinkel);
    connect(ui->aufklappwinkel_lineedit, &QLineEdit::editingFinished, [this]() {
        ui->aufklappwinkel_Slider->setValue(ui->aufklappwinkel_lineedit->text().toInt()*10);
    });
    connect(ui->aufklappwinkel_Slider, &QSlider::valueChanged, [this](const int value) {
        ui->aufklappwinkel_lineedit->setText(QString::number(value/10.0));
        currentImage.setAngle_FemoralHeadToCondyleMid(value*M_PI/180.0/10);
        CTDataset::rotateSplitRegionAndCreateDepthMap(currentImage.getRotatableIsolatedRegion(), currentImage.getSolidIsolatedRegion(), std::get<0>(currentImage.getCuttingPlanePoints().front()).cast<double>(), currentImage.getImageDims(), -value/10,currentImage.getDepthMap());
        CTDataset::renderDepthBuffer(currentImage.getDepthMap(), currentImage.getImageDims(), 2, currentImage.getShadedBuffer());
        ui->drawingArea_3D->setImage(QPixmap::fromImage(currentImage.shadedBufferToQImage()));
    });
    connect(ui->planung_speichern_Button, &QPushButton::clicked, this, &MainWindow::savePlanning);
    connect(ui->resetRotation_Pushbutton, &QPushButton::clicked, [this] () {
        currentImage.setState(SoftwareState::RESET_ROTATION);
        CTDataset::renderDepthBuffer(currentImage.getDepthMap(), currentImage.getImageDims(), 2, currentImage.getShadedBuffer());
        if(currentImage.isRenderingActive()) {
            ui->drawingArea_3D->setImage(QPixmap::fromImage(currentImage.shadedBufferToQImage()));
        }
        ui->resetRotation_Pushbutton->setEnabled(false);
    });
    connect(ui->lockrotation_Pushbutton, &QPushButton::clicked, [this] (const bool checked) {
        if (!checked) {
            QMessageBox::warning(this, "Warnung", "Ansicht muss nach dem Drehen zurückgesetzt werden, um Planung fortzuführen!");
        }});
    elapsedTimer_.start();
    lastUpdateTime_ = elapsedTimer_.elapsed();
}

MainWindow::~MainWindow() {
    delete ui;
}

void MainWindow::loadImage() {
    // As soon as something is drawn the program crashes when opening the FileDialog. This took way too long
    ui->drawingArea->clear();
    ui->drawingArea_3D->clear(); // doesn't work for some reason..
    ui->drawingArea_3D->setImage(QPixmap()); // Set 3D Image to empty Pixmap, incase going back from later step
    const QString fileName = QFileDialog::getOpenFileName(this, "Open Image", QCoreApplication::applicationDirPath(), "Image Files (*.raw)");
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
    // Enable UI Elements
    ui->windowingGroupBox->setEnabled(true);
    ui->segmentationGroupBox->setEnabled(true);
    ui->renderingGroupBox->setEnabled(true);
    ui->regionGrowingGroupBox->setEnabled(false);
    ui->coordsGroupBox->setEnabled(false);
    ui->SchnittebenenGroupBox->setEnabled(false);
    ui->AufklappwinkelGroupbox->setEnabled(false);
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
    } else if (currentTime - lastUpdateTime_ > 200) {
        lastUpdateTime_ = currentTime;
        CTDataset::calculateDepthMap(currentImage.getData(), currentImage.getImageDims(), currentImage.getRenderingThreshold(), currentImage.getDepthMap());
        CTDataset::renderDepthBuffer(currentImage.getDepthMap(), currentImage.getImageDims(), 2, currentImage.getShadedBuffer());
        ui->drawingArea_3D->setImage(QPixmap::fromImage(currentImage.shadedBufferToQImage()));
    }
    // Set Software to correct State -> Disable UI Elements and clear content, which is dependent on old data.
    ui->coordsGroupBox->setEnabled(false);
    ui->SchnittebenenGroupBox->setEnabled(false);
    ui->AufklappwinkelGroupbox->setEnabled(false);
    currentImage.setState(SoftwareState::RENDERED3D);
    return 0;
}

void MainWindow::clearLandmarks() {
    currentImage.clearLandmarks();
    ui->drawingArea->setImage(QPixmap::fromImage(currentImage.toQImage()));
    if(currentImage.isRenderingActive()) {
        ui->drawingArea_3D->setImage(QPixmap::fromImage(currentImage.shadedBufferToQImage()));
    }
}

void MainWindow::calculatePlaningCoordinates() {
    if (currentImage.getLandmarkCount()<3) {
        QMessageBox::critical(this, "Fehler", "Bitte 3 Landmarken setzen!");
        return;
    }
    // Get the selected index from each ComboBox
    int red_LM_CB_Index = ui->redLandmark_Combobox->currentIndex();
    int green_LM_CB_Index = ui->greenLandmark_Combobox->currentIndex();
    int blue_LM_CB_Index = ui->blueLandmark_Combobox->currentIndex();

    // Independent of the number of choices (If Item is the same, it will not be included into Set
    QSet<int> selectedIndices;
    selectedIndices.insert(red_LM_CB_Index);
    selectedIndices.insert(green_LM_CB_Index);
    selectedIndices.insert(blue_LM_CB_Index);

    if (selectedIndices.size() < 3) {
        // Duplicate found!
        QMessageBox::critical(this, "Fehler", "Bitte 3 unterschiedliche Landmarkenbezeichnungen auswählen!");
    } else {
        currentImage.calcPlaningCoordinates(red_LM_CB_Index, green_LM_CB_Index, blue_LM_CB_Index);
        if(currentImage.isRenderingActive()) {
            CTDataset::renderDepthBuffer(currentImage.getDepthMap(), currentImage.getImageDims(), 2, currentImage.getShadedBuffer());
            ui->drawingArea_3D->setImage(QPixmap::fromImage(currentImage.shadedBufferToQImage()));
        }
    }
    ui->SchnittebenenGroupBox->setEnabled(true);
    ui->resetRotation_Pushbutton->setEnabled(false);
    ui->lockrotation_Pushbutton->setChecked(true);
    currentImage.setState(SoftwareState::COORDINATE_SYSTEM_DEFINED);


   // qDebug() << "Red Landmark: " << red_LM_CB_Text << " Index: " << red_LM_CB_Index;
   // qDebug() << "Green Landmark: " << green_LM_CB_Text << " Index: " << green_LM_CB_Index;
   // qDebug() << "Blue Landmark: " << blue_LM_CB_Text << " Index: " << blue_LM_CB_Index;

}

void MainWindow::calcAufklappWinkel() {
    double angle;
    angle = currentImage.calculateFemoralHeadDisplacementAngle()*10;
    currentImage.rotateSplitRegionAndCreateDepthMap(currentImage.getRotatableIsolatedRegion(), currentImage.getSolidIsolatedRegion(), std::get<0>(currentImage.getCuttingPlanePoints().front()).cast<double>(), currentImage.getImageDims(), angle/10,currentImage.getDepthMap());
    CTDataset::renderDepthBuffer(currentImage.getDepthMap(), currentImage.getImageDims(), 2, currentImage.getShadedBuffer());
    ui->aufklappwinkel_Slider->setMinimum(qMax(angle-100.0, 0.0));
    ui->aufklappwinkel_Slider->setMaximum(angle+100);
    ui->aufklappwinkel_Slider->setValue(static_cast<int>(round(angle)));
    ui->drawingArea_3D->setImage(QPixmap::fromImage(currentImage.shadedBufferToQImage()));
}


void MainWindow::savePlanning() {
    QString fileName = QFileDialog::getSaveFileName(this, tr("Speichern der Planung"), tr("./Planung.txt"), tr("Text Files (*.txt)"));
    ReturnCode ret = currentImage.savePlanning(fileName);
    if ( ret == ReturnCode::COULD_NOT_OPEN_FILE) {
        QMessageBox::critical(this, "Fehler", "Die Datei konnte nicht gespeichert werden!");
    } else if (ret == ReturnCode::PLANNING_NOT_FINISHED) {
        QMessageBox::critical(this, "Fehler", "Die Planung ist noch nicht abgeschlossen!");
    } else if (ret == ReturnCode::OK){
        QMessageBox::information(this, "Erfolg", "Die Planung wurde erfolgreich gespeichert!");
    } else { // Should never happen.
        QMessageBox::critical(this, "Fehler", "Datei nicht gespeichert. Unbekannter Fehler!");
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
    if (event->buttons() == Qt::RightButton && !ui->lockrotation_Pushbutton->isChecked()) {
        // Rotation
        if (ui->drawingArea_3D->rect().contains(pos_3d)) {
            if (!inRotation) {
                ui->resetRotation_Pushbutton->setEnabled(true);
                currentImage.setIsRotated(true);
                startPos_ = pos_3d;
                inRotation = true;
            }
        }
    } else if (event->buttons() == Qt::LeftButton) {
        switch (currentMode) {
            case ui_mode::NONE: {
                // Do nothing
                break;
            }
            case ui_mode::REGION_GROWING:
                if (ui->drawingArea_3D->rect().contains(pos_3d)) {
                    int z = currentImage.getDepthMapValue(round(pos_3d.x()*scalingFactor), round(pos_3d.y()*scalingFactor));
                    Eigen::Vector3i seed(static_cast<int>(round(pos_3d.x()*scalingFactor)), static_cast<int>(round(pos_3d.y()*scalingFactor)), z);
                    //currentImage.regionGrowing_Hollow(seed);
                    if (currentImage.regionGrowing(seed) != ReturnCode::OK) {
                        QMessageBox::warning(this, "Warnung", "Region Growing Fehlgeschlagen");
                        return;
                    }
                    if (CTDataset::calculateDepthMap(currentImage.getIsolatedRegion(), currentImage.getImageDims(), 0, currentImage.getDepthMap()) != ReturnCode::OK) {
                        QMessageBox::warning(this, "Warnung", "Region Growing Fehlgeschlagen");
                        return;
                    }
                    if (CTDataset::renderDepthBuffer(currentImage.getDepthMap(), currentImage.getImageDims(), 2, currentImage.getShadedBuffer()) != ReturnCode::OK) {
                        QMessageBox::warning(this, "Warnung", "Region Growing Fehlgeschlagen");
                        return;
                    }
                } else if (ui->drawingArea->rect().contains(pos_2d)) {
                    Eigen::Vector3i seed(static_cast<int>(round(pos_2d.x()*scalingFactor)), static_cast<int>(round(pos_2d.y()*scalingFactor)), currentImage.getLayer());
                    //currentImage.regionGrowing_Hollow(seed);
                    if (currentImage.regionGrowing(seed) != ReturnCode::OK) {
                        QMessageBox::warning(this, "Warnung", "Region Growing Fehlgeschlagen");
                        return;
                    }
                    if (CTDataset::calculateDepthMap(currentImage.getIsolatedRegion(), currentImage.getImageDims(), 0, currentImage.getDepthMap()) != ReturnCode::OK) {
                        QMessageBox::warning(this, "Warnung", "Region Growing Fehlgeschlagen");
                        return;
                    }
                    if (CTDataset::renderDepthBuffer(currentImage.getDepthMap(), currentImage.getImageDims(), 2, currentImage.getShadedBuffer()) != ReturnCode::OK) {
                        QMessageBox::warning(this, "Warnung", "Region Growing Fehlgeschlagen");
                        return;
                    }
                }
                ui->coordsGroupBox->setEnabled(true);
                ui->SchnittebenenGroupBox->setEnabled(false);
                ui->AufklappwinkelGroupbox->setEnabled(false);
                currentMode = ui_mode::NONE;
                break;
            case ui_mode::LANDMARK:
                // Add Landmark if position on 2D or 3D Image could be recognized
                ReturnCode ret;
                if (ui->drawingArea_3D->rect().contains(pos_3d)) {
                    int z = currentImage.getDepthMapValue(round(pos_3d.x()*scalingFactor), round(pos_3d.y()*scalingFactor));
                    Eigen::Vector3i coords(round(pos_3d.x()*scalingFactor), round(pos_3d.y()*scalingFactor), z);
                    std::tuple<Eigen::Vector3i, int> landmark = std::make_tuple(coords, currentImage.getLandmarkCount());
                    ret = currentImage.addLandmark(landmark, true);
                } else if (ui->drawingArea->rect().contains(pos_2d)) {
                    Eigen::Vector3i coords(round(pos_2d.x()*scalingFactor), round(pos_2d.y()*scalingFactor), currentImage.getLayer());
                    std::tuple<Eigen::Vector3i, int> landmark = std::make_tuple(coords, currentImage.getLandmarkCount());
                    ret = currentImage.addLandmark(landmark, false);
                }
                if (ret == ReturnCode::LAST_POINT_SELECTED) {
                    currentMode = ui_mode::NONE;
                }
                break;
            case ui_mode::FEMORAL_HEAD_CENTER:
                currentImage.setFemoralHeadCenter(pos_3d.x(), pos_3d.y());
                currentImage.calcPlanningAxis();
                currentMode = ui_mode::NONE;
                break;
            case ui_mode::CUTTING_PLANE:
                ret = currentImage.addCuttingPlanePoints(pos_3d.x(), pos_3d.y());
                if (ret == ReturnCode::LAST_POINT_SELECTED) {
                    currentImage.splitIsolatedRegion();
                    ui->AufklappwinkelGroupbox->setEnabled(true);
                    currentMode = ui_mode::NONE;
                }
                break;
        }
    }
    // Updates views after operation
    ui->drawingArea->setImage(QPixmap::fromImage(currentImage.toQImage()));
    if(currentImage.isRenderingActive()) {
        // Old Depth Map is reused
        ui->drawingArea_3D->setImage(QPixmap::fromImage(currentImage.shadedBufferToQImage()));
    }
}


void MainWindow::mouseMoveEvent(QMouseEvent *event) {
    if (inRotation) {
        qint64 currentTime = elapsedTimer_.elapsed();
        if (currentTime - lastUpdateTime_ > updateTime_) {
            lastUpdateTime_ = currentTime;
            QPoint globalPos = event->pos();
            QPoint pos_3d = ui->drawingArea_3D->mapFromParent(globalPos);
            QPoint relativePos = pos_3d - startPos_;
            double rotX = static_cast<double>(relativePos.y()) / rotationSensitivity_;
            double rotY = -static_cast<double>(relativePos.x()) / rotationSensitivity_;
            currentImage.rotate_and_calcSparseDepthMap(currentImage.getSparseIsolatedRegion(), currentImage.getImageDims(), rotX, rotY, currentImage.getDepthMap());
            CTDataset::renderDepthBuffer(currentImage.getDepthMap(), currentImage.getImageDims(), 2, currentImage.getShadedBuffer());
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

void MainWindow::keyReleaseEvent(QKeyEvent *event)
{
    if (ui->lockrotation_Pushbutton->isChecked()) {
        return;
    }
    double rotX = 0.0;
    double rotY = 0.0;
    switch (event->key()) {
        case Qt::Key_Up:
            rotX = -10.0;
            rotY = 0.0;
        break;
        case Qt::Key_Down:
            rotX = 10.0;
            rotY = 0.0;
        break;
        case Qt::Key_Left:
            rotX = 0.0;
            rotY = 10.0;
        break;
        case Qt::Key_Right:
            rotX = 0.0;
            rotY = -10.0;
        break;
        default:
            QMainWindow::keyPressEvent(event); // Call the base class implementation for other keys
            return;
    }
    qint64 currentTime = elapsedTimer_.elapsed();
    if (currentTime - lastUpdateTime_ > updateTime_) {
        lastUpdateTime_ = currentTime;
        currentImage.rotate_and_calcSparseDepthMap(currentImage.getSparseIsolatedRegion(), currentImage.getImageDims(), rotX, rotY, currentImage.getDepthMap());
        CTDataset::renderDepthBuffer(currentImage.getDepthMap(), currentImage.getImageDims(), 2, currentImage.getShadedBuffer());
        // Updates views after operation
        ui->drawingArea->setImage(QPixmap::fromImage(currentImage.toQImage()));
        if(currentImage.isRenderingActive()) {
            ui->drawingArea_3D->setImage(QPixmap::fromImage(currentImage.shadedBufferToQImage()));
        }
    }
}


void MainWindow::customUISetup() {
    // Set Color of Landmark Labels
    ui->redLandmark_Label->setColor({255,0,0});
    ui->greenLandmark_Label->setColor({0,255,0});
    ui->blueLandmark_Label->setColor({0,0,255});
    // Set options for Landmark ComboBoxes
    // Predefine for
    std::vector<QString> landmarkOptions{
        "Posterior Medial Condyle",
        "Posterior Lateral Condyle",
        "Trochanter Minor"
    };
    for (const QString& option : landmarkOptions) {
        ui->redLandmark_Combobox->addItem(option);
        ui->greenLandmark_Combobox->addItem(option);
        ui->blueLandmark_Combobox->addItem(option);
    }
    ui->redLandmark_Combobox->setCurrentIndex(0);
    ui->greenLandmark_Combobox->setCurrentIndex(1);
    ui->blueLandmark_Combobox->setCurrentIndex(2);
    //Set Validators for LineEdits
    ui->windowingCenterValue->setValidator(new QIntValidator(-1024, 3095, this));
    ui->windowingWidthValue->setValidator(new QIntValidator(1, 2059, this));
    ui->layerValue->setValidator(new QIntValidator(1, 1, this));
    ui->aufklappwinkel_lineedit->setValidator(new QDoubleValidator(0, 0, 1, this));

    // Visualisation of Rotation state
    ui->lockrotation_Pushbutton->setCheckable(true);
    ui->resetRotation_Pushbutton->setEnabled(false);

    ui->windowingGroupBox->setEnabled(false);
    ui->segmentationGroupBox->setEnabled(false);
    ui->renderingGroupBox->setEnabled(false);
    ui->regionGrowingGroupBox->setEnabled(false);
    ui->coordsGroupBox->setEnabled(false);
    ui->SchnittebenenGroupBox->setEnabled(false);
    ui->AufklappwinkelGroupbox->setEnabled(false);

}