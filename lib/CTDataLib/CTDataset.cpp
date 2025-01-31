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
 * @details Function to read a 3D CT Image from a file
 * The Image is stored in the data_ variable
 * It is also used as an initializer, where data_, depthMap_, shadedBuffer_ and isolatedRegion_ are allocted dynamically
 * Also: All Matrices are set to Identity
 *
 * @param[in] filepath Reference of Path to the Image File
 * @param[in] height Height of the Image
 * @param[in] width Width of the Image
 * @param[in] depth Depth of the Image
 * @return ReturnCode for Error handling. Use ReturnCode for Error handling
 *
 * @note    The function assumes the image data in the file is stored as a
 *          contiguous sequence of short integers.
 * @note    The caller is responsible for releasing the memory allocated for the buffers by calling `delete[]`
 *          when the data is no longer needed.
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
    /* Todo: Ask if we are allowed to use Smart Pointers, as there is no need to manage the memory manually
    data_ = std::make_unique<short[]>(size_);
    depthMap_ = std::make_unique<short[]>(height_*width_);
    shadedBuffer_ = std::make_unique<short[]>(height_*width_);*/

    rotationMatrix_.setIdentity();
    correctedPointsRotation_.setIdentity();
    rotation_to_origin_.setIdentity();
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
    //const auto numThreads = std::thread::hardware_concurrency();
    // Do not use all Threads. Task is not heavy enough
    // In Tests: More Threads lead to no performance improvement. 16 Threads are even slower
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

/**
* @details Function to draw a Layer of the image to a QImage and apply the Windowing Function.
* @deprecated This function is deprecated due to its inefficiency Use toQImage() instead. Also doesn't support Landmarks anymore.
* @warning This implementation is unoptimized and uses a very naive Approach.
* @param[in] center The Center for the Windowing Function
* @param[in] width The Width for the Windowing Function
*/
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
 * @param[in] inputData Pointer to the Raw CT Data
 * @param[in] dims The Dimensions of the Image
 * @param[in] threshold The Threshold for the Depth Map
 * @param[out] depthBuffer The Depth Map of the Image
 * @return ReturnCode for Error handling. Use ReturnCode for Error handling
 *
 */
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
* @details Function to draw a Layer of the image to a QImage and apply the Windowing Function.
* @deprecated This function is deprecated due to its inefficiency Use renderDepthBuffer() instead.
* @warning This function only works with internal variables.
* @return ReturnCode for Error Handling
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
/**
 * @details
 * Function to render the Depth Buffer from the Depth Map
 * The resulting Shaded Depth Buffer is a 2D Render of the 3D Image.
 * The resulting Shaded Depth Buffer is calculated by going through the Depth Map and calculating the Illumination of each Pixel
 * Illumination is calculated by the formula: I = 255*sx*sy/sqrt((sx*Tx)^2+(sy*Ty)^2+(sx*sy)^2)
 * s is chosen to be constant and is set to 2 in all directions. Tx and Ty are the differences in Depth in x and y direction
 * The Shaded Depth Buffer is stored in the shadedBuffer_ variable
 * Uses all available Threads for calculation
 * @param[in] inputDepthMap Pointer to the Depth Map to Calulate the Shaded Buffer on
 * @param[in] dims The Dimensions of the Image
 * @param[in] s The Step Size for the Illumination Calculation
 * @param[out] shadedBuffer The Shaded Depth Buffer
 * @return ReturnCode for Error handling.
 */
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
 * Grown to the Rendering Pipeline as all extra drawings make sense in this step.
 * Also draws Cutting Plane, Landmarks and all the Axis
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
    // Draw Landmarks:
    // Check is very expensive
    // Create small loops to minimize the amount of checks
    // Code is ~10x slower if checks are inside the main loop
    drawMarkedPoints(image);
    // Draw Femoral Head Axis and Condyle Axis
    drawFemoralHeadCenterAndCondyleAxis(image);

    drawCuttingPlane(image);
    return image;
}


/**
* @details
* Region Growing Algorithm to Segment the Bone in 3D based on a Seed on the Bone. A Hollow Sparse Representation is saved and a Representation in Full Raw CT Image Dimensions is saved
* @param[in] seed The Seed for the Region Growing Algorithm
* @retunr ReturnCode for Error Handling
*/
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

/**
 *@details
 * Not 100% Working Region Growing Algorithm with an even Sparser Representation of the isolated Bone. Leads to artifacts, but working with this data is super fast -> Maybe use in motion
 * @param seed The Seed for the Region Growing Algorithm
 * @return ReturnCode for Error Handling
 */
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

/**
 *@details
 * Deprecated Function to Rotate the Sparse Isolated Region. Not used in the final implementation
 * @param angleX The Angle to rotate around the X-Axis
 * @param angleY The Angle to rotate arounf the Y-Axis
 * @return
 */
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

