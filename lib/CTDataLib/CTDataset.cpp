//
// Created by christian on 16.10.24.
//

#include "CTDataset.h"

#include <qelapsedtimer.h>
#include <queue>

#include "Eigen/Core"

CTDataset::~CTDataset() {
    delete[] this->data_;
    delete[] this->depthMap_;
    delete[] this->shadedBuffer_;
    delete[] this->isolatedRegion_;

}
/**
 * @brief Function to read a 3D CT Image from a file
 * The Image is stored in the data_ variable
 * @param[in] filepath Reference of Path to the Image File
 * @param[in] height Height of the Image
 * @param[in] width Width of the Image
 * @param[in] depth Depth of the Image
 * @return ReturnCode for Error handling. Use ReturnCode for Error handling
 */
ReturnCode CTDataset::readImage(const QString &filepath, const size_t height, const size_t width, const size_t depth) {
    // Update Image variables and reserve memory
    height_=height;
    width_=width;
    depth_=depth;
    size_=height*width*depth;

    data_ = new short[size_];
    depthMap_ = new short[height_*width_];
    shadedBuffer_ = new short[height_*width_];
    isolatedRegion_ = new short[size_];

    rotationMatrix_.setIdentity();
   /* data_ = std::make_unique<short[]>(size_);
    depthMap_ = std::make_unique<short[]>(height_*width_);
    shadedBuffer_ = std::make_unique<short[]>(height_*width_);*/
    QFile dataFile(filepath); // Open the datastream

    // Open File and check if file can be accessed
    if (!dataFile.open(QIODevice::ReadOnly))
    {
        // Could not open Image
        return ReturnCode::COULD_NOT_OPEN_FILE;
    }
    // Read the file and check if the filesize matches the expected filesize
    if (dataFile.size() != dataFile.read(reinterpret_cast<char *>(data_), size_*sizeof(short)))
    {
        // Could not read the whole file
        return ReturnCode::COULD_NOT_FULLY_READ_FILE;
    }
    dataFile.close(); // Close the datastream

    return ReturnCode::OK; // Image was read successfully
}

/**
 * @details
 * Function uses internally stored Image Dimensions and Windowing Parameters to create a 2D QImage
 * applyWindow function is used to apply the Windowing function to the Image Data
 * If Segmentation is active - The segmentationMask is drawn in the Image segmentationThreshold_ is used as Threshold
 * If Landmarks are present, they are drawn in the Image
 * QImage is written by setting the pixel values directly in the image data
 * Used Assumption: You can only move in z-Direction
 * @return 2D QImage from 3D Image Data
 */
