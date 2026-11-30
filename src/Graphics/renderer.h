#pragma once


#include "QQuickFramebufferObject"
#include <QtQml/qqmlregistration.h>


class renderer : public QQuickFramebufferObject{
    Q_OBJECT //adds extra info to the Qt compiler that allows it to compile this as an object
    Q_PROPERTY(QVector3D position READ getPos WRITE setPos NOTIFY updatedPos)
    QML_ELEMENT //Says this is a QML object that can be written in QML

public:

private:

};
