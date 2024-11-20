//
// Created by christian on 16.10.24.
//

#include "CTDataset.h"

#include <QElapsedTimer>

CTDataset::~CTDataset() {
   // delete[] this->data_;
}

int CTDataset::readImage(const QString &filepath, const size_t height, const size_t width, const size_t depth) {
    // Update Image variables
    height_=height;
    width_=width;
    depth_=depth;
    size_=height*width*depth;
    data_ = new short[size_];
    depthMap_ = new short[height_*width_];
    shadedBuffer_ = new short[height_*width_];

    QFile dataFile(filepath); // Open the datastream

    // Open File and check if file can be accessed
    if (!dataFile.open(QIODevice::ReadOnly))
    {
        // Could not open Image
        return 1;
    }
    // Read the file and check if the filesize matches the expected filesize
    if (dataFile.size() != dataFile.read(reinterpret_cast<char *>(data_), size_*sizeof(short)))
    {
        // Could not read the whole file
        return 2;
    }
    dataFile.close(); // Close the datastream

    return 0; // Image was read successfully

}
QImage CTDataset::toQImage() const {
    // Directly set the pixel values in the image data instead of using setPixel (Run time ~ 1/4 of naive approach)
    // For naive approach: Check toQImage_unoptimized
    // Annahme: Bilddaten sind nur 2D: z=1

    // Landmarks handling: Naive approach
    constexpr QImage::Format format = QImage::Format_RGB32;
    // Create a 2D QImage and fill it black
    QImage image(this->width_, this->height_, format);
    uchar* bits = image.bits(); // Get a pointer to the raw image data
    // Iterate over each pixel in the image
    uchar greyvalue;
    constexpr uchar mask[] = {255, 0, 255, 255}; // Magenta with full alpha

    // Do expensive List checks outside of loop
    bool isLandmarksEmpty = landmarks.isEmpty();
    int index = 0; // Init before Loop

    //#pragma omp parallel for private(index, bits, greyvalue) collapse(2)
    for (int i = 0; i < this->height_; i++) {
        for (int j = 0; j < this->width_; j++) {
            index = i * this->height_ + j + height_*width_*currentLayer_; // Define voxel location in the dataArray
            if (segmentationActive_ && data_[index] > segmentationThreshold_) {
                // Set the RGB Mask values
                *bits++ = mask[0]; // Blue
                *bits++ = mask[1]; // Green
                *bits++ = mask[2]; // Red
                *bits++ = mask[3]; // Alpha (transparency)
            } else {
                applyWindow(data_[index], currentWindowingCenter_, currentWindowingWidth_, greyvalue); // Apply windowing function
                // Set the pixel value to greyscale
                *bits++ = greyvalue; // Blue
                *bits++ = greyvalue; // Green
                *bits++ = greyvalue; // Green
                *bits++ = static_cast<uchar>(255); // Alpha (transparency)
            }
        }
    }
    // Check is very expensive
    // Create small loops to minimize the amount of checks
    // Code is ~10x slower if checks are inside the main loop
    if(!isLandmarksEmpty) {
        for (QVector4D landmark : landmarks) {
            int x = static_cast<int>(landmark.x());
            int y = static_cast<int>(landmark.y());
            int w = static_cast<int>(landmark.w());
            if (x >= 0 && x < this->width_ && y >= 0 && y < this->height_) {
                for (int i = -circleRadius; i <= circleRadius; i++) {
                    for (int j = -circleRadius; j <= circleRadius; j++) {
                        if (i * i + j * j <= circleRadius * circleRadius) {
                            index = (y + i) * this->height_ + x + j;
                            bits = image.bits() + 4 * index;
                            if(landmark.z() == currentLayer_) {
                                *bits++ = baseColors[w].blue(); // Blue
                                *bits++ = baseColors[w].green(); // Green
                                *bits++ = baseColors[w].red(); // Red
                                *bits++ = 255; // Alpha (transparency)
                            } else {
                                *bits++ = hiddenColors[w].blue(); // Blue
                                *bits++ = hiddenColors[w].green(); // Green
                                *bits++ = hiddenColors[w].red(); // Red
                                *bits++ = 255; // Alpha (transparency)
                            }
                        }
                    }
                }
            }
        }
    }
    return image;
}

QImage CTDataset::toQImage_unoptimized(const int center, const int width) const {
    // unoptimized, naive approach. uses Qt functions to get the value one by one
    // Cannot Show landmarks. Do not use!
    constexpr QImage::Format format = QImage::Format_Grayscale8;
    QImage image(this->width_, this->height_, format);
    image.fill(Qt::black);
    uchar greyvalue;
    for (int i = 0; i < this->height_; i++) {
        for (int j = 0; j < this->width_; j++) {
            const int index = i*this->width_ + j;
            applyWindow(data_[index], center, width, greyvalue);
            // Set the pixel value
            image.setPixel(j, i, qRgb(greyvalue, greyvalue, greyvalue));
        }
    }
    return image;
}