/**
* @details Function for the Visual Rotation of the Sparse Isolated Region and create the DepthBuffer -> Is more optmizied than rotate, as Rotation and DepthMap calcluation can be combined.
* @param[in] sparseInputData The Sparse Input Data to rotate
* @param[in] dims The Image Dimensions
* @param[in] angleX The Angle to rotate around the X-Axis
* @param[in] angleY The Angle to rotate around the Y-Axis
* @param[out] depthBuffer The DepthBuffer to write the DepthMap to
*/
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
 *@details Function to Sort the Sparse Isolated Region. First by Z, then by X and then by Y. Can be used for a faster Access of the List
 * @return ReturnCode for Error Handling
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

/**
* @details Function to Calculate the DepthMap from the Sparse Input Data. The DepthMap is calculated by looking at each Voxel and checking if in that x and y position there already is one with a smaller z.
* The Bone in the examples lead to around 80000-90000 lookups compared to 512*512 (262144) calculation of the Depth.
* @param[in] sparseInputData The Sparse Input Data to calculate the DepthMap from
* @param[in] dims The Image Dimensions
* @param[out] depthBuffer The DepthBuffer to write the DepthMap to
*/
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

/**
 * @Details Adds Landmark to the Container and Rotates it back, if necessary
 * Also: Checks if the Landmarks is in the Image Bounds of the original coordinates
 * If Not: Returns Error, else: Adds Landmark to the Container
 * @param[in] landmark A Tuple of the Landmarks Coordinates and the landmark number for secure color coding
 * @param[in] is3D Bool if the Landmark Coordinates are from the 3D View: If yes -> Rotate the back to original coordinates
 * @return ReturnCode for Error Handling
 */
