

#ifndef CTDATASET_H
#define CTDATASET_H

#if defined(CTDataLib_EXPORT)
# define CTDATALIB_EXPORT_IMPORT Q_DECL_EXPORT
#else
# define CTDATALIB_EXPORT_IMPORT Q_DECL_IMPORT
#endif

#include <QFile>
#include <QMessageBox>
#include <QImage>
#include <QList>
#include <QVector4D>
#include <omp.h>
#include <thread>
#include <algorithm>
#include <cmath>
#include "Eigen/Core"
#include "Eigen/Geometry"
#include <QPoint>
#include <QPen>
#include <QPainter>
#include <QFileInfo>

enum class ReturnCode {
    OK,
    HU_OUT_OF_RANGE,
    CENTER_OUT_OF_RANGE,
    WIDTH_OUT_OF_RANGE,
    WINDOW_OUT_OF_RANGE,
    COULD_NOT_OPEN_FILE,
    COULD_NOT_FULLY_READ_FILE,
    NON_THREE_DIM_IMAGE,
    TOO_MANY_LANDMARKS,
    LANDMARK_OUT_OF_BOUNDS,
    DUPLICATE_LANDMARKS,
    LAST_POINT_SELECTED,
};

enum class SoftwareState {
    INIT,
    IMAGE_LOADED,
    RENDERED3D,
    REGION_GROWN,
    COORDINATE_SYSTEM_DEFINED,
    CUTTING_PLANE_DEFINED,
    PLANNING_FINISHED,
    RESET_ROTATION,
};

/**
 * @author Christian Berwanger
 * @file CTDataset.h
 * Class to store and visualize CT Image Data
 */
#pragma once
class CTDATALIB_EXPORT_IMPORT CTDataset {
public:
    struct CTImageDims {
        size_t width;
        size_t height;
        size_t depth;
    };

    /**
     * Initializes all required variables
     */
    CTDataset() : height_(0), width_(0), depth_(0), size_(0), currentWindowingCenter_(0), currentWindowingWidth_(800), currentLayer_(0), segmentationThreshold_(0), segmentationActive_(0), data_(nullptr), depthMap_(nullptr), shadedBuffer_(nullptr), isolatedRegion_(nullptr) {}
    ~CTDataset();

    short* getData() {return data_;}
    short* getDepthMap() {return depthMap_;}
    short* getShadedBuffer() {return shadedBuffer_;}
    short* getIsolatedRegion() {return isolatedRegion_;}
    int getRenderingThreshold() {return renderingThreshold_;}
    std::vector<Eigen::Vector3i> &getRotatableIsolatedRegion() {return rotatableIsolatedRegion_;}
    std::vector<Eigen::Vector3i> &getSolidIsolatedRegion() {return solidIsolatedRegion_;}


    /**
     * Header only function to set the Windowing Parameters
     * Might think about moving to cpp for readability (Writing in Header files might speed up the process)
     * @param[in] windowCenter sets the Center of the Windowing. Should be between -1024 and 3071
     * @param[in] windowWidth sets the Width of the Windowing. Should be between 1 and 4095
     */
    void setWindowingParameters(const int windowCenter, const int windowWidth) {currentWindowingCenter_ = windowCenter; currentWindowingWidth_ = windowWidth;}

    /**
     * Header only function to set the currentLayer value used for calculations
     * Must always be called, when the Layer in the UI changes
     * @param[in] layer sets the depth value for visualization. Must be between 0 and depth-1
     */
    void setLayer(const int layer){currentLayer_ = layer;}

    void setIsRotated(const bool isRotated) {isRotated_ = isRotated;}

    /**
     * Get Method for currentLayer_ Variable. Used to get the current Layer/Depth value
     * @return Returns the current layer/depth value
     */
    [[nodiscard]] int getLayer() const {return currentLayer_;}

    /**
     * Header only function to set the Segmentation Threshold variable - Must be set when changing the Segmentation Threshold.
     * @param[in] threshold Sets the Threshold for the Segmentation. Should be between -1024 and 3071
     */
    void setSegmentationThreshold(const int threshold) {
        segmentationThreshold_ = threshold;
    }

    /**
     * Header only function to set the Segmentation Active variable.
     * @param[in] active 1 if Segmentation is active, 0 if not
     */
    void setSegmentationActive(const int active) {
        segmentationActive_ = active;
    }

    /**
     * Header only function to set the Rendering Threshold variable - Must be set when changing the Rendering Threshold.
     * @param[in] threshold Sets the Threshold for the 3D Rendering. Should be between -1024 and 3071
     */
    void setRenderingThreshold(const int threshold) {
        renderingThreshold_ = threshold;
    }

