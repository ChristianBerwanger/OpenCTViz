/********************************************************************************
** Form generated from reading UI file 'mainwindow.ui'
**
** Created by: Qt User Interface Compiler version 6.8.0
**
** WARNING! All changes made in this file will be lost when recompiling UI file!
********************************************************************************/

#ifndef UI_MAINWINDOW_H
#define UI_MAINWINDOW_H

#include <QtCore/QVariant>
#include <QtWidgets/QApplication>
#include <QtWidgets/QCheckBox>
#include <QtWidgets/QComboBox>
#include <QtWidgets/QFrame>
#include <QtWidgets/QGroupBox>
#include <QtWidgets/QHBoxLayout>
#include <QtWidgets/QLabel>
#include <QtWidgets/QLineEdit>
#include <QtWidgets/QMainWindow>
#include <QtWidgets/QMenuBar>
#include <QtWidgets/QPushButton>
#include <QtWidgets/QSlider>
#include <QtWidgets/QSpacerItem>
#include <QtWidgets/QStatusBar>
#include <QtWidgets/QTabWidget>
#include <QtWidgets/QVBoxLayout>
#include <QtWidgets/QWidget>
#include "ctimageviewer.h"
#include "landmarklabel.h"

QT_BEGIN_NAMESPACE

class Ui_MainWindow
{
public:
    QWidget *centralwidget;
    QHBoxLayout *horizontalLayout;
    QVBoxLayout *verticalLayout;
    QHBoxLayout *horizontalLayout_2;
    CTImageViewer *drawingArea_3D;
    QFrame *line;
    CTImageViewer *drawingArea;
    QVBoxLayout *verticalLayout_13;
    QHBoxLayout *horizontalLayout_17;
    QLabel *label;
    QPushButton *lockrotation_Pushbutton;
    QPushButton *resetRotation_Pushbutton;
    QSpacerItem *horizontalSpacer_3;
    QHBoxLayout *horizontalLayout_3;
    QSpacerItem *leftLoadImageButtonSpacer;
    QPushButton *loadImageButton;
    QSpacerItem *rightLoadImageButtonSpacer;
    QVBoxLayout *verticalLayout_4;
    QSpacerItem *layerSpacerUp;
    QLabel *layerLabel;
    QLineEdit *layerValue;
    QHBoxLayout *horizontalLayout_7;
    QSpacerItem *horizontalSpacer;
    QSlider *layerSlider;
    QSpacerItem *horizontalSpacer_2;
    QSpacerItem *layerSpaceDown;
    QTabWidget *tabWidget;
    QWidget *tab;
    QVBoxLayout *verticalLayout_8;
    QGroupBox *windowingGroupBox;
    QVBoxLayout *verticalLayout_6;
    QHBoxLayout *horizontalLayout_5;
    QLabel *windowCenterLabel;
    QLineEdit *windowingCenterValue;
    QSlider *windowCenterSlider;
    QHBoxLayout *horizontalLayout_6;
    QLabel *windowWidthLabel;
    QLineEdit *windowingWidthValue;
    QSlider *windowWidthSlider;
    QGroupBox *segmentationGroupBox;
    QVBoxLayout *verticalLayout_7;
    QCheckBox *segmentationCheckbox;
    QHBoxLayout *horizontalLayout_8;
    QLabel *segmentationHUThresholdLabel;
    QLineEdit *segmentationThresholdValue;
    QSlider *segmentationThresholdSlider;
    QGroupBox *renderingGroupBox;
    QVBoxLayout *verticalLayout_5;
    QHBoxLayout *horizontalLayout_10;
    QLabel *renderingHUThresholdLabel;
    QLineEdit *renderingThresholdValue;
    QSlider *renderingThresholdSlider;
    QPushButton *render3D_button;
    QGroupBox *regionGrowingGroupBox;
    QVBoxLayout *verticalLayout_3;
    QHBoxLayout *horizontalLayout_12;
    QLabel *regionGrowingHUThresholdLabel;
    QLineEdit *regionGrowingThresholdValue;
    QSlider *regionGrowingThresholdSlider;
    QPushButton *regionGrowing_Button;
    QSpacerItem *verticalSpacer;
    QWidget *tab_2;
    QVBoxLayout *verticalLayout_2;
    QGroupBox *coordsGroupBox;
    QVBoxLayout *verticalLayout_9;
    QLabel *label_4;
    QHBoxLayout *horizontalLayout_4;
    QPushButton *setLandmarks_button;
    QPushButton *deleteLandmarks_button;
    QHBoxLayout *horizontalLayout_9;
    LandmarkLabel *redLandmark_Label;
    QComboBox *redLandmark_Combobox;
    QHBoxLayout *horizontalLayout_11;
    LandmarkLabel *greenLandmark_Label;
    QComboBox *greenLandmark_Combobox;
    QHBoxLayout *horizontalLayout_13;
    LandmarkLabel *blueLandmark_Label;
    QComboBox *blueLandmark_Combobox;
    QPushButton *calcPlaningCoords_Button;
    QGroupBox *SchnittebenenGroupBox;
    QVBoxLayout *verticalLayout_10;
    QHBoxLayout *horizontalLayout_15;
    QPushButton *femurkopfzentrum_anpassen_pushbutton;
    QPushButton *schnittebene_bestimmen_Button;
    QGroupBox *AufklappwinkelGroupbox;
    QVBoxLayout *verticalLayout_11;
    QPushButton *calc_aufklappwinkel_Pushbutton;
    QHBoxLayout *horizontalLayout_16;
    QLabel *aufklappwinkel_label;
    QLineEdit *aufklappwinkel_lineedit;
    QSlider *aufklappwinkel_Slider;
    QPushButton *planung_speichern_Button;
    QSpacerItem *verticalSpacer_2;
    QMenuBar *menubar;
    QStatusBar *statusbar;

