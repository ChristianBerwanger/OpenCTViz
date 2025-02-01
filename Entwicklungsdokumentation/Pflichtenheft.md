# Pflichtenheft
## für
## SWEIDMT_WS24_Christian_Berwanger
***
### Version 0.1
Autor: Christian Berwanger
***



**Inhaltsverzeichnis:**
    <ul>
        <a href="#1-ziel-und-anwendungsbereich">1. Ziel und Anwendungsbereich</a>\
        <a href="#2-produktspezifikationen">2. Produktspezifikationen</a>
        <ul>
            <a href="#21-zweckbestimmung">2.1 Zweckbestimmung</a>\
            <a href="#22-einsatzvoraussetzungen">2.2 Einsatzvoraussetzungen</a>\
            <ul>
                <a href="#221-software-interfaces">2.2.1 Software Interfaces</a>\
                <a href="#222-hardware-interfaces">2.2.2 Hardware Interfaces</a>
            </ul>
            <a href="#23-technische-daten">2.3 Technische Daten</a>\
            <ul>
                <a href="#231-performance-anforderungen">2.3.1 Performance Anforderungen</a>
            </ul>
            <a href="#24-funktionen">2.4 Funktionen</a>\
            <ul>
                <a href="#241-datensatz-einladen-und-darstellen">2.4.1 Datensatz einladen und darstellen</a>\
                <a href="#242-registrierung">2.4.2 Registrierung</a>\
                <a href="#243-osteonomieplanung">2.4.3 Osteonomieplanung</a>\
                <a href="#244-speichern-der-planung">2.4.4 Speichern der Planung</a>
            </ul>
            <a href="#25-bedienung-und-steuerung">2.5 Bedienung und Steuerung</a>
            <ul>
                <a href="#251-allgemein">2.5.1 Allgemein</a>\
                <a href="#252-workflow">2.5.2 Workflow</a>
            </ul>
        </ul>
        <a href="#3-bereitstellungterminplanung">3. Bereitstellung/Terminplanung</a>\
        <a href="#4-hinweise-und-anmerkungen">4. Hinweise und Anmerkungen</a>
        <ul>
            <a href="#41-mitgeltende-unterlagen">4.1 Mitgeltende Unterlagen</a>\
            <a href="#42-dokument-revisionsstatus">4.2 Dokument Revisionsstatus</a>
        </ul>
    </ul>

## 1 Ziel und Anwendungsbereich
Ziel des vorliegenden Pflichtenheftes ist, die Umsetzung der Anforderungen aus dem angefügten Lastenheft zu dokumentieren.

## 2 Produktspezifikationen

### 2.1 Zweckbestimmung
Die Planungssoftware dient der präoperativen Planung einer femoralen Umstellungsosteotomie. Das Ziel des Eingriffes ist das Ausrichten der anatomischen Achse entlang der mechanischen Achse. Die Software ermöglicht dabei die Ausrichtung des Femorkopfzentrums in eine bessere Position und die Planung des Keils.

### 2.2 Einsatzvoraussetzungen
Die Software darf nur medizinisches, ausgebildetes Personal bedienen.
#### 2.2.1 Software Interfaces
Die GUI wird mit Qt 6.8.0 erstellt. Zum Kompilieren der Software wird cmake der Version 3.28 oder neuer benötigt (Getestest auf cmake 3.30.5). Zusätzlich wird ein C++ Compiler mit Unterstützung von C++23 benötigt (Es wird GCC/G++ 14.2.1 Build 20240912 auf getestet).
Qt muss vom Compiler gefunden werden. Zusätzlich wird die Bibliothek Eigen3 für einige Berechnungen verwendet. Die Eigen3 Header Dateien müssen ebenfalls vom Compiler gefunden werden.

#### 2.2.2 Hardware Interfaces
Zur Bedienung der Software wird eine Festplatte zum Installieren der Software und zum Speichern der Planung benötigt.
Zusätzlich wird zur Bedienung der Software eine Maus benötigt.

### 2.3 Technische Daten