    void setAngle_FemoralHeadToCondyleMid(double angle) {
        if (isCuttingPlaneDefined_) {
            angle_FemoralHeadToCondyleMid_ = angle;
            Eigen::Vector3d rotationCenter = std::get<0>(cuttingPlanePoints_.front()).cast<double>();
            correctedPointsRotation_.setIdentity();
            correctedPointsRotation_ = Eigen::AngleAxisd(-angle_FemoralHeadToCondyleMid_, Eigen::Vector3d::UnitZ())*correctedPointsRotation_;
            correctedFemoralHeadCenter_ = (correctedPointsRotation_*(femoralHeadCenter_.cast<double>()-rotationCenter)+rotationCenter).unaryExpr([](const double x) { return std::round(x); }).cast<int>();
            correctedCuttingPlanePoint_ = (correctedPointsRotation_*(std::get<0>(cuttingPlanePoints_.back()).cast<double>()-rotationCenter)+rotationCenter).unaryExpr([](const double x) { return std::round(x); }).cast<int>();
        }
    }

    /**
     * Header only function to set the Rendering Active variable.
     * @param[in] active sets the Rendering Active variable. 1 is active, 0 is inactive
     */
    void setRenderingActive(const int active) {
        renderingActive_ = active;
    }

    /**
     * Header only function to get the Rendering Active variable.
     * @return Returns the renderingActive_ variable. 1 if Rendering is active, 0 if not
     */
    [[nodiscard]] int isRenderingActive() const { return renderingActive_;}

    /**
    * Header only function to set the Rendering Threshold variable - Must be set when changing the Rendering Threshold.
    * @param[in] threshold Sets the Threshold for the 3D Rendering. Should be between -1024 and 3071
    */
    void setRegionGrowingThreshold (const int threshold) {
        regionGrowingThreshold_ = threshold;
    }

    /**
     * Handy struct to return the Height, Width and Depth of the CT Image
     * @return Returns the Height, Width and Depth of the CT Image
     */
    [[nodiscard]] CTImageDims getImageDims() const {return {height_, width_, depth_};}

    [[nodiscard]] std::vector<Eigen::Vector3i> &getSparseIsolatedRegion() {return sparseIsolatedRegion_;}
    [[nodiscard]] std::vector<Eigen::Vector3i> &getRotatedSparseIsolatedRegion() {return rotatedSparseIsolatedRegion_;}
    [[nodiscard]] Eigen::Vector2d &getCondyleAxis() {return condyleAxis_;}
    [[nodiscard]] Eigen::Vector2d &getFemoralHeadToCondyleMid() {return femoralHeadToCondyleMid_;}
    [[nodiscard]] QList<std::tuple<Eigen::Vector3i, int>> &getCuttingPlanePoints() {return cuttingPlanePoints_;}


    void setFemoralHeadCenter(int x, int y);

    void calcPlanningAxis();

    double calculateFemoralHeadDisplacementAngle();


    /**
     * @brief Function to add a Landmark to the Image
     * @param[in] landmark The Landmark to be added. QVector4D is used to store the x, y, z value. w is used to store the index of the Landmark
     * @return ReturnCode for Error handling. Use ReturnCode for Error handling
     */
    ReturnCode addLandmark(const std::tuple<Eigen::Vector3i, int> &landmark, bool is3D);

    ReturnCode addCuttingPlanePoints(int x, int y);

    ReturnCode clearLandmarks();

    /**
     * @brief Returns the number of Landmarks in the List. Handy to get the Index of the next Landmark
     * @return Returns the number of Landmarks in the Image
     */
    [[nodiscard]] int getLandmarkCount() const {return landmarks_.size();}

    [[nodiscard]] int getCuttingPointsCount() const {return cuttingPlanePoints_.size();}


    /**
     * @brief
     * Function to read CT Data from a file and store it in the data_ variable
     * Dimensions of the data is needed as it is not given by the file
     */
    ReturnCode readImage(const QString &filepath, size_t height=0, size_t width=0, size_t depth=0);

    /**
     * Function to create a 2D QImage from the 3D CT Data.
     * Size parameters and currentLayer are used from the class variables and might need to be set before calling toQImage
     * @return 2D QImage from 3D Image Data
     */
    [[nodiscard]] QImage toQImage() const;

    ReturnCode setState(SoftwareState state);

    /**
     * @brief
     * Function to calculate the Depth Map of the Image. The Depth Map is used internally for 3D Rendering
     * The Depth Map is stored in the depthMap_ variable
     * Image Dimension and renderingThreshold_ variables are used for the calculations
     */
    static ReturnCode calculateDepthMap(short* inputData, const CTImageDims &dims, int threshold, short* depthBuffer);

    /**
     * @brief Function to render illuminated Image from the Depth Map
     * The Depth Map must be calculated before calling this function
     */
    static ReturnCode renderDepthBuffer(short* inputDepthMap, const CTImageDims &dims, int s, short* shadedBuffer);

    [[deprecated]] ReturnCode renderDepthBuffer_old();

    /**
     * @brief Function to get the Depth Value of a specific Pixel in the Depth Map
     * Used to Check whether a Landmark is on a specific Depth
     */
    int getDepthMapValue(const int x, const int y) const {return depthMap_[x + y*height_];}

    /**
     * @brief Function to create a QImage from the rendered Depth Map.
     */
    [[nodiscard]] QImage shadedBufferToQImage() const;

    ReturnCode splitIsolatedRegion();


