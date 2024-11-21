# SWEIDMT SS24 Christian Berwanger
C++ Projekt für den Kurs SWEIDMT für das SS24
## Aufgabe 1
### Compile and Run
Get sure that the requirements are installed and accessible in your system. The following requirements are needed to build the project:

    - Qt6.8+
    - cmake3.28+
    - C++ Compiler with C++23 OpenMP Support (Tested on GCC 14.2.1)
    
Follow these commands to clone the repository and build the project:

    git clone https://git.rwth-aachen.de/christian.berwanger/sweidmt_ss2024_christian_berwanger.git OpenCTViz
    cd OpenCTViz
    mkdir build
    cd build
    time cmake ..
    time make

To run the application, execute the following command in the build directory:

    ./OpenCTViz

### Functionality
* Load a 3D CT-Scan from a file (Arbitrary sizes supported, however 512,512,130 is hardcoded for the task)
* Display a 2D View of the CT Scan in the XY Plane. One can move through the Z-Axis/Layers with a slider.
* Adjust the Windowing of the CT-Scan in the 2D View with two Sliders (Center and Width). The Image is updated in Real-Time.
* Segment the CT-Scan with a threshold value. The segmented area is displayed in the 2D View. The Image is updated in Real-Time.
* Display an illuminated rendered 3D View of the CT-Scan from the z-Direction based on a Threshold Value. The 3D-View can be updated in Real-Time. (Tested on Release Build on an AMD Ryzen 7 PRO 7840U laptop CPU on Linux. The experience can differ vastly on other machines)
* Landmarks can be set either on the 3D view or on the 2D view. The Landmarks are Color Coded to recognise them easily.
* Landmark visibility is indicated by the color.
* The data handling is done by an outsourced CTDataset Library, which can be found in [lib/CTDataLib](/lib/CTDataLib).
* Unit Tests for the applyWindowing Function are created in QtTest and can found in the [tests/CTDataLib_QUnit_TEST](/tests/CTDataLib_QUnit_TEST) Project
* A Doxygen Documentation of the CTDataset Library can be found in the [doc](/doc/html) folder.
* UI is completely resizable. The images scale accordingly.

## Getting Started
A simple example how to use the Application is shown below.
After starting the application the Mainwindow appears, where the 12Bit 3D Image Data can be loaded in
![image info](./images/homescreen.png)
After loading the Image the 2D view is displayed. To move through the Layers use the Layer slider next to the image

![image info](./images/2dview.png)

### Image Manipulation
The Windowing can be Adjusted in the Windowing Group. 
To activate the threshold based segmentation activate the checkbox and adjust the threshold value. The segmented area is displayed in the 2D View in magenta.

![image info](./images/segment2d.png)

### 3D View
To render the 3D image set the HU Threshold and click theRender 3D Button. The 3D View will be displayed on the left.

![image info](./images/3dview.png)

### Landmarks

To add a Landmark click anywhere on the image. If the Landmark is on the rendered Object, the Landmark appears in full color. If the Landmark is not on the Object it appears darkened.
On 2D view: If the Landmark is on the current Layer, the Landmark appears in full color. Else it appears darkened.

![image info](./images/landmarks.png)

Here: The red Landmark is on the Object, however it is not on the Layer 62. Thus: In the 3D view it appears in full color, while in the 2D view the Landmark is dark red.
The green Landmark however is on Layer 62, but it is within the object and does not lie on the surface of the object. Thus it appears in bright green on the 2D view and dark green on the 3D view.