ReturnCode CTDataset::addLandmark(const std::tuple<Eigen::Vector3i, int> &landmark, bool is3D) {
    if (landmarks_.size()<3) {
        Eigen::Vector3i coords = std::get<0>(landmark);
        if (is3D) {
            // Rotate the Landmark back to the original coordinates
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

/**
* @details Function to clear the List of Landmarks
* @return ReturnCode for Error Handling
*/
ReturnCode CTDataset::clearLandmarks() {
    landmarks_.clear();
    return ReturnCode::OK;
}

/** @details
 * Sets the Femoral Head Center to the given Coordinates
 * Also sets the bool "isFemoralHeadCenterDefined_" to true
 * @param x x-Coordinate of the Femoral Head Center
 * @param y y-Coordinate of the Femoral Head Center
 */
void CTDataset::setFemoralHeadCenter(int x, int y) {
    // As Landmarks are all in the same plane, and we work in 2D, we can use the z-Coordinate of the first Landmark
    const int plane = std::get<0>(landmarks_.front()).z();
    const Eigen::Vector3d center(static_cast<double>(width_)/2.0,static_cast<double>(height_)/2.0,static_cast<double>(depth_)/2.0);
    isFemoralHeadCenterDefined_ = true;
    femoralHeadCenter_ = (rotationMatrix_.transpose()*(Eigen::Vector3d(x, y, plane)-center)+center).unaryExpr([](const double x) { return std::round(x); }).cast<int>();
}

/**
 * @details
 * Calculates the Condyle Axis and Femoral Head Center to Condyle Axis based on the Landmarks and Femoral Head Center.
 * To get the direction of the condyle Axis call : condyleAxis_.normalized()
 */
void CTDataset::calcPlanningAxis() {
    if(isFemoralHeadCenterDefined_) {
        Eigen::Vector2d condyleMedial = index_To_LM_Map_.value(0)->head<2>().cast<double>();
        Eigen::Vector2d condyleLateral = index_To_LM_Map_.value(1)->head<2>().cast<double>();
        Eigen::Vector2d femoralHead = femoralHeadCenter_.head<2>().cast<double>();
        condyleAxis_ = (condyleMedial - condyleLateral);
        femoralHeadToCondyleMid_ = (femoralHead - (condyleMedial + condyleLateral)/2.0);
    }
}

/**
 * @details
 * Calculate the Rotation so the Geometry is front facing and P1.y() == P2.y() and P1.z() == P2.z() == P3.z().
 * This is done finding which landmark relates to which description.
 * Then rotations around the Posterior Medial Condyle are done and the whole Object is moved more to the center, so it is never out of Bounds after Rotation
 * The Sparse Isolated Region will be overwritten with new values to not combine rotations around different Centers in one Matrix
 * @param[in] redLMIndex The Index from the UI to determine which Landmark the Red one is
 * @param[in] greenLMIndex The Index from the UI to determine which Landmark the Green one is
 * @param[in] blueLMIndex The Index from the UI to determine which Landmark the Blue one is
 * @return ReturnCode for Error Handling
 */
ReturnCode CTDataset::calcPlaningCoordinates(const int redLMIndex, const int greenLMIndex, const int blueLMIndex) {
    // Referenzkoordinaten stimmen -> Now: Do it fast!
    QList<std::tuple<Eigen::Vector3i, int> >::iterator it = landmarks_.begin();
    // Landmark coordinatess in CT Koordinaten.
    index_To_LM_Map_[redLMIndex] = &std::get<0>(*it);
    index_To_LM_Map_[greenLMIndex] = &std::get<0>(*++it);
    index_To_LM_Map_[blueLMIndex] = &std::get<0>(*++it);
    //Durch Mapping gilt immer:
    // Index: 0 is Posterior Medial Condyle
    // Index: 1 is Posterior Lateral Condyle
    // Index: 2 is Trochanter Minor
    // Posterior Medial Condyle als Center Definieren / Festhalten
    const Eigen::Vector3i* center = index_To_LM_Map_.value(0);
    const Eigen::Vector3d p3End(static_cast<double>(width_)/2.0,static_cast<double>(height_)/4.0,static_cast<double>(depth_)/2.0);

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

    //Apply the final rotation and translation to the Sparse Isolated Region
#pragma omp parallel for
    for (int i=0; i<sparseIsolatedRegion_.size(); i++) {
        sparseIsolatedRegion_[i] = (rotation_matrix*(sparseIsolatedRegion_[i].cast<double>()-center->cast<double>())+center->cast<double>()).unaryExpr([](const double x) { return std::round(x); }).cast<int>();
        sparseIsolatedRegion_[i] = sparseIsolatedRegion_[i]-diffTranslation;
        if (sparseIsolatedRegion_[i](0) >= 0 && sparseIsolatedRegion_[i](0)<width_ && sparseIsolatedRegion_[i](1)>=0 && sparseIsolatedRegion_[i](1)<height_ && sparseIsolatedRegion_[i](2)>=0 && sparseIsolatedRegion_[i](2)<depth_ && sparseIsolatedRegion_[i](2) < depthMap_[sparseIsolatedRegion_[i](1)*width_ + sparseIsolatedRegion_[i](0)]) {
            depthMap_[sparseIsolatedRegion_[i](1)*width_ + sparseIsolatedRegion_[i](0)] = sparseIsolatedRegion_[i](2);
        }
    }

    // Super naive solution to apply rotation and translation to Landmarks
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
    translationToCT_ = diffTranslation;
    rotation_to_origin_ = rotation_matrix.transpose();
    // Set RotationMatrix to Identity as the Sparse Region Data is overwritten
    rotationMatrix_.setIdentity();
    return ReturnCode::OK;
}

/**
 * @details Calculates the Angle from the Femoral Head Center to the Rotation Axis and then corrects the Angle back, as the Rotation axis is a bit too far
 * @return The Angle in Radians, which the Femoral Center is displaced from being perpendicular to the Condyle Axis
 */
double CTDataset::calculateFemoralHeadDisplacementAngle() {
    Eigen::Vector3d condyleMid = (index_To_LM_Map_.value(0)->cast<double>() + index_To_LM_Map_.value(1)->cast<double>())/2.0;
    Eigen::Vector3d rotationCenter = std::get<0>(cuttingPlanePoints_.front()).cast<double>();
    Eigen::Vector3d diff = femoralHeadCenter_.cast<double>() - rotationCenter;
    double initAngle = std::atan2(diff.y(), diff.x());
    // Drehung geht noch zu weit. -> Drehung vorher abbrechen;
    double targetX = condyleMid.x() - rotationCenter.x(); // Relative to Rotation Center
    double targetAngle = std::acos(targetX / diff.norm());
    double rotationAngle = targetAngle - initAngle;
    originalAngle_FemoralHeadToCondyleMid_ = rotationAngle; // Aus irgendeinem Grund muss rotationAngle für die Berechnung der Matrix angegeben werden
    Eigen::Matrix3d rotation_matrix = Eigen::Matrix3d::Identity();
    rotation_matrix = Eigen::AngleAxisd(originalAngle_FemoralHeadToCondyleMid_, Eigen::Vector3d::UnitZ())*rotation_matrix;
    correctedFemoralHeadCenter_ = (rotation_matrix*(femoralHeadCenter_.cast<double>()-rotationCenter)+rotationCenter).unaryExpr([](const double x) { return std::round(x); }).cast<int>();
    //originalAngle_FemoralHeadToCondyleMid_ = abs(std::acos(v1.dot(v2) / (v1.norm() * v2.norm()))-M_PI_2); // To Deg: ...*180/M_PI
    angle_FemoralHeadToCondyleMid_ = originalAngle_FemoralHeadToCondyleMid_;
    return originalAngle_FemoralHeadToCondyleMid_;
}

/**
 * @Details Adds Cutting Plane Point to the Container, Get the z Coordinate from Landmarks (We Work in a 2D Plane after Rotation to Reference Coordinates)
*  * Also: Checks if the Cutting Plane Point is in the Image Bounds of the original coordinates
 * If Not: Returns Error, else: Adds Cutting Plane Point to the Container
 * @param[in] x x-Coordinate of the Cutting Plane Point
 * @param[in] y y-Coordinate of the Cutting Plane Point
 * @return ReturnCode for Error Handling
 */
ReturnCode CTDataset::addCuttingPlanePoints(int x, int y) {
    if (cuttingPlanePoints_.size()<2) {
        Eigen::Vector3i coords(x, y, std::get<0>(landmarks_.front()).z());
        // set Rotation Center to Image Center (Only for visual rotation)
        const Eigen::Vector3d center(static_cast<double>(width_)/2.0,static_cast<double>(height_)/2.0,static_cast<double>(depth_)/2.0);
        coords = (rotationMatrix_.transpose()*(coords.cast<double>()-center)+center).unaryExpr([](const double x) { return std::round(x); }).cast<int>();
        if (coords.x() < 0 || coords.x() >= width_ || coords.y() < 0 || coords.y() >= height_ || coords.z() < 0 || coords.z() >= depth_) {
            return ReturnCode::LANDMARK_OUT_OF_BOUNDS; // Just re-use Error. I guess these points are just landmarks anyway
        } else {
            cuttingPlanePoints_.append(std::make_tuple(coords, cuttingPlanePoints_.size()+3));
            if (cuttingPlanePoints_.size() == 2) {
                isCuttingPlaneDefined_ = true;
                return ReturnCode::LAST_POINT_SELECTED;
            } else {
                return ReturnCode::OK;
            }
        }
    } else {
        return ReturnCode::TOO_MANY_LANDMARKS;
    }
}


// TODO FIX: Only correct for small angle!!
/**
 * Function to rotate the Femoral Head Center to be perpendicular to the Condyle Axis
 * @return The Angle in Radians
 */
double CTDataset::correctAngle() {
    Eigen::Vector3d condyleMid = (index_To_LM_Map_.value(0)->cast<double>() + index_To_LM_Map_.value(1)->cast<double>())/2.0;
    Eigen::Vector3d rotationCenter = std::get<0>(cuttingPlanePoints_.front()).cast<double>();
    Eigen::Vector3d diff = femoralHeadCenter_.cast<double>() - rotationCenter;
    double initAngle = std::atan2(diff.y(), diff.x());
    // Drehung geht noch zu weit. -> Drehung vorher abbrechen;
    double targetX = condyleMid.x()-rotationCenter.x(); // Relative to Rotation Center
    double targetAngle = std::acos(targetX / diff.norm());
    double rotationAngle = targetAngle - initAngle;
    originalAngle_FemoralHeadToCondyleMid_ = -rotationAngle;
    Eigen::Matrix3d rotation_matrix = Eigen::Matrix3d::Identity();
    rotation_matrix = Eigen::AngleAxisd(originalAngle_FemoralHeadToCondyleMid_/180.*M_PI, Eigen::Vector3d::UnitZ())*rotation_matrix;
    correctedFemoralHeadCenter_ = (rotation_matrix*(femoralHeadCenter_.cast<double>()-rotationCenter)+rotationCenter).unaryExpr([](const double x) { return std::round(x); }).cast<int>();
    correctedCuttingPlanePoint_ = (rotation_matrix*(std::get<0>(cuttingPlanePoints_.back()).cast<double>()-rotationCenter)+rotationCenter).unaryExpr([](const double x) { return std::round(x); }).cast<int>();
    qDebug() << femoralHeadCenter_.x() << femoralHeadCenter_.y() << femoralHeadCenter_.z();
    qDebug() << correctedFemoralHeadCenter_.x() << correctedFemoralHeadCenter_.y() << correctedFemoralHeadCenter_.z();
    qDebug() << condyleMid.x() << condyleMid.y() << condyleMid.z();
    isAngleCorrected_ = true;
    return originalAngle_FemoralHeadToCondyleMid_;
}
/**
* @details Splits the Sparse Isolated Region in 2 Regions based on the Cutting Plane. This is done in parallel.
* @return ReturnCode for Error Handling
*/
ReturnCode CTDataset::splitIsolatedRegion() {
    Eigen::Vector3i rotationCenter = std::get<0>(cuttingPlanePoints_.front());
    Eigen::Vector3i cuttingPlaneP2 = std::get<0>(cuttingPlanePoints_.back());
    // y = mx + b
    const double m = (cuttingPlaneP2.y() -rotationCenter.y())/ (cuttingPlaneP2.x() - rotationCenter.x());
    const double b = rotationCenter.y() - m * rotationCenter.x();
#pragma omp parallel for shared(m, b)
    for (int i=0;i<sparseIsolatedRegion_.size();i++) {
        Eigen::Vector3i point = sparseIsolatedRegion_[i];
        if (point.y()<m*point.x()+b) {
#pragma omp critical // Synchronize the access to the vector
            rotatableIsolatedRegion_.emplace_back(point);
        } else {
#pragma omp critical // Syncronize the access to the vector
            solidIsolatedRegion_.emplace_back(point);
        }
    }
    return ReturnCode::OK;
}

/** @details
 * Function to Draw the Landsmarks and Cutting Plane Points. Does not use QPainter Ellipse as this Code is from the first lectures
* @param[out] image The QImage to draw the Landmarks and Cutting Plane Points on
*/
ReturnCode CTDataset::drawMarkedPoints(QImage &image) const {
    if(!landmarks_.isEmpty()) {
        // Define vars before Loop
        int index = 0;
        const Eigen::Vector3d center(static_cast<double>(width_)/2.0,static_cast<double>(height_)/2.0,static_cast<double>(depth_)/2.0);
        Eigen::Vector3i coords;
        uchar* bits;
        // List are small enough so it is okay to just copy the elements and not work with references.
        // Concatenate Landmarks and cuttingPlanePoints -> Both are just points to display.
        QList <std::tuple<Eigen::Vector3i, int>> markedPoints;
        markedPoints.append(landmarks_);
        markedPoints.append(cuttingPlanePoints_);
        // Do not parallelize the landmark drawing. For loops are very efficient. Overhead from Thread Creation makes loop slower.
        for (std::tuple point : markedPoints) {
            coords = std::get<0>(point);
            coords = (rotationMatrix_*(coords.cast<double>()-center)+center).unaryExpr([](const double x) { return std::round(x); }).cast<int>();
            int color = std::get<1>(point); //simple int vars can be defined within loop. Annahme: Compiler is smart enough to optimize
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
    return ReturnCode::OK;
}

/**
 * @details Function to draw the cutting plane from the CuttingPlanePoints and to draw the rotated Cutting Plane
 * @param[out] image The QImage to draw the Cutting Plane on
 * @return ReturnCode for Error Handling
 */
ReturnCode CTDataset::drawCuttingPlane(QImage &image) const {
    if (isCuttingPlaneDefined_ && !isRotated_) {
        QPainter painter(&image);
        Eigen::Vector3i rotationPoint = std::get<0>(cuttingPlanePoints_.front());
        Eigen::Vector3i cuttingPlaneP2 = std::get<0>(cuttingPlanePoints_.back());
        // Set a dashed pen style
        QPen dottedPen(Qt::green);
        dottedPen.setWidth(1);
        dottedPen.setStyle(Qt::DashLine);
        painter.setPen(dottedPen);
        // Draw the Cutting Plane
        painter.drawLine(QLineF(rotationPoint.x(), rotationPoint.y(), cuttingPlaneP2.x(), cuttingPlaneP2.y()));
        // Draw the corrected Cutting Plane
        if (isAngleCorrected_) {
            painter.drawLine(QLineF(rotationPoint.x(), rotationPoint.y(), correctedCuttingPlanePoint_.x(), correctedCuttingPlanePoint_.y()));
        }
    }
    return ReturnCode::OK;
}

/**
 * @details Function to draw the Femoral Head Center and the Condyle Axis on the Image
 * @param[out] image The QImage the Axis are drawn on
 * @return ReturnCode for Error Handling
 */
ReturnCode CTDataset::drawFemoralHeadCenterAndCondyleAxis(QImage &image) const {
    if (isFemoralHeadCenterDefined_ && !isRotated_) {
        QPainter painter(&image);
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
        if (isAngleCorrected_) {
            dashedPen.setColor(Qt::green);
            painter.setPen(dashedPen);
            painter.drawLine(QLineF(correctedFemoralHeadCenter_.x(), correctedFemoralHeadCenter_.y(), middlePoint.x(), middlePoint.y()));
        }
    }
    return ReturnCode::OK;
}

/**
 * @details
 * Rotates the rotatable split Region of the segmented Bone and creates a DepthMap. For the Solid Part of the Bone Only creates depthMap
 *
 * @param[in] rotatableSparseRegion Sparse Representation of the rotatable Region
 * @param[in] solidSparseRegion Sparse Representation of the Non Rotatable Region
 * @param[in] rotCenter The Center to rotate around
 * @param[in] dims The image Dimensions
 * @param[in] angle The Angle to rotate
 * @param[out] depthBuffer The DepthBuffer to write the finished, rotated DepthMap to
 * @return RetunrCode for Error Handling
 */
ReturnCode CTDataset::rotateSplitRegionAndCreateDepthMap(std::vector<Eigen::Vector3i> &rotatableSparseRegion, std::vector<Eigen::Vector3i> &solidSparseRegion, const Eigen::Vector3d &rotCenter, const CTImageDims &dims, double angle, short* depthBuffer) {
    Eigen::Matrix3d rotMat = Eigen::Matrix3d::Identity();
    rotMat = Eigen::AngleAxisd(angle/180.0*M_PI, Eigen::Vector3d::UnitZ())*rotMat;
    std::fill(depthBuffer, depthBuffer+dims.height*dims.width, dims.depth-1);
#pragma omp parallel for shared(rotMat)
    for (int i=0; i<rotatableSparseRegion.size();i++){
        Eigen::Vector3i point = rotatableSparseRegion[i];
        point = (rotMat*(point.cast<double>()-rotCenter)+rotCenter).unaryExpr([](const double x) { return std::round(x); }).cast<int>();
        if (point(0)>=0 && point(0)<dims.width && point(1)>=0 && point(1)<dims.height && point(2)>=0 && point(2)<dims.depth && point(2) < depthBuffer[point(1)*dims.width + point(0)]) {
            depthBuffer[point(1)*dims.width + point(0)] = point(2);
        }
    }
#pragma omp parallel for shared(rotMat)
    for (int i=0; i<solidSparseRegion.size();i++){
        Eigen::Vector3i point = solidSparseRegion[i];
        if (point(0)>=0 && point(0)<dims.width && point(1)>=0 && point(1)<dims.height && point(2)>=0 && point(2)<dims.depth && point(2) < depthBuffer[point(1)*dims.width + point(0)]) {
            depthBuffer[point(1)*dims.width + point(0)] = point(2);
        }
    }
    return ReturnCode::OK;
}

//////////////////////////////////////////////////////////////////////////////
/// Abstand vom Punkt zur Ebene bestimmen
/// Übergeben werden:
///	von der Ebene der Normalenvektor und ein Punkt
///	und der Punkt dessen Abstand zur Ebene bestimmt werden soll.
/// \param		vPlaneNorm ist der Normalenvektor der Ebene, vPlanePoint ist ein Punkt auf der Ebene
///				vPoint ist der Punkt
///	\return		Abstand des Punktes zur Ebene
///////////////////////////////////////////////////////////////////////////////
double CTDataset::DistancePointToPlane(const Eigen::Vector3d &vPlaneNorm, const Eigen::Vector3d &vPlanePoint, const Eigen::Vector3d &vPoint)
{
    // lege eine Gerade durch den Punkt und suche den Durchstoßungspunkt
    Eigen::Vector3d vHelpPoint = CTDataset::Intersection(vPlaneNorm.normalized(), vPlanePoint, vPlaneNorm.normalized(), vPoint);

    // bilde Differenz von vHelpPoint und vPoint
    Eigen::Vector3d vDiff = vHelpPoint - vPoint;

    // bilde den Betrag und damit die Entfernung
    double d = vDiff.norm();
    if (vDiff.dot(vPlaneNorm) < 0)
        return -d;
    else
        return d;
}

//////////////////////////////////////////////////////////////////////////////
/// Schnittpunkt von Ebene und Gerade bestimmen
/// Übergeben werden:
///	von der Ebene der normierte Normalenvektor (Normaleneinheitsvektor) und ein Punkt
///	und von der Geraden der normierte Richtungsvektor und ein Punkt
/// \param		vPlaneNorm ist der Normalenvektor der Ebene, vPlanePoint ist ein Punkt auf der Ebene
///				vLineDirection ist der Richtungsvektor der Geraden, vLinePoint ist ein Punkt auf der Geraden
///	\return		Schnittpunkt der Ebene mit der Geraden
///////////////////////////////////////////////////////////////////////////////
Eigen::Vector3d CTDataset::Intersection(const Eigen::Vector3d &vPlaneNorm, const Eigen::Vector3d &vPlanePoint, const Eigen::Vector3d &vLineDirection, const Eigen::Vector3d &vLinePoint)
{
    Eigen::Vector3d vIntersection;
    // Ebenengleichung in Hessescher-Normalenform
    //		(vIntersection - vPlanePoint) * vPlaneNorm = 0
    //
    // Geradengleichung
    //		vIntersection = vLinePoint + dLambda * vLineDirection

    // gucken, dass Line nicht parallel zu Ebene liegt
    // Skalarprodukt zweier Vektoren ist Null, wenn die beiden Vektoren senkrecht aufeinander stehen,
    // d.h. wenn Normalenvektor der Ebene und Richtungsvektor der Geraden senkrecht sind, d.h. wenn
    // Ebene und Gerade parallel sind
    if (vPlaneNorm.dot(vLineDirection) != 0)
    {
        // dLambda erhält man durch Einsetzen der Geradengleichung in die Ebenengleichung
        double dLambda = (vPlanePoint.dot(vPlaneNorm) - vLinePoint.dot(vPlaneNorm)) / (vLineDirection.dot(vPlaneNorm));
        vIntersection = (vLinePoint + dLambda * vLineDirection);
        return vIntersection;
    }
    else
    {
        // throw error (hier vereinfacht)
        qDebug() << "ERROR Intersection: Gerade liegt in der Ebene !!! Unendlich viele Schnittpunkte";
        return Eigen::Vector3d(999,999,999);
    }
}

/**
 * @details Saves all the necessary Information, which are needed to recreate the Planning to a File.
 * @param filename The Filename, containing the whole Path, to save the Planning to
 * @return ReturnCode for Error Handling
 */
ReturnCode CTDataset::savePlanning(QString &filename) {
    if (filename != "") {
        QFile file(QFileInfo(filename).absoluteFilePath());
        if (!file.open(QIODevice::WriteOnly)){
            return ReturnCode::COULD_NOT_OPEN_FILE; //Aborted
        }
        //All ok - save data
        QTextStream out(&file);
        Eigen::Vector3i lm1 = *index_To_LM_Map_.value(0) + translationToCT_;
        Eigen::Vector3i lm2 = *index_To_LM_Map_.value(1) + translationToCT_;
        Eigen::Vector3i lm3 = *index_To_LM_Map_.value(2) + translationToCT_;

        lm2 = (rotation_to_origin_*(lm2.cast<double>()-lm1.cast<double>())+lm1.cast<double>()).unaryExpr([](const double x) { return std::round(x); }).cast<int>();
        lm3 = (rotation_to_origin_*(lm3.cast<double>()-lm1.cast<double>())+lm1.cast<double>()).unaryExpr([](const double x) { return std::round(x); }).cast<int>();
        out << "Landmarken in Ursprungskoordinaten:" << Qt::endl;
        out << "Posterior Medial Condyle: " << lm1.x() << " " << lm1.y() << " " << lm1.z() << Qt::endl;
        out << "Posterior Lateral Condyle: " << lm2.x() << " " << lm2.y() << " " << lm2.z() << Qt::endl;
        out <<"Trochanter Minor: " << lm3.x() << " " << lm3.y() << " " << lm3.z() << Qt::endl;

        out << "Landmarken in Referenz Koordinaten:" << Qt::endl;
        out << "Posterior Medial Condyle: " << index_To_LM_Map_.value(0)->x() << " " << index_To_LM_Map_.value(0)->y() << " " << index_To_LM_Map_.value(0)->z() << Qt::endl;
        out << "Posterior Lateral Condyle: " << index_To_LM_Map_.value(1)->x() << " " << index_To_LM_Map_.value(1)->y() << " " << index_To_LM_Map_.value(1)->z() << Qt::endl;
        out << "Trochanter Minor: " << index_To_LM_Map_.value(2)->x() << " " << index_To_LM_Map_.value(2)->y() << " " << index_To_LM_Map_.value(2)->z() << Qt::endl;

        out << "-----Koordinaten im Ursprungskoordinatensystem-----" << Qt::endl;


        out << "-----Koordinaten im Referenz Koordinatensystem-----" << Qt::endl;
        out << "Femurkopfzentrum vor Korrektur: " << femoralHeadCenter_.x() << " " << femoralHeadCenter_.y() << " " << femoralHeadCenter_.z() << Qt::endl;
        out << "Femurkopfzentrum nach Korrektur: " << correctedFemoralHeadCenter_.x() << " " << correctedFemoralHeadCenter_.y() << " " << correctedFemoralHeadCenter_.z() << Qt::endl;
        out << "Korrekturwinkel: " << angle_FemoralHeadToCondyleMid_ << Qt::endl;
        out << "Schnittebene: " << Qt::endl;
        out << "Rotationspunkt: " << std::get<0>(cuttingPlanePoints_.front()).x() << " " << std::get<0>(cuttingPlanePoints_.front()).y() << " " << std::get<0>(cuttingPlanePoints_.front()).z() << Qt::endl;
        out << "Schnittebene Punkt 2: " << std::get<0>(cuttingPlanePoints_.back()).x() << " " << std::get<0>(cuttingPlanePoints_.back()).y() << " " << std::get<0>(cuttingPlanePoints_.back()).z() << Qt::endl;


        file.close();
    }
    return ReturnCode::OK;
}

/**
 * @details Clears all variables which are not needed when jumping back to an older State
 * @param state SoftwareState describing where we are in the Workflow right now
 * @return ReturnCode for Error Handling
 */
ReturnCode CTDataset::setState(SoftwareState state) {
    switch(state) {
        case SoftwareState::INIT:
            // Cannot come back to init.
            return ReturnCode::OK;
        case SoftwareState::IMAGE_LOADED:
            return ReturnCode::OK;
        case SoftwareState::RENDERED3D:
            rotationMatrix_.setIdentity();
            rotation_to_origin_.setIdentity();
            correctedPointsRotation_.setIdentity();
            translationToCT_.setIdentity();
            femoralHeadCenter_.setIdentity();
            correctedFemoralHeadCenter_.setIdentity();
            correctedCuttingPlanePoint_.setIdentity();
            isFemoralHeadCenterDefined_ = false;
            isRotated_ = false;
            isCuttingPlaneDefined_ = false;
            isAngleCorrected_ = false;
            index_To_LM_Map_.clear();
            condyleAxis_.setIdentity();
            femoralHeadToCondyleMid_.setIdentity();
            originalAngle_FemoralHeadToCondyleMid_ = 0.0;
            angle_FemoralHeadToCondyleMid_ = 0.0;
            cuttingPlanePoints_.clear();
            landmarks_.clear();
            std::fill(isolatedRegion_, isolatedRegion_ + size_, 0);
            sparseHollowRegion_.clear();
            rotatedSparseIsolatedRegion_.clear();
            sparseIsolatedRegion_.clear();
            return ReturnCode::OK;
        case SoftwareState::REGION_GROWN:
            rotationMatrix_.setIdentity();
            rotation_to_origin_.setIdentity();
            correctedPointsRotation_.setIdentity();
            translationToCT_.setIdentity();
            femoralHeadCenter_.setIdentity();
            correctedFemoralHeadCenter_.setIdentity();
            correctedCuttingPlanePoint_.setIdentity();
            isFemoralHeadCenterDefined_ = false;
            isRotated_ = false;
            isCuttingPlaneDefined_ = false;
            isAngleCorrected_ = false;
            index_To_LM_Map_.clear();
            condyleAxis_.setIdentity();
            femoralHeadToCondyleMid_.setIdentity();
            originalAngle_FemoralHeadToCondyleMid_ = 0.0;
            angle_FemoralHeadToCondyleMid_ = 0.0;
            cuttingPlanePoints_.clear();
            landmarks_.clear();
            return ReturnCode::OK;
        case SoftwareState::COORDINATE_SYSTEM_DEFINED:
            correctedPointsRotation_.setIdentity();
            femoralHeadCenter_.setIdentity();
            correctedFemoralHeadCenter_.setIdentity();
            correctedCuttingPlanePoint_.setIdentity();
            isFemoralHeadCenterDefined_ = false;
            isCuttingPlaneDefined_ = false;
            isAngleCorrected_ = false;
            cuttingPlanePoints_.clear();
            isRotated_ = false;
            return ReturnCode::OK;
        case SoftwareState::CUTTING_PLANE_DEFINED:
            correctedPointsRotation_.setIdentity();
            correctedFemoralHeadCenter_.setIdentity();
            correctedCuttingPlanePoint_.setIdentity();
            isAngleCorrected_ = false;
            return ReturnCode::OK;
        case SoftwareState::PLANNING_FINISHED:
            return ReturnCode::OK;
        case SoftwareState::RESET_ROTATION:
            rotationMatrix_.setIdentity();
            isRotated_ = false;
            const Eigen::Vector3d center(static_cast<double>(width_)/2.0,static_cast<double>(height_)/2.0,static_cast<double>(depth_)/2.0);
            int sparseRegionSize = sparseIsolatedRegion_.size();
            std::fill(depthMap_, depthMap_+height_*width_, depth_-1);
            #pragma omp parallel for
            for (int i=0; i<sparseRegionSize;i++){
                Eigen::Vector3i point = sparseIsolatedRegion_[i];
                point = (rotationMatrix_*(point.cast<double>()-center)+center).unaryExpr([](const double x) { return std::round(x); }).cast<int>();
                if (point(0)>=0 && point(0)<width_ && point(1)>=0 && point(1)<height_ && point(2)>=0 && point(2)<depth_ && point(2) < depthMap_[point(1)*width_ + point(0)]) {
                    depthMap_[point(1)*width_ + point(0)] = point(2);
                }
            }
        return ReturnCode::OK;
    }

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
        regionGrowingThreshold_ = other.regionGrowingThreshold_;
        originalAngle_FemoralHeadToCondyleMid_ = other.originalAngle_FemoralHeadToCondyleMid_;
        angle_FemoralHeadToCondyleMid_ = other.angle_FemoralHeadToCondyleMid_;
        isFemoralHeadCenterDefined_ = other.isFemoralHeadCenterDefined_;
        isRotated_ = other.isRotated_;
        isCuttingPlaneDefined_ = other.isCuttingPlaneDefined_;
        isAngleCorrected_ = other.isAngleCorrected_;
        // Copy all Eigen Objects
        rotationMatrix_ = other.rotationMatrix_;
        correctedPointsRotation_ = other.correctedPointsRotation_;
        rotation_to_origin_ = other.rotation_to_origin_;
        translationToCT_ = other.translationToCT_;
        femoralHeadCenter_ = other.femoralHeadCenter_;
        correctedFemoralHeadCenter_ = other.correctedFemoralHeadCenter_;
        correctedCuttingPlanePoint_ = other.correctedCuttingPlanePoint_;
        condyleAxis_ = other.condyleAxis_;
        femoralHeadToCondyleMid_ = other.femoralHeadToCondyleMid_;
        // Copy QColors
        std::copy(other.baseColors, other.baseColors + 6, baseColors);
        std::copy(other.hiddenColors, other.hiddenColors + 6, hiddenColors);
        // Copy Map
        for (Eigen::Vector3i* ptr : index_To_LM_Map_) {
            delete ptr; // Delete old pointers
        }
        index_To_LM_Map_.clear();
        for (auto it = other.index_To_LM_Map_.begin(); it != other.index_To_LM_Map_.end(); ++it)
        {
            index_To_LM_Map_.insert(it.key(), new Eigen::Vector3i(*it.value())); // Deep Copy
        }
        // Copy Lists & Vectors
        landmarks_ = other.landmarks_;
        cuttingPlanePoints_ = other.cuttingPlanePoints_;
        sparseHollowRegion_ = other.sparseHollowRegion_;
        rotatedSparseIsolatedRegion_ = other.rotatedSparseIsolatedRegion_;
        sparseIsolatedRegion_ = other.sparseIsolatedRegion_;
        rotatableIsolatedRegion_ = other.rotatableIsolatedRegion_;
        solidIsolatedRegion_ = other.solidIsolatedRegion_;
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