    static ReturnCode calculateSparseDepthMap(const std::vector<Eigen::Vector3i> &sparseInputData, const CTImageDims &dims, short* depthBuffer);

    static ReturnCode rotateSplitRegionAndCreateDepthMap(std::vector<Eigen::Vector3i> &rotatableSparseRegion, std::vector<Eigen::Vector3i> &solidSparseRegion, const Eigen::Vector3d &rotCenter, const CTImageDims &dims, double angle, short* depthBuffer);

    /**
     * Deprecated Function to create a QImage from the 3D CT Data. Not optimized and slow. Do not use!
     */
    [[deprecated]] [[nodiscard]] QImage toQImage_unoptimized(int center, int width) const;

    /**
     * Internal function to apply the windowing on the Image
     */
    static ReturnCode applyWindow(int hu, int windowCenter, int windowWidth, uchar& greyValue);

    /**
     *
     */
    ReturnCode regionGrowing(const Eigen::Vector3i &seed);

    ReturnCode regionGrowing_Hollow(const Eigen::Vector3i &seed);

    ReturnCode rotate(const double angleX, const double angleY);

    ReturnCode rotate_and_calcSparseDepthMap(const std::vector<Eigen::Vector3i> &sparseInputData, const CTImageDims &dims, const double angleX, const double angleY, short* depthBuffer);

    ReturnCode sortSparseIsolatedRegion();

    [[nodiscard]] int isSegmentationActive() const {return segmentationActive_;}

    ReturnCode calcPlaningCoordinates(const int redLMIndex, const int greenLMIndex, const int blueLMIndex);

    double correctAngle();

    static Eigen::Vector3d Intersection(const Eigen::Vector3d &vPlaneNorm, const Eigen::Vector3d &vPlanePoint, const Eigen::Vector3d &vLineDirection, const Eigen::Vector3d &vLinePoint);
    static double DistancePointToPlane(const Eigen::Vector3d &vPlaneNorm, const Eigen::Vector3d &vPlanePoint, const Eigen::Vector3d &vPoint);

    ReturnCode savePlanning(QString &filename);

    /**
     * @brief Operator overloading to copy the values correctly when assigning CTDataset=otherDTDataset
     */
    CTDataset& operator=(const CTDataset &other);

protected:

    ReturnCode drawMarkedPoints(QImage &image) const;

    ReturnCode drawCuttingPlane(QImage &image) const;

    ReturnCode drawFemoralHeadCenterAndCondyleAxis(QImage &image) const;

private:
    size_t height_;
    size_t width_;
    size_t depth_;
    size_t size_;
    int currentWindowingCenter_;
    int currentWindowingWidth_;
    int currentLayer_;
    int segmentationThreshold_;
    int segmentationActive_; // int to represent the checkbox states from Qt.
    int circleRadius_ = 3;
    int renderingThreshold_ = 0;
    int renderingActive_ = 0; // int for consistency with segmentationActive_
    int regionGrowingThreshold_ = 0;
    QColor baseColors[6] = {{255,0,0}, {0, 255, 0}, {0, 0, 255}, {255, 255, 0}, {255, 0, 255}, {0, 255, 255}};
    QColor hiddenColors[6] = {{100,0,0}, {0, 100, 0}, {0, 0, 100}, {100, 100, 0}, {100, 0, 100}, {0, 100, 100}};
    Eigen::Matrix3d rotationMatrix_;
    Eigen::Matrix3d rotation_to_origin_;
    Eigen::Matrix3d correctedPointsRotation_;
    Eigen::Vector3i translationToCT_;
    Eigen::Vector3i femoralHeadCenter_;
    Eigen::Vector3i correctedFemoralHeadCenter_;
    Eigen::Vector3i correctedCuttingPlanePoint_;

    bool isFemoralHeadCenterDefined_ = false;
    bool isRotated_ = false;
    bool isCuttingPlaneDefined_ = false;
    bool isAngleCorrected_ = false;
    QMap<int, Eigen::Vector3i*> index_To_LM_Map_;
    Eigen::Vector2d condyleAxis_;
    Eigen::Vector2d femoralHeadToCondyleMid_;
    double originalAngle_FemoralHeadToCondyleMid_ = 0.0;
    double angle_FemoralHeadToCondyleMid_ = 0.0;

    QList<std::tuple<Eigen::Vector3i, int>> cuttingPlanePoints_;
    QList<std::tuple<Eigen::Vector3i, int>> landmarks_;
    short *data_;
    short *depthMap_;
    short *shadedBuffer_;
    short *isolatedRegion_;
    std::vector<Eigen::Vector3i> sparseHollowRegion_;
    std::vector<Eigen::Vector3i> rotatedSparseIsolatedRegion_;
    std::vector<Eigen::Vector3i> sparseIsolatedRegion_; // x, y, z, value - Use only for very sparse Data
    std::vector<Eigen::Vector3i> rotatableIsolatedRegion_;
    std::vector<Eigen::Vector3i> solidIsolatedRegion_;
};


#endif //CTDATASET_H
