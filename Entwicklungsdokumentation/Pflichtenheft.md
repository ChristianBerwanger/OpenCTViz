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
                <a href="#251-allgemein">2.5.1 Allgemein</a>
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

### 2.2 Einsatzvoraussetzungen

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
Die Software kann einen 3D Bilddatensatz im RAW Format einladen. Die 12 Bit Grauwerte für jeden Voxel sind als 16 Bit hinterlegt und werden als short eingelesen
Die Software ermöglicht eine 2D Darstellung der Bilddatei. Mit einem Slider kann man durch die einzelnen Schichten des CT Bildes gehen. Weiterhin ist für die Darstellung der 12 Bit Daten auf 8 Bit Grauwerten eine Fensterung implementiert. Für die Fensterung lassen sich mit Slidern jeweils einem Eingabefeld die Breite und das Zentrum des Fensters einstellen.
In der 2D Darstellung ist zudem eine Segmentierung mithilfe eines HU Wertes und mit dem Region Growing Algorithmus möglich. Die Software kann zudem ein beleuchtetes 3D Rendering des Bildes darstellen.

#### 2.4.2 Registrierung
Eine Registrierung des eingeladenen Modells ist mit Landmarken möglich. Hierzu können auf dem Bild Voxel markiert werden, die als Landmarken fungieren.

#### 2.4.3 Osteonomieplanung

#### 2.4.4 Speichern der Planung

### 2.5 Bedienung und Steuerung

#### 2.5.1 Allgemein

## 3 Bereitstellung/Terminplanung

## 4 Hinweise und Anmerkungen

### 4.1 Mitgeltende Unterlagen

### 4.2 Dokument Revisionsstatus