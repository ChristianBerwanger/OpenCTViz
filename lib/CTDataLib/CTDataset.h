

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
    PLANNING_NOT_FINISHED,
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

    /**
    * Getter for Pointer to raw CT image Data.
    * @return data
    */
    short* getData() {return data_;}
    /**
    * Getter for Pointer to DepthMap/DepthBuffer.
    * @return depthMap
    */
    short* getDepthMap() {return depthMap_;}
    /**
    * Getter for Pointer to ShadedBuffer.
    * @return depthMap
    */
    short* getShadedBuffer() {return shadedBuffer_;}
    /**
    * Getter for Pointer to IsolatedRegion in dimensions of original Raw CT image Data.
    * @return isolatedRegion
    */
    short* getIsolatedRegion() {return isolatedRegion_;}
    /**
    * Getter for Rendering Threshold
    * @return renderingThreshold
    */
    int getRenderingThreshold() {return renderingThreshold_;}
    /**
    * Getter for Reference for rotatable Isolated Region after Splitting Geometry in 2.
    * @return rotatableIsolatedRegion
    */
    std::vector<Eigen::Vector3i> &getRotatableIsolatedRegion() {return rotatableIsolatedRegion_;}
    /**
    * Getter for Reference for Solid Isolated Region after Splitting Geometry in 2.
    * @return solidIsolatedRegion
    */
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

    /**
     * Setter for the Bool isRotated -> Used for quick lookup if the Image is rotated
     * @param isRotated
     */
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
 * @brief Returns the number of Landmarks in the List. Handy to get the Index of the next Landmark
 * @return Returns the number of Landmarks in the Image
 */
    [[nodiscard]] int getLandmarkCount() const {return landmarks_.size();}

    /**
     * Getter Method for the Number of CuttingPlanePoints
     * @return Returns the number of Cutting Points in the Image
     */
    [[nodiscard]] int getCuttingPointsCount() const {return cuttingPlanePoints_.size();}

    /**
 * Getter Function of segmentationActive -> Used to know is Segmentation on 2D image is activated
 */
    [[nodiscard]] int isSegmentationActive() const {return segmentationActive_;}

    /**
     * Header only function to set the Rendering Threshold variable - Must be set when changing the Rendering Threshold.
     * @param[in] threshold Sets the Threshold for the 3D Rendering. Should be between -1024 and 3071
     */
    void setRenderingThreshold(const int threshold) {
        renderingThreshold_ = threshold;
    }

    /**
    * Setter for Angle_FemoralHeadToCondyleMid
    * Also calculates the rotation Matrix for the corrected Points and the Rotation of the corrected Femoral Head Center and the Cutting Plane
    * -
    * @return rotatableIsolatedRegion
    */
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
     * Header only function to get the isRegionGrown variable.
     * @return Returns the isRegionGrown_ variable
     */
    bool getIsRegiongrown(){return isRegionGrown_;}

    /**
     * Handy struct to return the Height, Width and Depth of the CT Image
     * @return Returns the Height, Width and Depth of the CT Image
     */
    [[nodiscard]] CTImageDims getImageDims() const {return {height_, width_, depth_};}

/**
* Getter for Reference of Sparse Represention of the Isolated Region.
* @return sparseIsolatedRegion
*/
    [[nodiscard]] std::vector<Eigen::Vector3i> &getSparseIsolatedRegion() {return sparseIsolatedRegion_;}

/**
* Getter for Reference of Sparse Represention of the Rotated Isolated Region.
* @return rotatedSparseIsolatedRegion
*/
    [[nodiscard]] std::vector<Eigen::Vector3i> &getRotatedSparseIsolatedRegion() {return rotatedSparseIsolatedRegion_;}

/**
* Getter for Reference of the Condyle Axis Vector.
* @return condyleAxis
*/
    [[nodiscard]] Eigen::Vector2d &getCondyleAxis() {return condyleAxis_;}

/**
* Getter for Reference of Femoral Head to the Condyle Midpoint Axis.
* @return femoralHeadToCondyleMid
*/
    [[nodiscard]] Eigen::Vector2d &getFemoralHeadToCondyleMid() {return femoralHeadToCondyleMid_;}

