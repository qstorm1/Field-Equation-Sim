#pragma once


#include <QtQml/qqmlregistration.h>

#include <QOpenGLContext>
#include <QOpenGLFramebufferObject>
#include <QQuickFramebufferObject>
#include <QOpenGLContext>


#include "graphics.h"
#include "src/config.h"


inline shader* currentShader;
inline glm::vec3 camPos, camDir, camUp;
inline float FOV, aspect, zNear, zFar;
inline bool worldInit = false;
inline bool testMode1 = true;


class WorldRenderer : public QQuickFramebufferObject{
    Q_OBJECT //adds extra info to the Qt compiler that allows it to compile this as an object
    QML_ELEMENT //Says this is a QML object that can be written in QML
    Q_PROPERTY(QStringList world READ getWorld WRITE setWorld NOTIFY worldUpdate)
public:



    //when creating the renderer idk
    Renderer *createRenderer() const override;


    //TODO: make everything here functional
    //ran whenever QT want's the world data (information on world data layout in world string)
    QStringList getWorld() const
    {
        //doing the computational intensive reservation off of the mutex (doesn't work just concept)
        // worldMutex.lock();
        // const auto memReserve = world.size();
        // worldMutex.unlock();


        QStringList QW;


        //QW.reserve(memReserve);


        //convert object3d array to QStringList
        worldMutex.lock();
        for (const auto & i : world)
        {
            QW.append(QString::fromStdString(i->toString()));
        }
        worldMutex.unlock();
        return QW;
    }



    //ran whenever the world changes from the settings (like when an object is edited or created in the GUI and the save button is pressed)
    void setWorld(const QStringList& worldInit)
    {
    }

public slots:
    void saveObjectSettings(int id,QString name, float x,float y,float z, float dx, float dy,float dz, float mass, float radius)
    {
        worldMutex.lock();
        object3d* obj= &object3d::getObjectByID(&world,id);
        delete obj;//delete the old object
        obj = new object3d(x,y,z,mass,radius,name.toStdString());


        worldMutex.unlock();
        //updateMainThreadWorld();
    }

    void addNewObject(int id,QString name, float x,float y,float z, float dx, float dy,float dz, float mass, float radius)
    {
        //add new object to world
        worldMutex.lock();
        //set the given world array to have this value (there will only be one from main that will hold all the data)
        world.push_back(new object3d(x,y,z,mass,radius,name.toStdString()));
        worldMutex.unlock();
    }

    void removeObject(const QString objectRemoved)
    {
        //delete object from world
        worldMutex.lock();

        worldMutex.unlock();
    }



signals:
    void worldUpdate();
private:
    //the world data
    //This is the layout:
    //given world(0) = object3d: id: 3737 name: obj pos: 1,1,1 vel:2,2,2 acl: 3,3,3 rad:4, mass:5,color:#0x000000
    //QStringList(0) = 3737|obj|1,1,1|2,2,2|3,3,3|4|5|#0x000000
    //id|pos|vel|acl|rad|mass|color
    QStringList QWorld;
};








//set the rendered world from the main thread
// void setWorld(const std::vector<object3d*>* worldInit,std::mutex* worldMTX)
// {
//     worldMTX->lock();
//     for (int i = 0 ; i < worldInit->size(); i++)
//     {
//         auto test = *worldInit->at(i);
//         QWorld[i] = QString::fromStdString(worldInit->at(i)->toString());
//     }
//     worldMTX->unlock();
//     //I actually don't think this is necessary
//     emit worldUpdate();
// }

//when we change an item, this updates the world on the main thread
// void updateMainThreadWorld() const
// {
//     worldMutex.lock();
//     for (int i = 0 ; i < QWorld.size(); i++)
//     {
//         world.at(i)->setX(QWorld.at(i));
//     }
//     worldMutex.unlock();
//
// }