QImage CTDataset::toQImage() const {
    // Directly set the pixel values in the image data instead of using setPixel (Run time ~ 1/4 of naive approach)
    // For naive approach: Check toQImage_unoptimized
    constexpr QImage::Format format = QImage::Format_RGB32;
    // Create a QImage to store the Image Data. This is later used as return value
    QImage image(this->width_, this->height_, format);
    // Set the Color for the Segmentation Mask

    constexpr uchar mask[] = {255, 0, 255, 255}; // Magenta with full alpha (No Transparency)

    //#pragma omp parallel for Was used before std::thread was part of the task

    //const auto numThreads = std::thread::hardware_concurrency();
    // Do not use all Threads. Task is not heavy enough
    // More Threads lead to no performance improvement. 16 Threads are even slower
    // Guess: Too much overhead for Thread creation and Message Passing for this small task.
    const int nThreads = 4;
    auto lambdaFun = [&](int threadIndex, int numThreads){
        for(int i = threadIndex*height_/numThreads; i < (threadIndex+1)*height_/numThreads; i++) {
            uchar greyvalue; // Must be defined inside the loop for Thread Safety
            for (int j = 0; j < this->width_; j++) {
                // Must be defined inside the loop for Thread Safety
                int index = i * this->height_ + j; // Define Position (Add height_*width_*currentLayer_ for Depth)
                uchar* bits = image.bits() + 4 * index; // Set the pointer to the correct position in the QImage
                // If Segmentation Criteria is met: Set the pixel to the Segmentation Mask - else: Set the pixel to its greyscale value
                if (segmentationActive_ && data_[index+height_*width_*currentLayer_] > segmentationThreshold_) {
                // Set the RGB Mask values
                    *bits++ = mask[0]; // Blue
                    *bits++ = mask[1]; // Green
                    *bits++ = mask[2]; // Red
                    *bits++ = mask[3]; // Alpha (transparency)
                } else {
                    applyWindow(data_[index+height_*width_*currentLayer_], currentWindowingCenter_, currentWindowingWidth_, greyvalue); // Apply windowing function
                    // Set the pixel value to greyscale
                    *bits++ = greyvalue; // Blue
                    *bits++ = greyvalue; // Green
                    *bits++ = greyvalue; // Green
                    *bits++ = static_cast<uchar>(255); // Alpha (transparency)
                }
            }
        }
    };
    // Create Threads
    std::vector<std::thread> threads;
    for (int i = 0; i < nThreads; i++) {
        threads.emplace_back(lambdaFun, i, nThreads);}
    // Wait for Threads to finish
    for (auto& th : threads)
        th.join();
    // Check is very expensive
    // Create small loops to minimize the amount of checks
    // Code is ~10x slower if checks are inside the main loop
    // Outsource the Landmark Drawing to a separate function to be reusable (e.g. 3D image)
    // Do not parallelize the landmark drawing. For loops are very efficient. Thread Creation is probably slower
    if(!landmarks_.isEmpty()) {
        // Define vars before Loop
        int index = 0;
        uchar* bits;
        for (std::tuple landmark : landmarks_) {
            Eigen::Vector3i coords = std::get<0>(landmark);
            int color = std::get<1>(landmark);
            int x = coords.x();
            int y = coords.y();
            int z = coords.z();
            // Go to x and y value of the Landmark and draw a circle around it
            // If the landmark is visible: Draw it with the base color, else draw it with the hidden color
            if (x >= 0 && x < this->width_ && y >= 0 && y < this->height_) {
                for (int i = -circleRadius_; i <= circleRadius_; i++) {
                    for (int j = -circleRadius_; j <= circleRadius_; j++) {
                        if (i * i + j * j <= circleRadius_ * circleRadius_) {
                            index = (y + i) * this->height_ + x + j;
                            bits = image.bits() + 4 * index;
                            if(z == currentLayer_) {
                                *bits++ = baseColors[color].blue(); // Blue
                                *bits++ = baseColors[color].green(); // Green
                                *bits++ = baseColors[color].red(); // Red
                                *bits++ = 255; // Alpha (transparency)
                            } else {
                                *bits++ = hiddenColors[color].blue(); // Blue
                                *bits++ = hiddenColors[color].green(); // Green
                                *bits++ = hiddenColors[color].red(); // Red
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

void CTDataset::setFemoralHeadCenter(int x, int y) {
    const int plane = std::get<0>(landmarks_.front()).z();
    const Eigen::Vector3d center(static_cast<double>(width_)/2.0,static_cast<double>(height_)/2.0,static_cast<double>(depth_)/2.0);
    isFemoralHeadCenterDefined_ = true;
    femoralHeadCenter_ = (rotationMatrix_.transpose()*(Eigen::Vector3d(x, y, plane)-center)+center).unaryExpr([](const double x) { return std::round(x); }).cast<int>();
    Eigen::Vector2d condyleMedial = index_To_LM_Map_.value(0)->head<2>().cast<double>();
    Eigen::Vector2d condyleLateral = index_To_LM_Map_.value(1)->head<2>().cast<double>();
    Eigen::Vector2d femoralHead = femoralHeadCenter_.head<2>().cast<double>();
    condyleAxis_ = (condyleMedial - condyleLateral);
}

void CTDataset::calcPlanningAxis() {
    if(isFemoralHeadCenterDefined_) {
        Eigen::Vector2d condyleMedial = index_To_LM_Map_.value(0)->head<2>().cast<double>();
        Eigen::Vector2d condyleLateral = index_To_LM_Map_.value(1)->head<2>().cast<double>();
        Eigen::Vector2d femoralHead = femoralHeadCenter_.head<2>().cast<double>();
        condyleAxis_ = (condyleMedial - condyleLateral);
        femoralHeadToCondyleMid_ = (femoralHead - (condyleMedial + condyleLateral)/2.0);
    }
}

void CTDataset::calculate2DAngle(Eigen::Vector2d &v1, Eigen::Vector2d &v2) {
    originalAngle_FemoralHeadToCondyleMid_ = (std::acos(v1.dot(v2) / (v1.norm() * v2.norm()))*180.0 / M_PI)-90;
    angle_FemoralHeadToCondyleMid_ = originalAngle_FemoralHeadToCondyleMid_;
}

ReturnCode CTDataset::addLandmark(const std::tuple<Eigen::Vector3i, int> &landmark, bool is3D) {
    if (landmarks_.size()<3) {
        Eigen::Vector3i coords = std::get<0>(landmark);
        if (is3D) {
            const Eigen::Vector3d center(static_cast<double>(width_)/2.0,static_cast<double>(height_)/2.0,static_cast<double>(depth_)/2.0);
            coords = (rotationMatrix_.transpose()*(coords.cast<double>()-center)+center).unaryExpr([](const double x) { return std::round(x); }).cast<int>();
        }
        if (coords.x() < 0 || coords.x() >= width_ || coords.y() < 0 || coords.y() >= height_ || coords.z() < 0 || coords.z() >= depth_) {
            return ReturnCode::LANDMARK_OUT_OF_BOUNDS;
        } else {
            landmarks_.append(std::make_tuple(coords, std::get<1>(landmark)));
            return ReturnCode::OK;
        }
    } else {
        return ReturnCode::TOO_MANY_LANDMARKS;
    }
}

ReturnCode CTDataset::clearLandmarks() {
    landmarks_.clear();
    return ReturnCode::OK;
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

/**
 * @details
 * Function to calculate the Depth Map from the 3D Image Data by going through the Image Data in z-Direction for each x,y Value
 * Depth Map is then the z Position until the renderingThreshold_ is reached
 * Data is stored in the depthMap_ variable
 * Uses all available Threads for calculation
 * @return ReturnCode for Error handling. Use ReturnCode for Error handling
 */
ReturnCode CTDataset::calculateDepthMap_old() {
    // Annahme: Blickrichtung: z=0->z=depth_
    if(depth_<2) {
        return ReturnCode::NON_THREE_DIM_IMAGE; // Depth Map is non existant for 2D Images
    }
    auto numThreads = std::thread::hardware_concurrency();
    if(numThreads == 0) {
        numThreads = 1; // Fallback to 1 if Number of Threads could not be determined
    }
    auto lambdaFun = [&](int threadIndex, int numThreads){
        for(int y = threadIndex*height_/numThreads; y < (threadIndex+1)*height_/numThreads; y++) {
            int value = 0; // Define in outer loop for Thread Safety
            for(int x=0;x<this->width_;x++) {
                for(int z=0;z<this->depth_;z++) {
                    value = data_[z*this->height_*this->width_ + y*this->height_ + x]; // Definition inside the Loop (Thread Safety)
                    depthMap_[y*this->height_ + x] = depth_-1; // Set to max value, if Threshold is not reached
                    if(value > renderingThreshold_) {
                        depthMap_[y*this->height_ + x] = z;
                        break;
                    }
                }
            }
        }
    };
    // Create Threads
    std::vector<std::thread> threads;
    for (int i = 0; i < numThreads; i++) {
        threads.emplace_back(lambdaFun, i, numThreads);}
    // Wait for Threads to finish
    for (auto& th : threads)
        th.join();
    return ReturnCode::OK;
}
//Changed claculateDepthMap with input variables for reusability
ReturnCode CTDataset::calculateDepthMap(short* inputData, const CTImageDims &dims, int threshold, short* depthBuffer) {
    // Annahme: Blickrichtung: z=0->z=depth_
    if(dims.depth<2) {
        return ReturnCode::NON_THREE_DIM_IMAGE; // Depth Map is non existant for 2D Images
    }
    auto numThreads = std::thread::hardware_concurrency(); // Determine Number of Threads
    if(numThreads == 0) {
        numThreads = 1; // Fallback to 1 if Number of Threads could not be determined
    }
    auto lambdaFun = [&](int threadIndex, int numThreads){
        for(int y = threadIndex*dims.height/numThreads; y < (threadIndex+1)*dims.height/numThreads; y++) {
            int value = 0; // Define in outer loop for Thread Safety
            for(int x=0;x<dims.width;x++) {
                for(int z=0;z<dims.depth;z++) {
                    value = inputData[z*dims.height*dims.width + y*dims.height + x]; // Definition inside the Loop (Thread Safety)
                    depthBuffer[y*dims.height + x] = dims.depth-1; // Set to max value, if Threshold is not reached
                    if(value > threshold) {
                        depthBuffer[y*dims.height + x] = z;
                        break;
                    }
                }
            }
        }
    };
    // Create Threads
    std::vector<std::thread> threads;
    for (int i = 0; i < numThreads; i++) {
        threads.emplace_back(lambdaFun, i, numThreads);}
    // Wait for Threads to finish
    for (auto& th : threads)
        th.join();
    return ReturnCode::OK;
}

/**
 * @details
 * Function to render the Depth Buffer from the Depth Map
 * The resulting Shaded Depth Buffer is a 2D Render of the 3D Image.
 * The resulting Shaded Depth Buffer is calculated by going through the Depth Map and calculating the Illumination of each Pixel
 * Illumination is calculated by the formula: I = 255*sx*sy/sqrt((sx*Tx)^2+(sy*Ty)^2+(sx*sy)^2)
 * s is chosen to be constant and is set to 2 in all directions. Tx and Ty are the differences in Depth in x and y direction
 * The Shaded Depth Buffer is stored in the shadedBuffer_ variable
 * Uses all available Threads for calculation
 * @return ReturnCode for Error handling. Use ReturnCode for Error handling
 */
ReturnCode CTDataset::renderDepthBuffer_old() {
    //Annahme: Aus z-Richtung:
    // I =255*sx*sy/sqrt((sx*Tx)^2+(sy*Ty)^2+(sx*sy)^2)
    int s=2; //Schrittweite homogen
    // Do possible calculation outside of loop
    const int lowerBound = static_cast<int>(std::floor(s/2));
    const int upperBound = static_cast<int>(std::ceil(s/2));

    // Doesn't have to be parallelized with std::threads. Using OpenMP to minimize overhead
    #pragma omp parallel for
    for(int i=0;i<this->height_;i++) {
        //Define in outermost loop for Thread Safety
        int index = 0;
        float Tx = 0;
        float Ty = 0;
        float val = 0;
        for(int j=0; j<this->width_;j++) {
            index = i*this->height_+j;
            // White Border
            if(i<upperBound || i > height_-upperBound || j < upperBound || j > width_-upperBound) {
                this->shadedBuffer_[index] = 255;
                continue;
            }
            // Calculate the Illumination of the Pixel by I =255*sx*sy/sqrt((sx*Tx)^2+(sy*Ty)^2+(sx*sy)^2)
            Tx = depthMap_[i*this->height_ + j+lowerBound] - depthMap_[i*this->height_ + j-lowerBound];
            Ty = depthMap_[(i+lowerBound)*this->height_ + j] - depthMap_[(i-lowerBound)*this->height_ + j];
            val = (255*s*s)/(sqrt(pow(s*Tx,2)+pow(s*Ty,2)+pow(s*s,2)));

            shadedBuffer_[i*this->height_+j] = val;
        }
    }
    return ReturnCode::OK;
}

ReturnCode CTDataset::renderDepthBuffer(short* inputDepthMap, const CTImageDims &dims, int s, short* shadedBuffer) {
    //Annahme: Aus z-Richtung:
    // I =255*sx*sy/sqrt((sx*Tx)^2+(sy*Ty)^2+(sx*sy)^2)
    //int s=2; //Schrittweite homogen
    // Do possible calculation outside of loop
    const int lowerBound = static_cast<int>(std::floor(s/2));
    const int upperBound = static_cast<int>(std::ceil(s/2));

    // Doesn't have to be parallelized with std::threads. Using OpenMP to minimize overhead
#pragma omp parallel for
    for(int i=0;i<dims.height;i++) {
        //Define in outermost loop for Thread Safety
        int index = 0;
        float Tx = 0;
        float Ty = 0;
        float val = 0;
        for(int j=0; j<dims.width;j++) {
            index = i*dims.height+j;
            // White Border
            if(i<upperBound || i > dims.height-upperBound || j < upperBound || j > dims.width-upperBound) {
                shadedBuffer[index] = 255;
                continue;
            }
            // Calculate the Illumination of the Pixel by I =255*sx*sy/sqrt((sx*Tx)^2+(sy*Ty)^2+(sx*sy)^2)
            Tx = inputDepthMap[i*dims.height + j+lowerBound] - inputDepthMap[i*dims.height + j-lowerBound];
            Ty = inputDepthMap[(i+lowerBound)*dims.height + j] - inputDepthMap[(i-lowerBound)*dims.height + j];
            val = (255*s*s)/(sqrt(pow(s*Tx,2)+pow(s*Ty,2)+pow(s*s,2)));

            shadedBuffer[i*dims.height+j] = val;
        }
    }
    return ReturnCode::OK;
}

/**
 * @details
 * Creates a QImage from the rendered Depth Map generated by the renderDepthBuffer function
 * Also includes the Landmarks in the Image
 * @return The QImage with the rendered Depth Map and the Landmarks
 */
QImage CTDataset::shadedBufferToQImage() const {
    constexpr QImage::Format format = QImage::Format_RGB32;
    QImage image(this->width_, this->height_, format);

    #pragma omp parallel for
    for (int i = 0; i < this->height_; i++) {
        uchar *bits = image.bits(); // Define in outer Loop for Thread safety
        for (int j = 0; j < this->width_; j++) {
            const int index = i*this->height_ + j;
            bits = image.bits() + 4*index;
            const uint value = static_cast<uint>(std::round(this->shadedBuffer_[index]));
                *bits++ = static_cast<uchar>(value); // Blue
                *bits++ = static_cast<uchar>(value); // Green
                *bits++ = static_cast<uchar>(value); // Red
                *bits++ = static_cast<uchar>(255); // Alpha (transparency)
        }
    }
    // Check is very expensive
    // Create small loops to minimize the amount of checks
    // Code is ~10x slower if checks are inside the main loop
    // Outsource the Landmark Drawing to a separate function to be reusable (e.g. 2D image)
    // Do not parallelize the landmark drawing. For loops are very efficient. Thread Creation is probably slower
    if(!landmarks_.isEmpty()) {
        // Define vars before Loop
        int index = 0;
        const Eigen::Vector3d center(static_cast<double>(width_)/2.0,static_cast<double>(height_)/2.0,static_cast<double>(depth_)/2.0);
        Eigen::Vector3i coords;
        uchar* bits;
        for (std::tuple landmark : landmarks_) {
            coords = std::get<0>(landmark);
            coords = (rotationMatrix_*(coords.cast<double>()-center)+center).unaryExpr([](const double x) { return std::round(x); }).cast<int>();
            int color = std::get<1>(landmark); //simple int vars can be defined within loop. Annahme: Compiler is smart enough to optimize
            int x = coords.x();
            int y = coords.y();
            int z = coords.z();
            // Go to x and y value of the Landmark and draw a circle around it
            // If the landmark is visible: Draw it with the base color, else draw it with the hidden color
            if (x >= 0 && x < this->width_ && y >= 0 && y < this->height_) {
                for (int i = -circleRadius_; i <= circleRadius_; i++) {
                    for (int j = -circleRadius_; j <= circleRadius_; j++) {
                        if (i * i + j * j <= circleRadius_ * circleRadius_) {
                            index = (y + i) * this->height_ + x + j;
                            bits = image.bits() + 4 * index;
                            if(z == getDepthMapValue(x, y)) {
                                *bits++ = baseColors[color].blue(); // Blue
                                *bits++ = baseColors[color].green(); // Green
                                *bits++ = baseColors[color].red(); // Red
                                *bits++ = 255; // Alpha (transparency)
                            } else {
                                *bits++ = hiddenColors[color].blue(); // Blue
                                *bits++ = hiddenColors[color].green(); // Green
                                *bits++ = hiddenColors[color].red(); // Red
                                *bits++ = 255; // Alpha (transparency)

                            }
                        }
                    }
                }
            }
        }
    }
    qDebug() << isFemoralHeadCenterDefined_;
    if (isFemoralHeadCenterDefined_ && isNoRotation_) {
        QPainter painter(&image);
        // Just to get 100% sure we work in plane
        Eigen::Vector2d condyleMedial = index_To_LM_Map_.value(0)->head<2>().cast<double>();
        Eigen::Vector2d condyleLateral = index_To_LM_Map_.value(1)->head<2>().cast<double>();
        Eigen::Vector2d femoralHead = femoralHeadCenter_.head<2>().cast<double>();
        // Draw the Condyle Axis
        Eigen::Vector2d condyle_direction = condyleAxis_.normalized();
        // Calculate the Axis y = mx + c
        double m = condyle_direction.y() / condyle_direction.x();
        double c = condyleMedial.y() - m * condyleMedial.x();
        // Define Image Edges
        double leftX = 0;            // Left edge x-coordinate
        double leftY = m * leftX + c;
        double rightX = width_;     // Right edge x-coordinate
        double rightY = m * rightX + c;
        // Create Points objects to draw the "infinite" line
        Eigen::Vector2d leftPoint(leftX, leftY);
        Eigen::Vector2d rightPoint(rightX, rightY);

        // Set a dashed pen style
        QPen dashedPen(Qt::red);
        dashedPen.setWidth(1);
        dashedPen.setStyle(Qt::DashLine);

        // Draw the line segments with dashed style
        painter.setPen(dashedPen);
        if ((leftPoint - condyleMedial).dot(condyle_direction) < 0.0) {
            painter.drawLine(QLineF(leftPoint.x(), leftPoint.y(), condyleMedial.x(), condyleMedial.y()));
        }
        if ((rightPoint - condyleLateral).dot(condyle_direction) > 0) {
            painter.drawLine(QLineF(rightPoint.x(), rightPoint.y(), condyleLateral.x(), condyleLateral.y()));
        }
        // Connect Landmarks with Solid Line
        QPen solidPen(Qt::red);
        solidPen.setWidth(1);
        solidPen.setStyle(Qt::SolidLine);
        painter.setPen(solidPen);
        painter.drawLine(QLineF(condyleMedial.x(), condyleMedial.y(), condyleLateral.x(), condyleLateral.y()));

        //Draw Line to Femoral Head Center
        Eigen::Vector2d middlePoint = (condyleMedial + condyleLateral) / 2;
        dashedPen.setWidth(3);
        painter.setPen(dashedPen);

        // 3. Draw the line from P3 to the projected point
        painter.drawLine(QLineF(femoralHead.x(), femoralHead.y(), middlePoint.x(), middlePoint.y()));
        qDebug() << "Angle: " << angle_FemoralHeadToCondyleMid_;
    }
    return image;
}

/**
 * @details
 * Function to Apply Windowing for creating the QImage
 * @param[in] hu the HU value of the original image
 * @param[in] windowCenter the Window Center of the Windowing
 * @param[in] windowWidth the Window Width for the Windowing
 * @param[out] greyValue reference to the Grayscale Value to visualize the data (0-255)
 * @return ReturnCode for Error handling. Use ReturnCode for Error handling
 */
ReturnCode CTDataset::applyWindow (const int hu, const int windowCenter, const int windowWidth, uchar& greyValue) {
    float windowWidthF = static_cast<float>(windowWidth);
    float windowCenterF = static_cast<float>(windowCenter);
    float huF = static_cast<float>(hu);

    if (hu <= windowCenterF - windowWidthF/2) {
        greyValue = static_cast<uchar>(0);
    } else if (huF >= windowCenterF + windowWidthF/2) {
        greyValue = static_cast<uchar>(255);
    } else {
        greyValue = static_cast<uchar>(round(255 * (huF - windowCenterF + windowWidthF/2) / windowWidthF));
    }
    if(hu>3071 || hu<-1024)
        return ReturnCode::HU_OUT_OF_RANGE;
    if(windowCenterF>3071 || windowCenterF<-1024)
        return ReturnCode::CENTER_OUT_OF_RANGE;
    if(windowWidthF>4095 || windowWidthF<1)
        return ReturnCode::WIDTH_OUT_OF_RANGE;
    /* Nicht Teil der Aufgabe :(
    if(windowWidthF/2+windowCenterF>3071 || windowCenterF-windowWidthF/2<-1024) {
        return ReturnCode::WINDOW_OUT_OF_RANGE;
    }*/
    //success
    return ReturnCode::OK;
}

ReturnCode CTDataset::regionGrowing(const Eigen::Vector3i &seed) {
    // Naive Approach - To be optmized
    // Queue is faster than Vector if no random access is needed
    std::queue<Eigen::Vector3i> voxel_queue;
    // constant Seed for comparison of Performance Testing
    // Eigen::Vector3i seedtest(131,293,79);
    voxel_queue.push(seed);
    // Predefined Neighbors for Region Growing to loop through
    std::vector neighbors = {
        Eigen::Vector3i(1, 0, 0),  // Right
        Eigen::Vector3i(-1, 0, 0), // Left
        Eigen::Vector3i(0, 1, 0),  // Up
        Eigen::Vector3i(0, -1, 0), // Down
        Eigen::Vector3i(0, 0, 1),  // Forward
        Eigen::Vector3i(0, 0, -1)  // Backward
    };
    int seedIndex = seed(2) * height_ * width_ + seed(1) * height_ + seed(0);
    isolatedRegion_[seedIndex] = 1;
    //Pre-define variables before looping, where possible
    Eigen::Vector3i currentVoxel;
    Eigen::Vector3i neighbor;
    while (!voxel_queue.empty()) {
        currentVoxel = voxel_queue.front();
        sparseIsolatedRegion_.emplace_back(currentVoxel);
        voxel_queue.pop();
        for (Eigen::Vector3i& offset : neighbors) {
            neighbor = currentVoxel + offset; // neighbor vorher definieren macht den Code nicht schneller..
            // Check if neighbor is within bounds
            if (neighbor(0) >= 0 && neighbor(0) < width_ && neighbor(1) >= 0 && neighbor(1) < height_ && neighbor(2) >= 0 && neighbor(2) < depth_) {
                if (const int neighborIndex = neighbor(2) * height_ * width_ + neighbor(1) * width_ + neighbor(0); isolatedRegion_[neighborIndex] == 0){
                    if (data_[neighborIndex]>regionGrowingThreshold_) {
                        isolatedRegion_[neighborIndex] = 1;
                        voxel_queue.push(neighbor);
                    } else {
                        isolatedRegion_[neighborIndex] = -1;
                    }
                }
            }
        }
    }
    return ReturnCode::OK;

}

ReturnCode CTDataset::regionGrowing_Hollow(const Eigen::Vector3i &seed) {
    // Naive Approach - To be optmized
    // Queue is faster than Vector if no random access is needed
    std::queue<Eigen::Vector3i> voxel_queue;
    // constant Seed for comparison of Performance Testing
    // Eigen::Vector3i testseed(131,293,79);
    voxel_queue.push(seed);
    // Predefined Neighbors for Region Growing to loop through
    std::vector neighbors = {
        Eigen::Vector3i(1, 0, 0),  // Right
        Eigen::Vector3i(-1, 0, 0), // Left
        Eigen::Vector3i(0, 1, 0),  // Up
        Eigen::Vector3i(0, -1, 0), // Down
        Eigen::Vector3i(0, 0, 1),  // Forward
        Eigen::Vector3i(0, 0, -1)  // Backward
    };
    int seedIndex = seed(2) * height_ * width_ + seed(1) * height_ + seed(0);
    isolatedRegion_[seedIndex] = 1;
    //Pre-define variables before looping, where possible
    Eigen::Vector3i currentVoxel;
    Eigen::Vector3i neighbor;
    while (!voxel_queue.empty()) {
        currentVoxel = voxel_queue.front();
        //sparseIsolatedRegion_.emplace_back(currentVoxel);
        voxel_queue.pop();
        int neighborCounter = 0;
        int iter =0;
        for (Eigen::Vector3i& offset : neighbors) {
            neighbor = currentVoxel + offset; // neighbor vorher definieren macht den Code nicht schneller..
            // Check if neighbor is within bounds
            if (neighbor(0) >= 0 && neighbor(0) < width_ && neighbor(1) >= 0 && neighbor(1) < height_ && neighbor(2) >= 0 && neighbor(2) < depth_) {
                const int neighborIndex = neighbor(2) * height_ * width_ + neighbor(1) * width_ + neighbor(0);
                if (data_[neighborIndex] > regionGrowingThreshold_) {
                    neighborCounter++;
                    if (isolatedRegion_[neighborIndex] == 0) {
                        isolatedRegion_[neighborIndex] = 1;
                        voxel_queue.push(neighbor);
                    }
                } else {
                    isolatedRegion_[neighborIndex] = -1;
                }
            }
            iter++;
            if (iter==6) {
                if (neighborCounter==6) {
                    sparseIsolatedRegion_.emplace_back(currentVoxel);
                }
                iter = 0;
                neighborCounter = 0;
            }
        }
    }
    return ReturnCode::OK;
}

ReturnCode CTDataset::rotate(const double angleX, const double angleY) {
    // Todo: Test and Optimize
    //Eigen::Matrix3d rotMat;
    //rotMat.setIdentity();
    rotationMatrix_ = Eigen::AngleAxisd(angleX/180.*M_PI, Eigen::Vector3d::UnitX())*rotationMatrix_;
    rotationMatrix_ = Eigen::AngleAxisd(angleY/180.*M_PI, Eigen::Vector3d::UnitY())*rotationMatrix_;
    rotatedSparseIsolatedRegion_.clear();
    const Eigen::Vector3d center(static_cast<double>(width_)/2.0,static_cast<double>(height_)/2.0,static_cast<double>(depth_)/2.0);
    int sparseRegionSize = sparseIsolatedRegion_.size();
   // #pragma omp parallel for
    for (int i=0; i<sparseRegionSize;i++){
        Eigen::Vector3i& point = sparseIsolatedRegion_[i];
        rotatedSparseIsolatedRegion_.emplace_back((rotationMatrix_*(point.cast<double>()-center)+center).unaryExpr([](const double x) { return std::round(x); }).cast<int>());
    }
    return ReturnCode::OK;
}


ReturnCode CTDataset::rotate_and_calcSparseDepthMap(const std::vector<Eigen::Vector3i> &sparseInputData, const CTImageDims &dims, const double angleX, const double angleY, short *depthBuffer) {
    //Combining Rotation and Depth Map Calculation leads to around 90fps (from 7 on single core or 13 in parallel)
    rotationMatrix_ = Eigen::AngleAxisd(angleX/180.*M_PI, Eigen::Vector3d::UnitX())*rotationMatrix_;
    rotationMatrix_ = Eigen::AngleAxisd(angleY/180.*M_PI, Eigen::Vector3d::UnitY())*rotationMatrix_;
    const Eigen::Vector3d center(static_cast<double>(width_)/2.0,static_cast<double>(height_)/2.0,static_cast<double>(depth_)/2.0);
    int sparseRegionSize = sparseInputData.size();
    std::fill(depthBuffer, depthBuffer+dims.height*dims.width, dims.depth-1);
    #pragma omp parallel for
    for (int i=0; i<sparseRegionSize;i++){
        Eigen::Vector3i point = sparseInputData[i];
        point = (rotationMatrix_*(point.cast<double>()-center)+center).unaryExpr([](const double x) { return std::round(x); }).cast<int>();
        if (point(0)>=0 && point(0)<dims.width && point(1)>=0 && point(1)<dims.height && point(2)>=0 && point(2)<dims.depth && point(2) < depthBuffer[point(1)*dims.width + point(0)]) {
            depthBuffer[point(1)*dims.width + point(0)] = point(2);
        }
    }
    return ReturnCode::OK;
}

/**
 *
 * @return
 */
ReturnCode CTDataset::sortSparseIsolatedRegion() {
    std::sort(sparseIsolatedRegion_.begin(), sparseIsolatedRegion_.end(), [](const Eigen::Vector3i& a, const Eigen::Vector3i& b) {
        if (a(2) != b(2))
            return a(2) < b(2);
        if (a(0) != b(0))
            return a(0) < b(0);
        return a(1) < b(1);
    });
    return ReturnCode::OK;
}

ReturnCode CTDataset::calculateSparseDepthMap(const std::vector<Eigen::Vector3i> &sparseInputData, const CTImageDims &dims, short *depthBuffer) {
    // Annahme: Blickrichtung: z=0->z=depth_
    if(dims.depth<2) {
        return ReturnCode::NON_THREE_DIM_IMAGE; // Depth Map is non-existent for 2D Images
    }
    std::fill(depthBuffer, depthBuffer+dims.height*dims.width, dims.depth-1);
    #pragma omp parallel for default(none) shared(sparseInputData, dims, depthBuffer)
    for (int i = 0; i < sparseInputData.size(); i++) {
        // For OMP: Range Based loops are not supported: for (const Eigen::Vector3i &point : sparseInputData) {
        Eigen::Vector3i point = sparseInputData[i]; // Declaration within the loop for Thread Safety
        if (point(0)>=0 && point(0)<dims.width && point(1)>=0 && point(1)<dims.height && point(2)>=0 && point(2)<dims.depth && point(2) < depthBuffer[point(1)*dims.width + point(0)]) {
            depthBuffer[point(1)*dims.width + point(0)] = point(2);
        }
    }
    return ReturnCode::OK;
}

ReturnCode CTDataset::calcPlaningCoordinates(const int redLMIndex, const int greenLMIndex, const int blueLMIndex) {
    // Referenzkoordinaten stimmen -> Now: Do it fast!
    QList<std::tuple<Eigen::Vector3i, int> >::iterator it = landmarks_.begin();
    // Landmark coordinatess in CT Koordinaten.
    index_To_LM_Map_[redLMIndex] = &std::get<0>(*it);
    index_To_LM_Map_[greenLMIndex] = &std::get<0>(*++it);
    index_To_LM_Map_[blueLMIndex] = &std::get<0>(*++it);
  /*  Eigen::Vector3i point1(140, 273, 226);
    Eigen::Vector3i point2(115, 294, 215);
    Eigen::Vector3i point3(160, 332, 37);

    // Allocate memory for the points
    Eigen::Vector3i* ptr1 = new Eigen::Vector3i(point1);
    Eigen::Vector3i* ptr2 = new Eigen::Vector3i(point2);
    Eigen::Vector3i* ptr3 = new Eigen::Vector3i(point3);

    // Insert into the QMap
    index_To_LM_Map.insert(0, ptr1);
    index_To_LM_Map.insert(1, ptr2);
    index_To_LM_Map.insert(2, ptr3);
*/
    //Durch Mapping gilt immer:
    // Index: 0 is Posterior Medial Condyle
    // Index: 1 is Posterior Lateral Condyle
    // Index: 2 is Trochanter Minor
    // Posterior Medial Condyle als Center Definieren / Festhalten
    const Eigen::Vector3i* center = index_To_LM_Map_.value(0);
    const Eigen::Vector3d p3End(static_cast<double>(width_)/2.0,static_cast<double>(height_)/4.0,static_cast<double>(depth_)/2.0);

    // lokale x-Achse: Posterior Lateral Condyle - Posterior Medial Condyle
    // lokale z-Achse: Trochanter Minor - senkrecht auf x achse
    //
    std::fill(depthMap_, depthMap_+height_*width_, depth_-1);

    // Drehung um Z Achse, bis p2.y=P1.y
    Eigen::Vector3d diff = index_To_LM_Map_.value(1)->cast<double>() - center->cast<double>();
    double angle = std::atan2(diff.y(), diff.x());
    Eigen::Matrix3d rotation_matrix;
    rotation_matrix = Eigen::AngleAxisd(-angle, Eigen::Vector3d::UnitZ());
    // Drehen um Y-Achse, bis Z Wert von P1 und P2 gleich ist.

    // P1 ist const, da drum gedreht wird
    Eigen::Vector3d p2 = index_To_LM_Map_.value(1)->cast<double>();
    Eigen::Vector3d p3 = index_To_LM_Map_.value(2)->cast<double>();
    p2 = rotation_matrix * (p2-center->cast<double>())+center->cast<double>();
    diff = p2-center->cast<double>();
    angle = std::atan2(diff.z(), diff.x());
    rotation_matrix = Eigen::AngleAxisd(angle, Eigen::Vector3d::UnitY())*rotation_matrix;
    rotation_matrix = Eigen::AngleAxisd(M_PI, Eigen::Vector3d::UnitY())*rotation_matrix;
    p3 = rotation_matrix * (p3-center->cast<double>())+center->cast<double>();
    diff = p3 - center->cast<double>();
    angle = std::atan2(diff.z(), diff.y());
    rotation_matrix = Eigen::AngleAxisd(-angle, Eigen::Vector3d::UnitX())*rotation_matrix;
    rotation_matrix = Eigen::AngleAxisd(M_PI, Eigen::Vector3d::UnitX())*rotation_matrix;
    p3 = rotation_matrix * (index_To_LM_Map_.value(2)->cast<double>()-center->cast<double>())+center->cast<double>();
    //Manchmal führt die Rotation zum komischen Ergebnissen: Bild irgendwo zentraler verschieben:
    Eigen::Vector3i diffTranslation = (p3 - p3End).unaryExpr([](const double x) { return std::round(x); }).cast<int>();

#pragma omp parallel for
    for (int i=0; i<sparseIsolatedRegion_.size(); i++) {
        sparseIsolatedRegion_[i] = (rotation_matrix*(sparseIsolatedRegion_[i].cast<double>()-center->cast<double>())+center->cast<double>()).unaryExpr([](const double x) { return std::round(x); }).cast<int>();
        sparseIsolatedRegion_[i] = sparseIsolatedRegion_[i]-diffTranslation;
        if (sparseIsolatedRegion_[i](0) >= 0 && sparseIsolatedRegion_[i](0)<width_ && sparseIsolatedRegion_[i](1)>=0 && sparseIsolatedRegion_[i](1)<height_ && sparseIsolatedRegion_[i](2)>=0 && sparseIsolatedRegion_[i](2)<depth_ && sparseIsolatedRegion_[i](2) < depthMap_[sparseIsolatedRegion_[i](1)*width_ + sparseIsolatedRegion_[i](0)]) {
            depthMap_[sparseIsolatedRegion_[i](1)*width_ + sparseIsolatedRegion_[i](0)] = sparseIsolatedRegion_[i](2);
        }
    }

    // Super naive solution to apply rotation and translation to Landmarks -> Optimize
    Eigen::Vector3i lm1 = *index_To_LM_Map_.value(0);
    Eigen::Vector3i lm2 = *index_To_LM_Map_.value(1);
    Eigen::Vector3i lm3 = *index_To_LM_Map_.value(2);
    lm1 = (rotation_matrix*(lm1.cast<double>()-center->cast<double>())+center->cast<double>()).unaryExpr([](const double x) { return std::round(x); }).cast<int>();
    lm1 = lm1-diffTranslation;
    lm2 = (rotation_matrix*(lm2.cast<double>()-center->cast<double>())+center->cast<double>()).unaryExpr([](const double x) { return std::round(x); }).cast<int>();
    lm2 = lm2-diffTranslation;
    lm3 = (rotation_matrix*(lm3.cast<double>()-center->cast<double>())+center->cast<double>()).unaryExpr([](const double x) { return std::round(x); }).cast<int>();
    lm3 = lm3-diffTranslation;
    Eigen::Vector3i *vectorPtr = index_To_LM_Map_[redLMIndex];
    *vectorPtr = lm1;
    vectorPtr = index_To_LM_Map_[greenLMIndex];
    *vectorPtr = lm2;
    vectorPtr = index_To_LM_Map_[blueLMIndex];
    *vectorPtr = lm3;
    translationToCT_ = -diffTranslation;
    rotation_to_origin_ = rotation_matrix.transpose();
    rotationMatrix_.setIdentity();
    return ReturnCode::OK;
}

QImage CTDataset::planningLayerToQImage() {
    // QImage create in function as exact format is needed and checking format and size would be unperformant
    constexpr QImage::Format format = QImage::Format_RGB32;
    // Create a QImage to store the Image Data. This is later used as return value
    QImage image(this->width_, this->height_, format);
    image.fill(Qt::black);
    // Nach Planning ist z für alle LMs gleich
    const int layer = std::get<0>(landmarks_.front()).z();
    // Sorting tested. Isn't worth it
    // Create for loop such it is Thread safe
    for (int i=0;i<sparseIsolatedRegion_.size();i++) {
        Eigen::Vector3i point = sparseIsolatedRegion_[i];
        if (point(2) == layer && point(0)>=0 && point(0)<width_ && point(1)>=0 && point(1)<height_) {
            const int index = point(1)*height_+point(0);
            uchar* bits = image.bits() + 4 * index; // Set the pointer to the correct position in the QImage
            *bits++ = 255; // Blue
            *bits++ = 255; // Green
            *bits++ = 255; // Red
            *bits++ = 255; // Alpha (transparency)
        }
    }
    return image;
}




/**
 * @details Overloaded operator = to copy values from one CTDataset to another CTDataset.
 * Without overloaded operator pointers would be copied, but the data they point to would not be, thus leading to pointers pointing to corrupted memory after copying.
 * @param other CT Dataset to be copied
 * @return The copied CT Dataset
 */
CTDataset& CTDataset::operator=(const CTDataset &other) {
    if(this!=&other) {
        // delete old data before assigning new
        delete[] data_;
        delete[] depthMap_;
        delete[] shadedBuffer_;
        delete[] isolatedRegion_;
        // copy values to new object
        height_ = other.height_;
        width_ = other.width_;
        depth_ = other.depth_;
        size_ = other.size_;
        currentWindowingCenter_ = other.currentWindowingCenter_;
        currentWindowingWidth_ = other.currentWindowingWidth_;
        currentLayer_ = other.currentLayer_;
        segmentationThreshold_ = other.segmentationThreshold_;
        segmentationActive_ = other.segmentationActive_; // int to represent the checkbox states from Qt.
        circleRadius_ = other.circleRadius_;
        renderingThreshold_ = other.renderingThreshold_;
        renderingActive_ = other.renderingActive_; // int for consistency with segmentationActive_
        rotationMatrix_ = other.rotationMatrix_;

        landmarks_ = other.landmarks_;
        data_ = new short[size_];
        depthMap_ = new short[height_*width_];
        shadedBuffer_ = new short[height_*width_];
        isolatedRegion_ = new short[size_];
        std::copy_n(other.data_, other.size_, data_);
        std::copy_n(other.depthMap_, other.height_*other.width_, depthMap_);
        std::copy_n(other.shadedBuffer_, other.height_*other.width_, shadedBuffer_);
        std::copy_n(other.isolatedRegion_,other.size_, isolatedRegion_);
    }
    return *this;
}
