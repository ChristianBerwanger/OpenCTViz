# SWEIDMT SS24 Christian Berwanger
C++ Projekt für den Kurs SWEIDMT für das SS24
## Abgabe

## Zweckbestimmung
Die Planungssoftware dient der präoperativen Planung einer femoralen Umstellungsosteotomie. Das Ziel des Eingriffes ist das Ausrichten der anatomischen Achse entlang der mechanischen Achse. Die Software ermöglicht dabei die Ausrichtung des Femorkopfzentrums in eine bessere Position und die Planung des Keils.

## Beschreibung
Die Hauptfunktionalität der Software wird durch die Bibliothek [CTDataset](/lib/CTDataLib) bereitgestellt. Die MainWindow Klasse übernimmt die Steuerung der Benutzeroberfläche und die Interaktion mit der Bibliothek.

### Funktionalität
*   Laden eines 3D-CT-Scans aus einer Datei (beliebige Bildgröße wird unterstützt, 512,512,130 ist jedoch für die Aufgabe hardcoded).
*   Die 3D-Ansicht kann mit der Maus gedreht werden.
*   Anzeige einer 2D-Ansicht des CT-Scans in der XY-Ebene. Man kann mit einem Schieberegler durch die Z-Achse/Schichten scrollen.
*   Anpassen der Fensterung des CT-Scans in der 2D-Ansicht mit zwei Schiebereglern (Center und Width). Das Bild wird in Echtzeit aktualisiert.
*   Segmentierung des CT-Scans mit einem Schwellenwert. Der segmentierte Bereich wird in der 2D-Ansicht angezeigt. Das Bild wird in Echtzeit aktualisiert.
*   Anzeige einer beleuchteten gerenderten 3D-Ansicht des CT-Scans aus der Z-Richtung basierend auf einem Schwellenwert. Die 3D-Ansicht kann in Echtzeit aktualisiert werden. (Getestet auf einem Release-Build auf einem AMD Ryzen 7 PRO 7840U Laptop-Prozessor unter Linux. Die Erfahrung kann auf anderen Maschinen stark abweichen).
*   Landmarken können entweder in der 3D-Ansicht oder in der 2D-Ansicht gesetzt werden. Die Landmarken sind farblich codiert, um sie leicht zu erkennen.
*   Die Sichtbarkeit der Landmarken wird durch die Farbe angezeigt. Volle Farbe: Landmarke ist Sichtbar und dunklere Landmarke: Lanmarke ist nicht sichbar/ in anderer Schicht.
*   Region-Growing zur Segmentierung des Knochens in 3D.
*   Die Korrektur kann mit einer Rotation um einen Punkt in der Schnittebene geplant werden.
*   Die Planung kann in einer .txt-Datei gespeichert werden.
*   Die Datenverarbeitung erfolgt durch eine ausgelagerte CTDataset-Bibliothek, die in [lib/CTDataLib](/lib/CTDataLib) zu finden ist.
*   Unit-Tests für die applyWindowing-Funktion wurden in QtTest erstellt und sind im Projekt [tests/CTDataLib_QUnit_TEST](/tests/CTDataLib_QUnit_TEST) zu finden.
*   Eine Doxygen-Dokumentation der CTDataset-Bibliothek ist im Ordner [doc](/doc/html) zu finden.
*   Die Benutzeroberfläche ist vollständig skalierbar. Die Bilder/QLabels skalieren entsprechend.

### Kompilieren und Ausführen
Vor dem Ausführen, gehen Sie sicher, dass die Voraussetzungen erfüllt sind:
* Qt6.8+
* cmake3.28+
* C++ Compiler mit C++23 & OpenMP Unterstützung (Getestet mit GCC 14.2.1/ Auf Windows müsste MinGW unterstützt werden)
    
Folgen Sie diesen Anweisungen, um die Software zu kompilieren

    git clone https://git.rwth-aachen.de/christian.berwanger/sweidmt_ss2024_christian_berwanger.git OpenCTViz
    cd OpenCTViz
    mkdir build
    cd build
    time cmake ..
    time make

Um die Anwendung auszuführen, führen Sie folgenden Befehl im Build Ordner aus:
    ./OpenCTViz

HINWEIS: Falls der Build nicht funktioniert, sollte die CMakeLists.txt Datei durch _CMakeLists.txt ausgetauscht werden. Aus irgendeinem Grund funktioniert mit unterschiedlichen CMake Versionen die Datei nicht.