    void setupUi(QMainWindow *MainWindow)
    {
        if (MainWindow->objectName().isEmpty())
            MainWindow->setObjectName("MainWindow");
        MainWindow->resize(1433, 720);
        QSizePolicy sizePolicy(QSizePolicy::Policy::Fixed, QSizePolicy::Policy::Preferred);
        sizePolicy.setHorizontalStretch(0);
        sizePolicy.setVerticalStretch(0);
        sizePolicy.setHeightForWidth(MainWindow->sizePolicy().hasHeightForWidth());
        MainWindow->setSizePolicy(sizePolicy);
        centralwidget = new QWidget(MainWindow);
        centralwidget->setObjectName("centralwidget");
        horizontalLayout = new QHBoxLayout(centralwidget);
        horizontalLayout->setObjectName("horizontalLayout");
        verticalLayout = new QVBoxLayout();
        verticalLayout->setObjectName("verticalLayout");
        verticalLayout->setSizeConstraint(QLayout::SizeConstraint::SetNoConstraint);
        horizontalLayout_2 = new QHBoxLayout();
        horizontalLayout_2->setObjectName("horizontalLayout_2");
        drawingArea_3D = new CTImageViewer(centralwidget);
        drawingArea_3D->setObjectName("drawingArea_3D");
        QSizePolicy sizePolicy1(QSizePolicy::Policy::Preferred, QSizePolicy::Policy::Preferred);
        sizePolicy1.setHorizontalStretch(0);
        sizePolicy1.setVerticalStretch(0);
        sizePolicy1.setHeightForWidth(drawingArea_3D->sizePolicy().hasHeightForWidth());
        drawingArea_3D->setSizePolicy(sizePolicy1);
        drawingArea_3D->setMinimumSize(QSize(512, 512));

        horizontalLayout_2->addWidget(drawingArea_3D);

        line = new QFrame(centralwidget);
        line->setObjectName("line");
        line->setFrameShape(QFrame::Shape::VLine);
        line->setFrameShadow(QFrame::Shadow::Sunken);

        horizontalLayout_2->addWidget(line);

        drawingArea = new CTImageViewer(centralwidget);
        drawingArea->setObjectName("drawingArea");
        sizePolicy1.setHeightForWidth(drawingArea->sizePolicy().hasHeightForWidth());
        drawingArea->setSizePolicy(sizePolicy1);
        drawingArea->setMinimumSize(QSize(512, 512));

        horizontalLayout_2->addWidget(drawingArea);


        verticalLayout->addLayout(horizontalLayout_2);

        verticalLayout_13 = new QVBoxLayout();
        verticalLayout_13->setObjectName("verticalLayout_13");
        horizontalLayout_17 = new QHBoxLayout();
        horizontalLayout_17->setObjectName("horizontalLayout_17");
        horizontalLayout_17->setSizeConstraint(QLayout::SizeConstraint::SetDefaultConstraint);
        label = new QLabel(centralwidget);
        label->setObjectName("label");

        horizontalLayout_17->addWidget(label);

        lockrotation_Pushbutton = new QPushButton(centralwidget);
        lockrotation_Pushbutton->setObjectName("lockrotation_Pushbutton");

        horizontalLayout_17->addWidget(lockrotation_Pushbutton);

        resetRotation_Pushbutton = new QPushButton(centralwidget);
        resetRotation_Pushbutton->setObjectName("resetRotation_Pushbutton");

        horizontalLayout_17->addWidget(resetRotation_Pushbutton);

        horizontalSpacer_3 = new QSpacerItem(40, 20, QSizePolicy::Policy::Expanding, QSizePolicy::Policy::Minimum);

        horizontalLayout_17->addItem(horizontalSpacer_3);


        verticalLayout_13->addLayout(horizontalLayout_17);


        verticalLayout->addLayout(verticalLayout_13);

        horizontalLayout_3 = new QHBoxLayout();
        horizontalLayout_3->setObjectName("horizontalLayout_3");
        leftLoadImageButtonSpacer = new QSpacerItem(40, 20, QSizePolicy::Policy::Expanding, QSizePolicy::Policy::Minimum);

        horizontalLayout_3->addItem(leftLoadImageButtonSpacer);

        loadImageButton = new QPushButton(centralwidget);
        loadImageButton->setObjectName("loadImageButton");
        loadImageButton->setMinimumSize(QSize(80, 50));

        horizontalLayout_3->addWidget(loadImageButton);

        rightLoadImageButtonSpacer = new QSpacerItem(40, 20, QSizePolicy::Policy::Expanding, QSizePolicy::Policy::Minimum);

        horizontalLayout_3->addItem(rightLoadImageButtonSpacer);


        verticalLayout->addLayout(horizontalLayout_3);

        verticalLayout->setStretch(0, 8);

        horizontalLayout->addLayout(verticalLayout);

        verticalLayout_4 = new QVBoxLayout();
        verticalLayout_4->setObjectName("verticalLayout_4");
        layerSpacerUp = new QSpacerItem(20, 40, QSizePolicy::Policy::Minimum, QSizePolicy::Policy::Expanding);

        verticalLayout_4->addItem(layerSpacerUp);

        layerLabel = new QLabel(centralwidget);
        layerLabel->setObjectName("layerLabel");
        QSizePolicy sizePolicy2(QSizePolicy::Policy::MinimumExpanding, QSizePolicy::Policy::Preferred);
        sizePolicy2.setHorizontalStretch(0);
        sizePolicy2.setVerticalStretch(0);
        sizePolicy2.setHeightForWidth(layerLabel->sizePolicy().hasHeightForWidth());
        layerLabel->setSizePolicy(sizePolicy2);

        verticalLayout_4->addWidget(layerLabel);

        layerValue = new QLineEdit(centralwidget);
        layerValue->setObjectName("layerValue");
        QSizePolicy sizePolicy3(QSizePolicy::Policy::MinimumExpanding, QSizePolicy::Policy::Fixed);
        sizePolicy3.setHorizontalStretch(0);
        sizePolicy3.setVerticalStretch(0);
        sizePolicy3.setHeightForWidth(layerValue->sizePolicy().hasHeightForWidth());
        layerValue->setSizePolicy(sizePolicy3);
        layerValue->setMaximumSize(QSize(40, 16777215));
        layerValue->setCursor(QCursor(Qt::CursorShape::IBeamCursor));
        layerValue->setContextMenuPolicy(Qt::ContextMenuPolicy::NoContextMenu);
        layerValue->setMaxLength(3);
        layerValue->setFrame(false);
        layerValue->setEchoMode(QLineEdit::EchoMode::Normal);
        layerValue->setAlignment(Qt::AlignmentFlag::AlignCenter);

        verticalLayout_4->addWidget(layerValue);

        horizontalLayout_7 = new QHBoxLayout();
        horizontalLayout_7->setObjectName("horizontalLayout_7");
        horizontalSpacer = new QSpacerItem(5, 20, QSizePolicy::Policy::Expanding, QSizePolicy::Policy::Minimum);

        horizontalLayout_7->addItem(horizontalSpacer);

        layerSlider = new QSlider(centralwidget);
        layerSlider->setObjectName("layerSlider");
        QSizePolicy sizePolicy4(QSizePolicy::Policy::Maximum, QSizePolicy::Policy::Expanding);
        sizePolicy4.setHorizontalStretch(0);
        sizePolicy4.setVerticalStretch(0);
        sizePolicy4.setHeightForWidth(layerSlider->sizePolicy().hasHeightForWidth());
        layerSlider->setSizePolicy(sizePolicy4);
        layerSlider->setMinimum(1);
        layerSlider->setMaximum(1);
        layerSlider->setOrientation(Qt::Orientation::Vertical);
        layerSlider->setInvertedAppearance(true);

        horizontalLayout_7->addWidget(layerSlider);

        horizontalSpacer_2 = new QSpacerItem(5, 20, QSizePolicy::Policy::Expanding, QSizePolicy::Policy::Minimum);

        horizontalLayout_7->addItem(horizontalSpacer_2);


        verticalLayout_4->addLayout(horizontalLayout_7);

        layerSpaceDown = new QSpacerItem(20, 40, QSizePolicy::Policy::Minimum, QSizePolicy::Policy::Expanding);

        verticalLayout_4->addItem(layerSpaceDown);


        horizontalLayout->addLayout(verticalLayout_4);

        tabWidget = new QTabWidget(centralwidget);
        tabWidget->setObjectName("tabWidget");
        tabWidget->setTabShape(QTabWidget::TabShape::Rounded);
        tabWidget->setElideMode(Qt::TextElideMode::ElideNone);
        tab = new QWidget();
        tab->setObjectName("tab");
        verticalLayout_8 = new QVBoxLayout(tab);
        verticalLayout_8->setObjectName("verticalLayout_8");
        windowingGroupBox = new QGroupBox(tab);
        windowingGroupBox->setObjectName("windowingGroupBox");
        verticalLayout_6 = new QVBoxLayout(windowingGroupBox);
        verticalLayout_6->setObjectName("verticalLayout_6");
        horizontalLayout_5 = new QHBoxLayout();
        horizontalLayout_5->setObjectName("horizontalLayout_5");
        windowCenterLabel = new QLabel(windowingGroupBox);
        windowCenterLabel->setObjectName("windowCenterLabel");

        horizontalLayout_5->addWidget(windowCenterLabel);

        windowingCenterValue = new QLineEdit(windowingGroupBox);
        windowingCenterValue->setObjectName("windowingCenterValue");
        windowingCenterValue->setMaxLength(5);

        horizontalLayout_5->addWidget(windowingCenterValue);

        horizontalLayout_5->setStretch(0, 1);
        horizontalLayout_5->setStretch(1, 1);

        verticalLayout_6->addLayout(horizontalLayout_5);

        windowCenterSlider = new QSlider(windowingGroupBox);
        windowCenterSlider->setObjectName("windowCenterSlider");
        QSizePolicy sizePolicy5(QSizePolicy::Policy::Expanding, QSizePolicy::Policy::Fixed);
        sizePolicy5.setHorizontalStretch(0);
        sizePolicy5.setVerticalStretch(0);
        sizePolicy5.setHeightForWidth(windowCenterSlider->sizePolicy().hasHeightForWidth());
        windowCenterSlider->setSizePolicy(sizePolicy5);
        windowCenterSlider->setMinimum(-1024);
        windowCenterSlider->setMaximum(3071);
        windowCenterSlider->setValue(0);
        windowCenterSlider->setSliderPosition(0);
        windowCenterSlider->setOrientation(Qt::Orientation::Horizontal);

        verticalLayout_6->addWidget(windowCenterSlider);

        horizontalLayout_6 = new QHBoxLayout();
        horizontalLayout_6->setObjectName("horizontalLayout_6");
        windowWidthLabel = new QLabel(windowingGroupBox);
        windowWidthLabel->setObjectName("windowWidthLabel");

        horizontalLayout_6->addWidget(windowWidthLabel);

        windowingWidthValue = new QLineEdit(windowingGroupBox);
        windowingWidthValue->setObjectName("windowingWidthValue");
        windowingWidthValue->setMaxLength(4);

        horizontalLayout_6->addWidget(windowingWidthValue);

        horizontalLayout_6->setStretch(1, 1);

        verticalLayout_6->addLayout(horizontalLayout_6);

        windowWidthSlider = new QSlider(windowingGroupBox);
        windowWidthSlider->setObjectName("windowWidthSlider");
        windowWidthSlider->setMinimum(1);
        windowWidthSlider->setMaximum(2059);
        windowWidthSlider->setValue(800);
        windowWidthSlider->setSliderPosition(800);
        windowWidthSlider->setOrientation(Qt::Orientation::Horizontal);
        windowWidthSlider->setTickPosition(QSlider::TickPosition::NoTicks);

        verticalLayout_6->addWidget(windowWidthSlider);


        verticalLayout_8->addWidget(windowingGroupBox);

        segmentationGroupBox = new QGroupBox(tab);
        segmentationGroupBox->setObjectName("segmentationGroupBox");
        verticalLayout_7 = new QVBoxLayout(segmentationGroupBox);
        verticalLayout_7->setObjectName("verticalLayout_7");
        segmentationCheckbox = new QCheckBox(segmentationGroupBox);
        segmentationCheckbox->setObjectName("segmentationCheckbox");

        verticalLayout_7->addWidget(segmentationCheckbox);

        horizontalLayout_8 = new QHBoxLayout();
        horizontalLayout_8->setObjectName("horizontalLayout_8");
        segmentationHUThresholdLabel = new QLabel(segmentationGroupBox);
        segmentationHUThresholdLabel->setObjectName("segmentationHUThresholdLabel");

        horizontalLayout_8->addWidget(segmentationHUThresholdLabel);

        segmentationThresholdValue = new QLineEdit(segmentationGroupBox);
        segmentationThresholdValue->setObjectName("segmentationThresholdValue");
        segmentationThresholdValue->setMaxLength(5);

        horizontalLayout_8->addWidget(segmentationThresholdValue);

        horizontalLayout_8->setStretch(0, 1);
        horizontalLayout_8->setStretch(1, 1);

        verticalLayout_7->addLayout(horizontalLayout_8);

        segmentationThresholdSlider = new QSlider(segmentationGroupBox);
        segmentationThresholdSlider->setObjectName("segmentationThresholdSlider");
        sizePolicy5.setHeightForWidth(segmentationThresholdSlider->sizePolicy().hasHeightForWidth());
        segmentationThresholdSlider->setSizePolicy(sizePolicy5);
        segmentationThresholdSlider->setMinimum(-1024);
        segmentationThresholdSlider->setMaximum(3071);
        segmentationThresholdSlider->setValue(0);
        segmentationThresholdSlider->setSliderPosition(0);
        segmentationThresholdSlider->setOrientation(Qt::Orientation::Horizontal);

        verticalLayout_7->addWidget(segmentationThresholdSlider);


        verticalLayout_8->addWidget(segmentationGroupBox);

        renderingGroupBox = new QGroupBox(tab);
        renderingGroupBox->setObjectName("renderingGroupBox");
        verticalLayout_5 = new QVBoxLayout(renderingGroupBox);
        verticalLayout_5->setObjectName("verticalLayout_5");
        horizontalLayout_10 = new QHBoxLayout();
        horizontalLayout_10->setObjectName("horizontalLayout_10");
        renderingHUThresholdLabel = new QLabel(renderingGroupBox);
        renderingHUThresholdLabel->setObjectName("renderingHUThresholdLabel");

        horizontalLayout_10->addWidget(renderingHUThresholdLabel);

        renderingThresholdValue = new QLineEdit(renderingGroupBox);
        renderingThresholdValue->setObjectName("renderingThresholdValue");
        renderingThresholdValue->setMaxLength(5);

        horizontalLayout_10->addWidget(renderingThresholdValue);

        horizontalLayout_10->setStretch(0, 1);
        horizontalLayout_10->setStretch(1, 1);

        verticalLayout_5->addLayout(horizontalLayout_10);

        renderingThresholdSlider = new QSlider(renderingGroupBox);
        renderingThresholdSlider->setObjectName("renderingThresholdSlider");
        renderingThresholdSlider->setMinimum(-1024);
        renderingThresholdSlider->setMaximum(3071);
        renderingThresholdSlider->setSingleStep(16);
        renderingThresholdSlider->setOrientation(Qt::Orientation::Horizontal);

        verticalLayout_5->addWidget(renderingThresholdSlider);

        render3D_button = new QPushButton(renderingGroupBox);
        render3D_button->setObjectName("render3D_button");

        verticalLayout_5->addWidget(render3D_button);


        verticalLayout_8->addWidget(renderingGroupBox);

        regionGrowingGroupBox = new QGroupBox(tab);
        regionGrowingGroupBox->setObjectName("regionGrowingGroupBox");
        verticalLayout_3 = new QVBoxLayout(regionGrowingGroupBox);
        verticalLayout_3->setObjectName("verticalLayout_3");
        horizontalLayout_12 = new QHBoxLayout();
        horizontalLayout_12->setObjectName("horizontalLayout_12");
        regionGrowingHUThresholdLabel = new QLabel(regionGrowingGroupBox);
        regionGrowingHUThresholdLabel->setObjectName("regionGrowingHUThresholdLabel");

        horizontalLayout_12->addWidget(regionGrowingHUThresholdLabel);

        regionGrowingThresholdValue = new QLineEdit(regionGrowingGroupBox);
        regionGrowingThresholdValue->setObjectName("regionGrowingThresholdValue");
        regionGrowingThresholdValue->setMaxLength(5);

        horizontalLayout_12->addWidget(regionGrowingThresholdValue);

        horizontalLayout_12->setStretch(0, 1);
        horizontalLayout_12->setStretch(1, 1);

        verticalLayout_3->addLayout(horizontalLayout_12);

        regionGrowingThresholdSlider = new QSlider(regionGrowingGroupBox);
        regionGrowingThresholdSlider->setObjectName("regionGrowingThresholdSlider");
        regionGrowingThresholdSlider->setMinimum(0);
        regionGrowingThresholdSlider->setMaximum(2059);
        regionGrowingThresholdSlider->setSingleStep(1);
        regionGrowingThresholdSlider->setValue(50);
        regionGrowingThresholdSlider->setOrientation(Qt::Orientation::Horizontal);

        verticalLayout_3->addWidget(regionGrowingThresholdSlider);

        regionGrowing_Button = new QPushButton(regionGrowingGroupBox);
        regionGrowing_Button->setObjectName("regionGrowing_Button");

        verticalLayout_3->addWidget(regionGrowing_Button);


        verticalLayout_8->addWidget(regionGrowingGroupBox);

        verticalSpacer = new QSpacerItem(20, 40, QSizePolicy::Policy::Minimum, QSizePolicy::Policy::Expanding);

        verticalLayout_8->addItem(verticalSpacer);

        tabWidget->addTab(tab, QString());
        tab_2 = new QWidget();
        tab_2->setObjectName("tab_2");
        verticalLayout_2 = new QVBoxLayout(tab_2);
        verticalLayout_2->setObjectName("verticalLayout_2");
        coordsGroupBox = new QGroupBox(tab_2);
        coordsGroupBox->setObjectName("coordsGroupBox");
        verticalLayout_9 = new QVBoxLayout(coordsGroupBox);
        verticalLayout_9->setObjectName("verticalLayout_9");
        label_4 = new QLabel(coordsGroupBox);
        label_4->setObjectName("label_4");

        verticalLayout_9->addWidget(label_4);

        horizontalLayout_4 = new QHBoxLayout();
        horizontalLayout_4->setObjectName("horizontalLayout_4");
        setLandmarks_button = new QPushButton(coordsGroupBox);
        setLandmarks_button->setObjectName("setLandmarks_button");

        horizontalLayout_4->addWidget(setLandmarks_button);

        deleteLandmarks_button = new QPushButton(coordsGroupBox);
        deleteLandmarks_button->setObjectName("deleteLandmarks_button");

        horizontalLayout_4->addWidget(deleteLandmarks_button);


        verticalLayout_9->addLayout(horizontalLayout_4);

        horizontalLayout_9 = new QHBoxLayout();
        horizontalLayout_9->setObjectName("horizontalLayout_9");
        redLandmark_Label = new LandmarkLabel(coordsGroupBox);
        redLandmark_Label->setObjectName("redLandmark_Label");

        horizontalLayout_9->addWidget(redLandmark_Label);

        redLandmark_Combobox = new QComboBox(coordsGroupBox);
        redLandmark_Combobox->setObjectName("redLandmark_Combobox");
        redLandmark_Combobox->setMaxVisibleItems(3);

        horizontalLayout_9->addWidget(redLandmark_Combobox);

        horizontalLayout_9->setStretch(0, 1);
        horizontalLayout_9->setStretch(1, 5);

        verticalLayout_9->addLayout(horizontalLayout_9);

        horizontalLayout_11 = new QHBoxLayout();
        horizontalLayout_11->setObjectName("horizontalLayout_11");
        greenLandmark_Label = new LandmarkLabel(coordsGroupBox);
        greenLandmark_Label->setObjectName("greenLandmark_Label");

        horizontalLayout_11->addWidget(greenLandmark_Label);

        greenLandmark_Combobox = new QComboBox(coordsGroupBox);
        greenLandmark_Combobox->setObjectName("greenLandmark_Combobox");
        greenLandmark_Combobox->setMaxVisibleItems(3);

        horizontalLayout_11->addWidget(greenLandmark_Combobox);

        horizontalLayout_11->setStretch(0, 1);
        horizontalLayout_11->setStretch(1, 5);

        verticalLayout_9->addLayout(horizontalLayout_11);

        horizontalLayout_13 = new QHBoxLayout();
        horizontalLayout_13->setObjectName("horizontalLayout_13");
        blueLandmark_Label = new LandmarkLabel(coordsGroupBox);
        blueLandmark_Label->setObjectName("blueLandmark_Label");

        horizontalLayout_13->addWidget(blueLandmark_Label);

        blueLandmark_Combobox = new QComboBox(coordsGroupBox);
        blueLandmark_Combobox->setObjectName("blueLandmark_Combobox");
        blueLandmark_Combobox->setMaxVisibleItems(3);

        horizontalLayout_13->addWidget(blueLandmark_Combobox);

        horizontalLayout_13->setStretch(0, 1);
        horizontalLayout_13->setStretch(1, 5);

        verticalLayout_9->addLayout(horizontalLayout_13);

        calcPlaningCoords_Button = new QPushButton(coordsGroupBox);
        calcPlaningCoords_Button->setObjectName("calcPlaningCoords_Button");

        verticalLayout_9->addWidget(calcPlaningCoords_Button);


        verticalLayout_2->addWidget(coordsGroupBox);

        SchnittebenenGroupBox = new QGroupBox(tab_2);
        SchnittebenenGroupBox->setObjectName("SchnittebenenGroupBox");
        verticalLayout_10 = new QVBoxLayout(SchnittebenenGroupBox);
        verticalLayout_10->setObjectName("verticalLayout_10");
        horizontalLayout_15 = new QHBoxLayout();
        horizontalLayout_15->setObjectName("horizontalLayout_15");
        femurkopfzentrum_anpassen_pushbutton = new QPushButton(SchnittebenenGroupBox);
        femurkopfzentrum_anpassen_pushbutton->setObjectName("femurkopfzentrum_anpassen_pushbutton");

        horizontalLayout_15->addWidget(femurkopfzentrum_anpassen_pushbutton);


        verticalLayout_10->addLayout(horizontalLayout_15);

        schnittebene_bestimmen_Button = new QPushButton(SchnittebenenGroupBox);
        schnittebene_bestimmen_Button->setObjectName("schnittebene_bestimmen_Button");

        verticalLayout_10->addWidget(schnittebene_bestimmen_Button);


        verticalLayout_2->addWidget(SchnittebenenGroupBox);

        AufklappwinkelGroupbox = new QGroupBox(tab_2);
        AufklappwinkelGroupbox->setObjectName("AufklappwinkelGroupbox");
        verticalLayout_11 = new QVBoxLayout(AufklappwinkelGroupbox);
        verticalLayout_11->setObjectName("verticalLayout_11");
        calc_aufklappwinkel_Pushbutton = new QPushButton(AufklappwinkelGroupbox);
        calc_aufklappwinkel_Pushbutton->setObjectName("calc_aufklappwinkel_Pushbutton");

        verticalLayout_11->addWidget(calc_aufklappwinkel_Pushbutton);

        horizontalLayout_16 = new QHBoxLayout();
        horizontalLayout_16->setObjectName("horizontalLayout_16");
        aufklappwinkel_label = new QLabel(AufklappwinkelGroupbox);
        aufklappwinkel_label->setObjectName("aufklappwinkel_label");

        horizontalLayout_16->addWidget(aufklappwinkel_label);

        aufklappwinkel_lineedit = new QLineEdit(AufklappwinkelGroupbox);
        aufklappwinkel_lineedit->setObjectName("aufklappwinkel_lineedit");

        horizontalLayout_16->addWidget(aufklappwinkel_lineedit);

        horizontalLayout_16->setStretch(0, 1);
        horizontalLayout_16->setStretch(1, 1);

        verticalLayout_11->addLayout(horizontalLayout_16);

        aufklappwinkel_Slider = new QSlider(AufklappwinkelGroupbox);
        aufklappwinkel_Slider->setObjectName("aufklappwinkel_Slider");
        aufklappwinkel_Slider->setMinimum(0);
        aufklappwinkel_Slider->setMaximum(1);
        aufklappwinkel_Slider->setOrientation(Qt::Orientation::Horizontal);

        verticalLayout_11->addWidget(aufklappwinkel_Slider);


        verticalLayout_2->addWidget(AufklappwinkelGroupbox);

        planung_speichern_Button = new QPushButton(tab_2);
        planung_speichern_Button->setObjectName("planung_speichern_Button");

        verticalLayout_2->addWidget(planung_speichern_Button);

        verticalSpacer_2 = new QSpacerItem(20, 40, QSizePolicy::Policy::Minimum, QSizePolicy::Policy::Expanding);

        verticalLayout_2->addItem(verticalSpacer_2);

        tabWidget->addTab(tab_2, QString());

        horizontalLayout->addWidget(tabWidget);

        horizontalLayout->setStretch(0, 8);
        MainWindow->setCentralWidget(centralwidget);
        menubar = new QMenuBar(MainWindow);
        menubar->setObjectName("menubar");
        menubar->setGeometry(QRect(0, 0, 1433, 23));
        MainWindow->setMenuBar(menubar);
        statusbar = new QStatusBar(MainWindow);
        statusbar->setObjectName("statusbar");
        MainWindow->setStatusBar(statusbar);

        retranslateUi(MainWindow);

        tabWidget->setCurrentIndex(0);


        QMetaObject::connectSlotsByName(MainWindow);
    } // setupUi

