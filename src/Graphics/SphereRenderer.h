#pragma once


#include <QtQml/qqmlregistration.h>

#include <QOpenGLContext>
#include <QOpenGLFramebufferObject>
#include <QQuickFramebufferObject>

#include "graphics.h"
#include "src/config.h"





class SphereRenderer : public QQuickFramebufferObject{
    Q_OBJECT //adds extra info to the Qt compiler that allows it to compile this as an object
    QML_ELEMENT //Says this is a QML object that can be written in QML
    Q_PROPERTY(float testRadius READ getRadius WRITE setRadius NOTIFY radChange)

public:
    Renderer *createRenderer() const override;
    float getRadius() const { return testRadius; }
    void setRadius(float radius)
    {
        testRadius = radius;
    }



signals:
    void radChange();
private:
    float testRadius = 1;
};

