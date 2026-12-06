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
    //when creating the renderer idk
    Renderer *createRenderer() const override;

    //ran whenever the QT file requests whatever the Q_PROPERTY is
    float getRadius() const { return testRadius; }
    //ran whenever the QT file wants to set the Q_PROPERTY
    void setRadius(const float radius)
    {
        testRadius = radius;
    }

    //ran whenever QT want's the world data (information on world data layout in world string)
    QStringList getWorld() const { return QWorld; }
    //ran whenever the world changes from the settings (like when an object is edited or created in the GUI)
    void setWorld(const QStringList& worldInit)
    {
        QWorld = worldInit;
        updateMainThreadWorld();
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
    //when we change an item, this updates the world on the main thread
    void updateMainThreadWorld()
    {
        worldMutex.lock();
        for (int i = 0 ; i < QWorld.size(); i++)
        {
            //world.at(i)->setX(QWorld.at(i));
        }
        worldMutex.unlock();

    }



signals:
    void radChange();
    void worldUpdate();
private:
    float testRadius = 1;
    //the world data
    QStringList QWorld;
};