/**
* Getter for Reference of Cutting Plane Points.
* @return cuttingPlanePoints
*/
    [[nodiscard]] QList<std::tuple<Eigen::Vector3i, int>> &getCuttingPlanePoints() {return cuttingPlanePoints_;}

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

    /**
 * Deprecated Function to create a QImage from the 3D CT Data. Not optimized and slow. Do not use!
 */
    [[deprecated]] [[nodiscard]] QImage toQImage_unoptimized(int center, int width) const;

    /**
     * Internal function to apply the windowing on the Image
     */
    static ReturnCode applyWindow(int hu, int windowCenter, int windowWidth, uchar& greyValue);

        /**
     * @brief
     * Function to calculate the Depth Map of the Image. The Depth Map is used internally for 3D Rendering
     * The Depth Map is stored in the depthMap_ variable
     * Image Dimension and renderingThreshold_ variables are used for the calculations
     */
    static ReturnCode calculateDepthMap(short* inputData, const CTImageDims &dims, int threshold, short* depthBuffer);

    /**
 * Function to Calculate the DepthMap from a Sparse Representation of the Geometry
 */
    static ReturnCode calculateSparseDepthMap(const std::vector<Eigen::Vector3i> &sparseInputData, const CTImageDims &dims, short* depthBuffer);

    /**
     * @brief Function to render illuminated Image from the Depth Map
     * The Depth Map must be calculated before calling this function
     */
    static ReturnCode renderDepthBuffer(short* inputDepthMap, const CTImageDims &dims, int s, short* shadedBuffer);

    /**
     * Deprecated Method to calculate the RenderDepthBuffer. Not optimized
     */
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

    /**
     * Region Growing Method to segment the Desired Bone in 3D
     */
    ReturnCode regionGrowing(const Eigen::Vector3i &seed);

    /**
     * Region Growing Method which results in a very Sparse Representation -> Too many artifacts. Do not use for now.
     * Maybe use it during Rotation. Rotation is faster and in movement the artifacts are not important
     */
    [[deprecated]] ReturnCode regionGrowing_Hollow(const Eigen::Vector3i &seed);

    /**
     * Deprecated Function for the Visual Rotation of the isolated Bone. Use rotate_and_calcSparseDepthMap
     * Calulation of DepthMap can be done in same loop for higher efficiency
     */
    [[deprecated]] ReturnCode rotate(const double angleX, const double angleY);

    /**
    * Function for the Visual Rotation of the isolated Bone. DepthMap is also calculated while rotating.
    */
    ReturnCode rotate_and_calcSparseDepthMap(const std::vector<Eigen::Vector3i> &sparseInputData, const CTImageDims &dims, const double angleX, const double angleY, short* depthBuffer);

    /**
     * Function to Sort the SparseIsolated Region. The hope is to guarantee faster access to specific coordinates in a sorted List.
     */
    ReturnCode sortSparseIsolatedRegion();

    /**
 * @brief Function to add a Landmark to the Image
 * @param[in] landmark The Landmark to be added. QVector4D is used to store the x, y, z value. w is used to store the index of the Landmark
 * @return ReturnCode for Error handling. Use ReturnCode for Error handling
 */
    ReturnCode addLandmark(const std::tuple<Eigen::Vector3i, int> &landmark, bool is3D);

    /**
  * Delete all Landmarks
  * @return ReturnCode for Error Handling
  */
    ReturnCode clearLandmarks();

/**
* Setter for Femoral Head Center.
*/
    void setFemoralHeadCenter(int x, int y);

/**
* Calculates the Condyle Axis and Femoral Head Center to Condyle Axis based on the Landmarks and Femoral Head Center.
*/
    void calcPlanningAxis();

    /**
    * Calculates the Angle from the Femoral Head Center to the Position 90 Degrees to the Condyle Axis.
    * return The Angle in Radians
    */
    double calculateFemoralHeadDisplacementAngle();

/**
* Function to add Cutting Plane Points (0- RotationAxis 1-Point2).
* @param[in] x x-Coordinate of the Cutting Plane Point
* @param[in] y y-Coordinate of the Cutting Plane Point
* @return ReturnCode for Error Handling
*/
    ReturnCode addCuttingPlanePoints(int x, int y);

    /**
 * Function to Split the Isolated Region along the Cutting Plane
 */
    ReturnCode splitIsolatedRegion();

    /**
    * Calculate and execute the Rotation so that the Bone is front facing
    */
    ReturnCode calcPlaningCoordinates(const int redLMIndex, const int greenLMIndex, const int blueLMIndex);

    /**
     * Correct the "AufklappWinkel"
     */
    double correctAngle();

    /**
    * Function to Calculate the DepthMap from a Sparse Representation of the Geometry
    */
    static ReturnCode rotateSplitRegionAndCreateDepthMap(std::vector<Eigen::Vector3i> &rotatableSparseRegion, std::vector<Eigen::Vector3i> &solidSparseRegion, const Eigen::Vector3d &rotCenter, const CTImageDims &dims, double angle, short* depthBuffer);

    static Eigen::Vector3d Intersection(const Eigen::Vector3d &vPlaneNorm, const Eigen::Vector3d &vPlanePoint, const Eigen::Vector3d &vLineDirection, const Eigen::Vector3d &vLinePoint);
    static double DistancePointToPlane(const Eigen::Vector3d &vPlaneNorm, const Eigen::Vector3d &vPlanePoint, const Eigen::Vector3d &vPoint);

    /**
     * Function to save all needed Planning Data to a File
     */
    ReturnCode savePlanning(QString &filename);

    /**
* Function to clear Variables which are not needed, when jumping back to an older Point.
*/
    ReturnCode setState(SoftwareState state);

    /**
     * @brief Operator overloading to copy the values correctly when assigning CTDataset=otherDTDataset
     */
    CTDataset& operator=(const CTDataset &other);

protected:
    /**
    * Internal Function to Draw Cutting Points and Landmarks in ShadedBufferToQImage
    */
    ReturnCode drawMarkedPoints(QImage &image) const;
    /**
    * Internal Function to Draw Cutting Plane in ShadedBufferToQImage
    */
    ReturnCode drawCuttingPlane(QImage &image) const;
    /**
    * Internal Function to Draw the Femoral Head Center to Condyle Midpoint Axis
    */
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
    bool isRegionGrown_ = false;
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
