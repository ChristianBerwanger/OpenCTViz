//
// Created by christian on 15.01.25.
//

#ifndef LANDMARKLABEL_H
#define LANDMARKLABEL_H



#include <QWidget>
#include <QLabel>
#include <QVBoxLayout>
#include <QScrollArea>
#include <QPixmap>
#include "CTDataset.h"
#include <QPainter>

class LandmarkLabel : public QLabel {

public:
    explicit LandmarkLabel(QWidget *parent = nullptr){}
    void setColor(const QColor &color) {
        color_ = color;
        update();
    }


protected:
    void paintEvent(QPaintEvent *event) override {
        QPainter painter(this);
        qDebug() << "Test";
        painter.setRenderHint(QPainter::Antialiasing); // smoother edges

        // Fill the circle with the specified color
        painter.setBrush(color_);
        painter.setPen(Qt::NoPen); // Outline makes the circle too big (Out of bounds)

        // Draw the circle
        int diameter = qMin(width(), height());
        painter.drawEllipse(0, 0, diameter, diameter);
    }

private:
    QColor color_ = Qt::black; //Default Color (Black, so you can see that something is wrong if the color is not set)
};


#endif //LANDMARKLABEL_H
