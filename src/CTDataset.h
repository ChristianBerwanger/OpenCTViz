

#ifndef CTDATASET_H
#define CTDATASET_H

#include <QFile>
#include <QMessageBox>
#include <QImage>
#include <QList>
#include <QVector4D>
#include <QDebug>
#include <omp.h>
#include <thread>
#include <algorithm>
#include <cmath>


/**
 * @author Christian Berwanger
 * @file CTDataset.h
 * @brief Class to store and visualize CT Image Data
 */
#pragma once
class CTDataset {
public:
    struct CTImageDims {
        size_t width_;
        size_t height_;
        size_t depth_;
    };

    /**
     * Initializes all required variables
     */
    CTDataset() : height_(0), width_(0), depth_(0), size_(0), currentWindowingCenter_(0), currentWindowingWidth_(800), currentLayer_(0), segmentationThreshold_(0), segmentationActive_(0), data_(nullptr), depthMap_(nullptr), shadedBuffer_(nullptr) {}
    ~CTDataset();

    /**
     * Header only function to set the Windowing Parameters
     * Might think about moving to cpp for readability (Writing in Header files might speed up the process)
     * @param windowCenter sets the Center of the Windowing
     * @param windowWidth sets the Width of the Windowing
     */
    void setWindowingParameters(const int windowCenter, const int windowWidth) {currentWindowingCenter_ = windowCenter; currentWindowingWidth_ = windowWidth;}

    /**
     * Header only function to set the currentLayer value used for calculations
     * Must always be called, when the Layer in the UI changes
     * @param layer sets the depth value for visualization
     */
    void setLayer(const int layer){currentLayer_ = layer;}

    /**
     *
     * @param threshold
     */
    void setSegmentationThreshold(const int threshold) {
     segmentationThreshold_ = threshold;
    }

    void setSegmentationActive(const int active) {
     segmentationActive_ = active;
    }

    void setRenderingThreshold(const int threshold) {
     renderingThreshold_ = threshold;
    }

    void setRenderingActive(const int active) {
     renderingActive_ = active;
    }
    /**
     *
     * @return Returns the Height, Width and Depth of the CT Image
     */
    [[nodiscard]] CTImageDims getImageDims() const {return {height_, width_, depth_};}

    /**
     *
     * @return Returns the currently visualized layer/depth value
     */
    [[nodiscard]] int getLayer() const {return currentLayer_;}

    /**
     * Variables are set in readImage, to be able to adapt the size of the image to the loaded data
     * Function to read CT Data from a file and store it in the data_ variable
     * Dimensions of the data is needed as it is not given by the file
     * @param filepath The Filepath of the Image File as QString
     * @param height The height of the image
     * @param width The width of the image
     * @param depth The depth of the image. For 2D Images choose depth=1
     * @return Returns an Error Code for Error handling
     */
    int readImage(const QString &filepath, size_t height=0, size_t width=0, size_t depth=0);

    int calculateDepthMap();
    int renderDepthBuffer();

    int getDepthMapValue(const int x, const int y) const {return depthMap_[x + y*height_];}

    int addLandmark(const QVector4D &landmark) {
        landmarks.append(landmark);
        return 0;
    }

    [[nodiscard]] QVector4D getLandmark(const int index) const {return landmarks.at(index);}

    [[nodiscard]] int getLandmarkCount() const {return landmarks.size();}

    [[nodiscard]] QImage shadedBufferToQImage() const;

    /**
     * Function to create a 2D QImage from the 3D CT Data.
     * Size parameters and currentLayer are used from the class variables and might need to be set before calling toQImage
     * @return 2D QImage from 3D Image Data
     */
    [[nodiscard]] QImage toQImage() const;

    //  Functions: To be removed
    [[deprecated]] [[nodiscard]] QImage toQImage_unoptimized(int center, int width) const;
protected:

    static bool compareLandmarks(const QVector4D &v1, const QVector4D &v2) {
      if (v1.z() != v2.z()) {
        return v1.x() < v2.x();  // Sort by x primarily
      } else {
        return v1.y() < v2.y();  // If x values are equal, sort by y
      }
    }

private:
    size_t height_;
    size_t width_;
    size_t depth_;
    size_t size_;
    int currentWindowingCenter_;
    int currentWindowingWidth_;
    int currentLayer_;
    int segmentationThreshold_;
    int segmentationActive_;
    int circleRadius_ = 3;
    int renderingThreshold_ = 0;
    int renderingActive_ = 0;
    QColor baseColors[6] = {{255,0,0}, {0, 255, 0}, {0, 0, 255}, {255, 255, 0}, {255, 0, 255}, {0, 255, 255}};
    QColor hiddenColors[6] = {{100,0,0}, {0, 100, 0}, {0, 0, 100}, {100, 100, 0}, {100, 0, 100}, {0, 100, 100}};

    QList<QVector4D> landmarks;
    short *data_;
    short *depthMap_;
    short *shadedBuffer_;


    static bool isInCircle(int radius, int x, int y, int centerX, int centerY) {
     return (x - centerX) * (x - centerX) + (y - centerY) * (y - centerY) <= radius * radius;
    }
    /**
     * Internal function to apply the windowing on the Image
     * @param hu the HU value of the original image
     * @param windowCenter the Window Center of the Windowing
     * @param windowWidth the Window Width for the Windowing
     * @param greyValue reference to the Grayscale Value to visualize the data (0-255)
     * @return the Grayscale Value to visualize the data (0-255)
     */
    static int applyWindow(int hu, int windowCenter, int windowWidth, uchar& greyValue);

    /**
     * Internal function to apply the windowing on the Image
     * @param hu the HU value of the original image
     * @param min the minimum Value HU value to be in the Windowing
     * @param max the minimum Value HU value to be in the Windowing
     * @return the Grayscale Value to visualize the data (0-255)
     */
    static int applyWindow_minmax(int hu, int min, int max);
};

#endif //CTDATASET_H
