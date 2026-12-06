#pragma once


#include <QtQml/qqmlregistration.h>

#include <QOpenGLContext>
#include <QOpenGLFramebufferObject>
#include <QQuickFramebufferObject>
#include <QOpenGLContext>


#include "graphics.h"
#include "src/config.h"





class WorldRenderer : public QQuickFramebufferObject{
    Q_OBJECT //adds extra info to the Qt compiler that allows it to compile this as an object
    QML_ELEMENT //Says this is a QML object that can be written in QML
    Q_PROPERTY(float testRadius READ getRadius WRITE setRadius NOTIFY radChange)
    Q_PROPERTY(QStringList world READ getWorld WRITE setWorld NOTIFY worldUpdate)
public:
    Renderer *createRenderer() const override;
    float getRadius() const { return testRadius; }
    QStringList getWorld() const { return world; }
    void setRadius(const float radius)
    {
        testRadius = radius;
    }
    void setWorld(const QStringList& worldInit)
    {
        world = worldInit;
    }
    //set the rendered world from the main thread
    void setWorld(const std::vector<object3d*>* worldInit,std::mutex* worldMTX)
    {
        worldMTX->lock();
        for (int i = 0 ; i < worldInit->size(); i++)
        {
            auto test = *worldInit->at(i);
            //world.at(i) = ""  worldInit->at(i) + "|" +worldInit->at(i)"|" + "|";
        }
        worldMTX->unlock();
        emit worldUpdate();
    }



signals:
    void radChange();
    void worldUpdate();
private:
    float testRadius = 1;
    //the world data
    QStringList world;
};