## Bedienungsanleitung (Deutsch)
### Übersicht
[Start](#start)  
[2D Bild Manipulation](#2d-bild-manipulation)  
[3D Ansicht](#3d-ansicht)  
[Freistellen des Knochens/Rotation](#freistellen-des-knochensrotation)  
[Landmarken setzen](#landmarken-setzen)  
[Registrierung](#registrierung)  
[IST Winkel - Femurkopfzentrum](#ist-winkel---femurkopfzentrum)  
[Schnittebene](#schnittebene)  
[Aufklappwinkel](#aufklappwinkel)  
[Planung speichern](#planung-speichern)  

### Start
HINWEIS: Die Oberfläche ist vollständig skalierbar. Die Bilder/QLabels skalieren entsprechend. Probieren Sie den Vollbildmodus aus.

Ein einfaches Beispiel für eine Planung mit dieser Software ist:
Nach dem Starten der Software öffnet sich das leere Hauptfenster. Bis auf "Bild Laden" sind alle Funktionen deaktiviert.
![image info](./images/homescreen.png)
Ist ein CT-Scan geladen, so wird eine Schicht des CT-Scans in der 2D Ansicht angezeigt. Die Schicht kann mit dem Schieberegler verändert werden. Zudem wurden die Funktionen für die Visualisierung der 2D Daten (Fenterung und Segmentierung) freigeschaltet, als auch der nächste Planungsschritt (3D-Rendering)
![image info](./images/2dview.png)

### 2D Bild Manipulation
Die Fensterung ist dauerhaft aktiv. Um diese zu ändern können sowohl die Slider, als auch das Eingabefeld genutzt werden. 
Um die Segmentierung zu aktivieren, muss die Checkbox zur Segmentierung aktiviert werden und ein Grenzwert muss eingestellt werden.

![image info](./images/segment2d.png)

### 3D Ansicht
Um ein 3D Rendering zu erstellen muss ein HU-Grenzwert eingestellt werden und anschließend kann mit dem "Render 3D" Button eine 3D-Ansicht erstellt werden.
![image info](./images/3dview.png)

### Freistellen des Knochens/Rotation
Das Freistellen des Knochen wird freigeschaltet, sobald das 3D Bild gerendert wurde.
Um den Knochen freizustellen, kann die Region Growing Funktion genutzt werden. Hierzu muss ein HU-Grenzwert eingestellt werden, über welchem alle zusammenhängenden Voxel freigestellt werden. Klickt man nun auf Freistellen, kann man in der 3D oder 2D Ansicht einen Startpunkt auswählen. Der angeklickte Knochen wird dann freigestellt angezeigt.
![image info](./images/regionGrow.png)
Den freigestellten Knochen kann man mit gedrückter rechten Maustaste rotieren. Alternativ kann der Knochen mit den Pfeiltasten um jeweils 10° in die entsprechende Richtung gedreht werden.
### Landmarken setzen
Das Setzen der Landmarken wird freigeschaltet, sobald der Knochen freigestellt wurde.
Die vorgesehene Reihenfolge für das Setzen der Landmarken ist: Posterior Medial Condyle -> Posterior Lateral Condyle -> Trochanter Minor. 
Jedoch können die Landmarken auch in beliebiger Reihenfolge gesetzt werden, da jederzeit vor der Registrierung die Reihenfolge im Dropdown Menü geändert werden kann.
Verklickt man sich, so können die Landmarken auch gelöscht werden, um sie neu zu setzen.
![image info](./images/Landmarks.png)
Hinweis: Die Intensität der Landmarke zeigt, ob die Landmarke sichtbar ist:
- Volle Farbe: In 3D: Landmarke ist von dem Blickwinkel sichtbar, in 2D: Landmarke ist in der aktuellen Schicht sichtbar
- Dunklere Farbe: In 3D: Landmarke ist verdeckt, in 2D: Landmarke ist in einer anderen Schicht

### Registrierung
Die Registrierung kann durchgeführt werden, sobald alle Landmarken gesetzt wurden.

### IST Winkel - Femurkopfzentrum
Das Auswählen des Femurkopfzentrums wird mit der Schnittebenenplanung nach der Registrierung freigeschaltet. Nach dem Betätigen des Buttons "Femurkopfzentrum Bestimmen" kann in der 3D-Ansicht mit einem Linksklick der Femurkopfzentrum bestimmt werden. Anschließend wird automatisch die Kondylenachse und die IST Achse angezeigt. 
**Verklickt?** Kein Problem. Durch erneutes Betätigen des Buttons kann einfach ein neuer Punkt ausgewählt werden.
![image info](./images/femoralHead.png)

### Schnittebene
Die Funktion zur Definition einer Schnittebene wird freigeschaltet, sobald der Knochen registriert ist.
Durch Klicken auf "Schnittebene Bestimmen" kann in der 3D Ansicht durch auswählen von zwei Punkten eine Schnittebene definiert werden. 
**Wichtig** Der erste gesetzte Punkt ist der Rotationspunkt.
![image info](./images/CuttingPlane.png)

### Aufklappwinkel
Ist das Femurkopfzentrum bestimmt und die Schnittebene definiert, so kann der Aufklappwinkel bestimmt werden. Mit einem Klick auf "Optimalen Aufklappeinkel berechnen" wird der Knochen so verschoben, dass das ausgewählte Femurkopfzentrum senkrect zum Mittelpunkt zwischen den Kondylen liegt. Der Aufklappwinkel kann anschlißened manuell um +/- 10° (Min. 0°, Max. 90°) angepasst werden. 
![image info](./images/correctedPlane.png)
Dies wird dann visuell in der 3D Ansicht dargestellt durch:
- Eine zusätzliche korrigierte Schnittebene (grün)
- Eine Linie zwischen dem korrigierten Femurkopfzentrum und dem Mittelpunkt der Kondylen (grün)
- Eine Rotation der Geometrie
Zur deutlicheren Veranschaulichung noch ein zweites, überkorrigiertes Beispiel:
![image info](./images/OverlyCorrectedPlane.png)

### Planung speichern
Die Planung kann zum Schluss gespeichert werden. Hier werden folgende Informationen in einer Textdatei gespeichert:
Es gibt eine Möglichkeit die Planung in einem Human-Readable Format zu speichern. Es wird eine einfache Textdatei erzeugt, die folgende Informationen enthält:
- Landmarken in Ursprungskoordinaten/CT Koordinaten
- Landmarken in Referenz Koordinaten nach der Registrierung
- IST Rotation: Abweichung von Senkrechte zur Kondylenachse (in Grad)
- Korrektur Rotation: Abweichung vom IST Punkt (in Grad)
- Punkte der Schnittebene (In CT Koordinaten)

Durch die Verschiebung der Posterior Medial Condyle kann die Translation zwischen CT und Referenzkoordinaten bestimmt werden. Durch die beiden anderen Landmarken kann die Rotationsmatrix bestimmt werden.



## English (Partially translated from previous task)
### Functionality
* Load a 3D CT-Scan from a file (Arbitrary sizes supported, however 512,512,130 is hardcoded for the task)
* The 3D View can be rotated with the mouse.
* Display a 2D View of the CT Scan in the XY Plane. One can move through the Z-Axis/Layers with a slider.
* Adjust the Windowing of the CT-Scan in the 2D View with two Sliders (Center and Width). The Image is updated in Real-Time.
* Segment the CT-Scan with a threshold value. The segmented area is displayed in the 2D View. The Image is updated in Real-Time.
* Display an illuminated rendered 3D View of the CT-Scan from the z-Direction based on a Threshold Value. The 3D-View can be updated in Real-Time. (Tested on Release Build on an AMD Ryzen 7 PRO 7840U laptop CPU on Linux. The experience can differ vastly on other machines)
* Landmarks can be set either on the 3D view or on the 2D view. The Landmarks are Color Coded to recognise them easily.
* Landmark visibility is indicated by the color.
* Region Growing to segment the Bone in 3D.
* The correction can be planned with a rotation around a point in the Cutting Plane.
* The Planning can be saved in a human-readable .txt file.
* The data handling is done by an outsourced CTDataset Library, which can be found in [lib/CTDataLib](/lib/CTDataLib).
* Unit Tests for the applyWindowing Function are created in QtTest and can found in the [tests/CTDataLib_QUnit_TEST](/tests/CTDataLib_QUnit_TEST) Project
* A Doxygen Documentation of the CTDataset Library can be found in the [doc](/doc/html) folder.
* UI is completely resizable. The images scale accordingly.