    void retranslateUi(QMainWindow *MainWindow)
    {
        MainWindow->setWindowTitle(QCoreApplication::translate("MainWindow", "MainWindow", nullptr));
        drawingArea_3D->setText(QString());
        drawingArea->setText(QString());
        label->setText(QCoreApplication::translate("MainWindow", "Rotation:", nullptr));
        lockrotation_Pushbutton->setText(QCoreApplication::translate("MainWindow", "Sperren", nullptr));
        resetRotation_Pushbutton->setText(QCoreApplication::translate("MainWindow", "Zur\303\274cksetzen", nullptr));
        loadImageButton->setText(QCoreApplication::translate("MainWindow", "Bild Laden", nullptr));
        layerLabel->setText(QCoreApplication::translate("MainWindow", "Layer", nullptr));
        layerValue->setText(QCoreApplication::translate("MainWindow", "1", nullptr));
        windowingGroupBox->setTitle(QCoreApplication::translate("MainWindow", "Fensterung", nullptr));
        windowCenterLabel->setText(QCoreApplication::translate("MainWindow", "Fensterung Zentrum", nullptr));
        windowingCenterValue->setText(QCoreApplication::translate("MainWindow", "0", nullptr));
        windowWidthLabel->setText(QCoreApplication::translate("MainWindow", "Fensterung Breite", nullptr));
        windowingWidthValue->setText(QCoreApplication::translate("MainWindow", "800", nullptr));
        segmentationGroupBox->setTitle(QCoreApplication::translate("MainWindow", "Segmentierung", nullptr));
        segmentationCheckbox->setText(QCoreApplication::translate("MainWindow", "Segmentierung", nullptr));
        segmentationHUThresholdLabel->setText(QCoreApplication::translate("MainWindow", "HU-Grenzwert", nullptr));
        segmentationThresholdValue->setText(QCoreApplication::translate("MainWindow", "0", nullptr));
        renderingGroupBox->setTitle(QCoreApplication::translate("MainWindow", "3D Rendering", nullptr));
        renderingHUThresholdLabel->setText(QCoreApplication::translate("MainWindow", "HU-Grenzwert", nullptr));
        renderingThresholdValue->setText(QCoreApplication::translate("MainWindow", "0", nullptr));
        render3D_button->setText(QCoreApplication::translate("MainWindow", "Render 3D", nullptr));
        regionGrowingGroupBox->setTitle(QCoreApplication::translate("MainWindow", "Freistellen", nullptr));
        regionGrowingHUThresholdLabel->setText(QCoreApplication::translate("MainWindow", "HU-Grenzwert", nullptr));
        regionGrowingThresholdValue->setText(QCoreApplication::translate("MainWindow", "50", nullptr));
        regionGrowing_Button->setText(QCoreApplication::translate("MainWindow", "Freistellen", nullptr));
        tabWidget->setTabText(tabWidget->indexOf(tab), QCoreApplication::translate("MainWindow", "Visualisierung", nullptr));
        coordsGroupBox->setTitle(QCoreApplication::translate("MainWindow", "Koordinatensystem", nullptr));
        label_4->setText(QCoreApplication::translate("MainWindow", "Landmarken", nullptr));
        setLandmarks_button->setText(QCoreApplication::translate("MainWindow", "Hinzuf\303\274gen", nullptr));
        deleteLandmarks_button->setText(QCoreApplication::translate("MainWindow", "L\303\266schen", nullptr));
        redLandmark_Label->setText(QString());
        greenLandmark_Label->setText(QString());
        blueLandmark_Label->setText(QString());
        calcPlaningCoords_Button->setText(QCoreApplication::translate("MainWindow", "Koordinatensystem anpassen", nullptr));
        SchnittebenenGroupBox->setTitle(QCoreApplication::translate("MainWindow", "Schnittebenenplanung", nullptr));
        femurkopfzentrum_anpassen_pushbutton->setText(QCoreApplication::translate("MainWindow", "Femurkopfzentrum Bestimmen", nullptr));
        schnittebene_bestimmen_Button->setText(QCoreApplication::translate("MainWindow", "Schnittebene Bestimmen", nullptr));
        AufklappwinkelGroupbox->setTitle(QCoreApplication::translate("MainWindow", "Aufklappwinkel", nullptr));
        calc_aufklappwinkel_Pushbutton->setText(QCoreApplication::translate("MainWindow", "Optimalen Winkel berechnen", nullptr));
        aufklappwinkel_label->setText(QCoreApplication::translate("MainWindow", "Aufklappwinkel \302\260", nullptr));
        aufklappwinkel_lineedit->setText(QCoreApplication::translate("MainWindow", "0", nullptr));
        planung_speichern_Button->setText(QCoreApplication::translate("MainWindow", "Planung speichern", nullptr));
        tabWidget->setTabText(tabWidget->indexOf(tab_2), QCoreApplication::translate("MainWindow", "Planung", nullptr));
    } // retranslateUi

};

namespace Ui {
    class MainWindow: public Ui_MainWindow {};
} // namespace Ui

QT_END_NAMESPACE

#endif // UI_MAINWINDOW_H