int CTDataset::applyWindow(const int hu, const int windowCenter, const int windowWidth, uchar& greyValue) {
    if (hu <= windowCenter - windowWidth/2) {
        greyValue = static_cast<uchar>(0);
    } else if (hu >= windowCenter + windowWidth/2) {
        greyValue = static_cast<uchar>(255);
    } else {
        greyValue = static_cast<uchar>(255 * (hu - windowCenter + windowWidth/2) / windowWidth);
    }
    //success
    return 0;
}

int CTDataset::calculateDepthMap() {
    // Annahme: Blickrichtung: z=0->z=depth_
    if(depth_<2) {
        return 1; // Depth Map is non existant for 2D Images
    }
    int value = 0; // Init value
    for(int x=0;x<this->height_;x++) {
        for(int y=0;y<this->width_;y++) {
            for(int z=0;z<this->depth_;z++){
                value = data_[z*this->height_*this->width_ + x*this->height_ + y];
                depthMap_[x*this->height_ + y] = depth_-1; // Set to max value, if Threshold is not reached
                if(value > segmentationThreshold_) {
                    depthMap_[x*this->height_ + y] = z;
                    break;
                }
            }
        }
    }
    return 0;
}

int CTDataset::renderDepthBuffer() {
    //Annahme: Aus z-Richtung:
    // I =255*sx*sy/sqrt((sx*Tx)^2+(sy*Ty)^2+(sx*sy)^2)

    // Works: ToDo: Optimize!
    // ToDo: Parallelize
    int s=2; //Schrittweite homogen
    // Do possible calculation outside of loop
    int lowerBound = static_cast<int>(std::floor(s/2));
    int upperBound = static_cast<int>(std::ceil(s/2));
    int index = 0;
    float Tx = 0;
    float Ty = 0;
    float val = 0;
//#pragma omp parallel for
    for(int i=0;i<this->height_;i++) {
        for(int j=0; j<this->width_;j++) {
            index = i*this->height_+j;
            // Rand ist weiß
            if(i<upperBound || i > height_-upperBound || j < upperBound || j > width_-upperBound) {
                this->shadedBuffer_[index] = 255;
                continue;
            }
            Tx = depthMap_[i*this->height_ + j+lowerBound] - depthMap_[i*this->height_ + j-lowerBound];
            Ty = depthMap_[(i+lowerBound)*this->height_ + j] - depthMap_[(i-lowerBound)*this->height_ + j];
            val = (255*s*s)/(sqrt(pow(s*Tx,2)+pow(s*Ty,2)+pow(s*s,2)));

            shadedBuffer_[i*this->height_+j] = val;
        }
    }
    return 0;
}

QImage CTDataset::depthMapToQImage() const {
    // Unoptimzed, but deprecated
    constexpr QImage::Format format = QImage::Format_RGB32;
    QImage image(this->width_, this->height_, format);
    image.fill(Qt::black);
    for (int i = 0; i < this->height_; i++) {
        for (int j = 0; j < this->width_; j++) {
            const int index = i*this->height_ + j;
            const char value = this->depthMap_[index];
            // Set the pixel value
            image.setPixel(j, i, qRgb(value, value, value));
        }
    }
    return image;
}

QImage CTDataset::shadedBufferToQImage() const {
    constexpr QImage::Format format = QImage::Format_RGB32;
    QImage image(this->width_, this->height_, format);
    uchar* bits = image.bits(); // Get a pointer to the raw image data
    for (int i = 0; i < this->height_; i++) {
        for (int j = 0; j < this->width_; j++) {
            const int index = i*this->height_ + j;
            const uint value = static_cast<uint>(std::round(this->shadedBuffer_[index]));
                *bits++ = static_cast<uchar>(value); // Blue
                *bits++ = static_cast<uchar>(value); // Green
                *bits++ = static_cast<uchar>(value); // Red
                *bits++ = static_cast<uchar>(255); // Alpha (transparency)
        }
    }
    //Loop same as in toQImage
    int index = 0;
    if(!landmarks.isEmpty()) {
        for (QVector4D landmark : landmarks) {
            int x = static_cast<int>(landmark.x());
            int y = static_cast<int>(landmark.y());
            int w = static_cast<int>(landmark.w());
            if (x >= 0 && x < this->width_ && y >= 0 && y < this->height_) {
                for (int i = -circleRadius; i <= circleRadius; i++) {
                    for (int j = -circleRadius; j <= circleRadius; j++) {
                        if (i * i + j * j <= circleRadius * circleRadius) {
                            index = (y + i) * this->height_ + x + j;
                            bits = image.bits() + 4 * index; // Set the pointer to the correct position
                            if(landmark.z() == getDepthMapValue(x, y)) {
                                *bits++ = baseColors[w].blue(); // Blue
                                *bits++ = baseColors[w].green(); // Green
                                *bits++ = baseColors[w].red(); // Red
                                *bits++ = 255; // Alpha (transparency)
                            } else {
                                *bits++ = hiddenColors[w].blue(); // Blue
                                *bits++ = hiddenColors[w].green(); // Green
                                *bits++ = hiddenColors[w].red(); // Red
                                *bits++ = 255; // Alpha (transparency)
                            }
                        }
                    }
                }
            }
        }
    }
    return image;
}

//int CTImage::applyWindow_minmax(const int hu, const int min, const int max) {
    //return applyWindow(hu, max+min/2, max-min);
//}