#### 2.3.1 Performance Anforderungen
Die Software soll auf dem getesteten System (AMD Ryzen 7 PRO 7840U CPU, 32 GB RAM, SSD Speicher und Fedora Linux 41 (Workstation Edition) im Release Build die 2D Darstellung in Echtzeit berechnen und updaten können. Die Funktionen für die 3D Darstellung sollen in unter 1s berechnet werden. Gemessen wird die Zeit von User-Interaktion bis update auf dem Bildschirm.

### 2.4 Funktionen
Die Software soll die vorgegebenen Funktionen können:

#### 2.4.1 Datensatz einladen und darstellen
Die Software kann einen 3D Bilddatensatz im RAW Format einladen. Die 12 Bit Grauwerte für jeden Voxel sind als 16 Bit hinterlegt und werden als short eingelesen.
Die Software ermöglicht eine 2D Darstellung der Bilddatei. Mit einem Slider kann man durch die einzelnen Schichten des CT Bildes gehen. Weiterhin ist für die Darstellung der 12 Bit Daten auf 8 Bit Grauwerten eine Fensterung implementiert. Für die Fensterung lassen sich mit Slidern jeweils einem Eingabefeld die Breite und das Zentrum des Fensters einstellen.
In der 2D Darstellung ist zudem eine Segmentierung mithilfe eines HU Wertes und mit dem Region Growing Algorithmus möglich. Die Software kann zudem ein beleuchtetes 3D Rendering des Bildes darstellen.
##### 2.4.1.1 Region Growing
Für das Freistellen der Knochen wird ein Region Growing Algorithmus wie folgt implementiert:
1. Der Nutzer setzt einen Seedpunkt durch Klicken auf das freizustellende Objekt im Bild.
2. Nutzer gibt über einen Slider den Schwellwert für die Region Growing Methode an.
3. Es wird eine Schlange (Queue) erstellt, die den Seedpunkt enthält.
4. Solange die Schlange nicht leer ist:
    1. Der erste Voxel der Schlange wird betrachtet und aus der Schlange entfernt.
    2. Überprüfung der Nachbarvoxel, ob diese bereits besucht wurden.
    3. Falls ein Nachbarvoxel noch nicht besucht wurde: Prüfe, ob der HU-Wert über der Schwelle liegt.
    4. Falls Nachbarvoxel über der Schwelle liegt: Setze Voxelwert auf 1 und füge Voxel der Schlange hinzu, sonst markiere, dass der Voxel besucht wurde

Die isolierte Region wird als 3D Region gespeichert, so dass die Methoden zur Darstellung des 3D Renderings wieder verwendet werden können. 
Weiterhin wird zur effizienten Darstellung des isolierten Knochens eine eine Hohle Version in einem Vector gespeichert.
#### 2.4.2 Registrierung
Eine Registrierung des eingeladenen Modells ist mit Landmarken möglich. Hierzu können auf dem Bild Voxel markiert werden, die als Landmarken fungieren. 
Die benötigten Landmarken für die Registrierung sind: 
- Posterior Medial Condyle (PMC)
- Posterior Lateral Condyle (PLC)
- Trochanter Minor (TM)

Die Rotationsmatrix wird bestimmt, so dass PMC.y() == PLC.y() und PMC.z() == PLC.z() == TM.z().
Nachdem die Landmarken definiert sind, wird die Registrierung wie folgt durchgeführt:
1. Rotationsmatrix bestimmen:
   1. Drehung um PMC um die z-Achse, so dass PMC.y() == PLC.y()
   2. Drehung um die y-Achse, so dass PMC.z() == PLC.z()
   3. Drehung um die x-Achse, so dass PMC.z() == TM.z()
   4. Translation bestimmen, dass der Knochen mittig im Bild ist
2. Rotation des freigestellten Knochens um die Rotationsmatrix und Translation
3. Zusätzliche Punkte, wie Landmarken rotieren und verschieben
#### 2.4.3 Osteonomieplanung
Sobald der Knochen registriert ist, kann das Femurkopfzentrum durch Anklicken definiert werden. Anschließend soll die Kondylenachse eingezeichnet werden und die Achse vom Femurkopfzentrum zum Kondylenmittelpunkt.
Nach der Definition des Femurkopfzentrums kann eine Schnittebene definiert werden, an der die Umstellungsosteotomie durchgeführt wird. Der Aufklappwinkel wird mit einem Gradientenverfahren optimiert, so dass die Distanz vom Femurkopfzentrum und dem Kondylenmittelpunkt minimiert wird.
Der Algorithmus ist wie folgt:
Wiederhole bis Konvergenz erreicht ist oder maximale Iterationen erreicht sind:
1. Drehe Femurkopfzentrum (FKZ) um den Rotationspunkt der Schnittebene, um 0 Grad
2. Berechne die quadratische Abweichung der FKZ zum Kondylenmittelpunkt (KM)
3. Berechne den positiven und negativen Gradienten der Abweichung
4. Berechne die Schrittweite entlang des Gradienten
5. Aktualisiere den Winkel, um die neue Schrittweite.
Der Aufklappwinkel wird visualiert:
- Durch eine Linie zwischen des korrigierten Femurkopfzentrums und der Konylenmitte
- Der Schnittebene und einer korrigierten Schnittebene
- Der rotierten Geometrie, die an der Schnittebene durchtrennt wurde
#### 2.4.4 Speichern der Planung
Es gibt eine Möglichkeit die Planung in einem Human-Readable Format zu speichern. Es wird eine einfache Textdatei erzeugt, die folgende Informationen enthält:
- Landmarken in Ursprungskoordinaten/CT Koordinaten
- Landmarken in Referenz Koordinaten nach der Registrierung
- IST Rotation: Femurkopfzentrum: Abweichung von Senkrechte zur Kondylenachse (in Grad)
- Korrektur Rotation: Abweichung vom ursprünglichen Punkt des Femurkopfzentrums (in Grad)
- Punkte der Schnittebene (In CT Koordinaten)
### 2.5 Bedienung und Steuerung

#### 2.5.1 Allgemein
Die Benutzeroberfläche ist in zwei Bereiche eingeteilt. Die Linke Seite dient der Visualisierung. Auf der Seite wird sowohl ein 3D Rendering als auch die geschichtete 2D Darstellung des CT Bildes angezeigt. Die Steuerung der Visualisierung (Drehen des 3D Bilder oder durchgehen der Schichten des 2D Bildes) soll hierbei möglichst nah an dem jeweiligen Bild sein, sodass der Nutzer nicht zwischen den beiden Bereichen wechseln muss.
Die rechte Seite dient zum Einstellen und Planen. Hier können alle Schritte für die Planung durchgeführt werden. Wenn sinnvoll, wird die Interaktion auf der Visualisierungsseite unterstützt (z.B. beim Setzen der Landmarken). Die Bedienung erfolgt über Buttons und Slider. Die jeweiligen Buttons und Slider sind sinnvoll gruppiert. Hierbei gibt es zwei Möglichkeiten der Umsetzung. Die präferierte Lösung ist, dass alle Funktionen zu sehen sind (Konzept A). Falls die GUI durch die vielen Funktionen überladen wird, werden die Funktionen in zwei Tabs eingeteilt. Ein Tab für das Einstellen der Visualisierung (Fensterung, Segmentierung, Freistellen) und ein Tab für die Planung (Landmarken setzen, Schnittebene bestimmen, Aufklappwinkel berechnen und korrigieren und Planung speichern) (Konzept B). Der Workflow ist jedoch in beiden Fällen gleich. Das Bild kann über einen Button unter den visualisierten Bildern eingeladen werden. Anschließend soll die Planungsseite von Oben nach unten bedient werden. Funktionen, die nicht von anderen Schritten abhängig sind, können jederzeit bedient werden, sodass die Reihenfolge, soweit technisch möglich, nicht zwingend eingehalten werden muss.
##### Konzept A (Ein Tab mit allen Funktionen)
![image info](./misc/Bedienkonzept_UI_Mockup1.png)
##### Konzept B (Zwei Tabs, eingeteilt in Visualisierung und Planung)
![image info](./misc/Bedienkonzept_UI_Mockup2.png)

Der Workflow ist hierbei mit den Zahlenschritten und einem roten Pfeil gekennzeichnet.

#### 2.5.2 Fehleranfälligkeit
Ein Aspekt für die Bedienung ist die Minimierung von Anwenderfehlern. Hierfür werden folgende Features implementiert

##### 2.5.2.1 Intuitive Bedienung
Die benötigten Schritte werden von oben nach unten durchgeführt. Mit einem Tab wechselt man zu weiteren Funktionen. Die Rotation des Bildes um den Mittelpunkt kann mit der Maus durchgeführt werden.
Zusätzliche Buttons, die nicht Teil des Workflows sind, aber die Bedienung vereinfachen werden möglichst nah an der Wirkstelle platziert. (z.B. Rotation Sperren und Zurücksetzen unter der 3D Darstellung).
Weiterhin werden die Funktionen für jeden Schritt nacheinander freigeschaltet.
##### 2.5.2.2 Fehlertoleranz
Unter Fehlertoleranz fallen alle Features, die einen Fehler behebbar machen:
- Reihenfolge der Landmarken ist beliebig und kann in der GUI vor der Registrierung jederzeit angepasst werden
- Landmarken können gelöscht werden, sodass die Planung schnell korrigiert werden kann.
- Man kann jederzeit zu einem vorherigen Schritt sicher zurückkehren, um die Planung von diesem Schritt aus weiterzuführen.
#### 2.5.3 Workflow
Ein grober Ablauf der Planung ist wie folgt:

![image info](./misc/Grobentwurf-Bedienkonzept-Workflow.png)
## 3 Bereitstellung/Terminplanung
Die Software soll am 02.02.2025 als Source Code bereitgestellt werden.
## 4 Hinweise und Anmerkungen

### 4.1 Mitgeltende Unterlagen
- Lastenheft
- Risikoanalyse
- Doxygen Codedokumentation
- Source Code der Software
### 4.2 Dokument Revisionsstatus
| Revision | Datum      | Autor | Änderung                          |
|----------|------------|-------|-----------------------------------|
| 1.0      | 2024.12.02 | Christian Berwanger | Erstellung des Dokuments          |
| 1.1      | 2024.12.05 | Christian Berwanger | Ergänzung Region Growing          |
| 1.2      | 2025.01.28 | Christian Berwanger | Ergänzung Registrierung           |
| 1.3      | 2025.01.30 | Christian Berwanger | Anpassung Bedienkonzept           |
| 1.4      | 2025.01.02 | Christian Berwanger | Anpassung Aufklappwinkelkorrektur |
| 1.5      | 2025.01.30 | Christian Berwanger | Finalisierung Pflichtenheft       |
