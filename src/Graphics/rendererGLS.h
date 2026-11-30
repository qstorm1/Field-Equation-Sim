#pragma once


#include "QQuickFramebufferObject"
#include <QtQml/qqmlregistration.h>

#include "glm/vec3.hpp"
#include "src/Object/object3d.h"


class rendererGLS final : public QQuickFramebufferObject{
    Q_OBJECT //adds extra info to the Qt compiler that allows it to compile this as an object
    QML_ELEMENT //Says this is a QML object that can be written in QML

    Q_PROPERTY(QVector3D position READ getPos WRITE setPos NOTIFY updatedPos)
    Q_PROPERTY(QVector3D velocity READ getVel WRITE setVel NOTIFY updatedVel)//used for interpolation maybe? we might also be able to do p2-p1

public:
    Renderer *createRenderer() const override;
    QVector3D getPos() const;
    QVector3D getVel() const;
    void setPos(const QVector3D &pos);
    void setVel(const QVector3D &vel);

signals:
    void updatedPos();
    void updatedVel();

private:
    glm::vec3 position = glm::vec3(0, 0, 0);
    glm::vec3 velocity = glm::vec3(0, 0, 0);
};

