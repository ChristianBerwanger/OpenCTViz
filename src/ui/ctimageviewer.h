//
// Created by christian on 24.10.24.
//

#ifndef CTIMAGEVIEWER_H
#define CTIMAGEVIEWER_H

#include <QWidget>
#include <QLabel>
#include <QVBoxLayout>
#include <QScrollArea>
#include <QPixmap>
#include "CTDataset.h"
#include <QPainter>

/**
 * CTImageViewer is a QLabel that is used to display a CTImage.
 * The reason for a custom class is that the QLabel is not able to resize the image while keeping a defined Aspect Ratio.
 */
class CTImageViewer final : public QLabel {
    Q_OBJECT

public:
    explicit CTImageViewer(QWidget *parent = nullptr){}
    void setImage(const QPixmap &pixmap) {
        originalPixmap=pixmap; // Copy the pixmap to the originalPixmap
        update();
    }
    QSize sizeHint() const override {
        // Ensure the widget prefers a square shape
        int size = qMin(width(), height());
        return QSize(size, size);
    }
protected:
    void paintEvent(QPaintEvent *event) override {
        if (!originalPixmap.isNull()) {
            QPainter painter(this);
            //Scaling is not too expensive, but Better usability.
            painter.drawPixmap(0, 0, originalPixmap.scaled(sizeHint(), Qt::KeepAspectRatio, Qt::SmoothTransformation));
        } else {
            QLabel::paintEvent(event);
        }
    }
    void resizeEvent(QResizeEvent *event) override {
        QLabel::resizeEvent(event);
        if (!originalPixmap.isNull()) {
            update();
        }
    }

private:
    QPixmap originalPixmap;
};

#endif //CTIMAGEVIEWER_H
