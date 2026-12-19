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
    void saveObjectSettings(const int id, const QString& name, const float x,const float y,const float z,
        /*const float dx, const float dy,const float dz, */
        const float mass, const float radius,
        const float dx, const float dy, const float dz)
    {
        worldMutex.lock();
        //get the pointer to the object, this pointer is stored in world
        object3d* obj= &object3d::getObjectByID(&world,id);
        //delete what the pointer was pointing to, and replace it with a new object we created
        obj->name=name.toStdString();
        obj->setPos(world,x,y,z,radius);
        obj->setMass(mass);
        obj->setVel(dx, dy, dz);
        //note that we don't need to reset the pointer in the world
        worldMutex.unlock();
        emit worldUpdate();
    }

    void addNewObject(const QString& name, const float x,const float y,const float z,
        /*const float dx, const float dy,const float dz,*/
        const float mass, const float radius,
        const float dx, const float dy, const float dz)
    {
        //add new object to world
        worldMutex.lock();

        //first check if velocity exceed speed of light. do not create new object if it does
        if (pow((dx * dx + dy * dy + dz * dz), 0.5) < c) {
            //set the given world array to have this value (there will only be one from main that will hold all the data)
            //teleports object very far away, then checks it's position. if invalid then delete it
            //ToDo: fix edge case where object already exists at teleport destination
            auto obj = new object3d(&world,1e300,1e300,1e300,mass,radius,name.toStdString(), dx, dy, dz);
            world.push_back(obj);
            obj->setPos(world,x,y,z,radius);
            obj->setMass(mass);
            //if teleport failed
            if (obj->getX() == 1e300) {
                delete obj;
                std::erase(world,obj);
            }
        }else {
            std::cout << "Velocity too lagre \n";
        }

        //TODO:make the settings menu automatically switch to editing this object
        worldMutex.unlock();
        emit worldUpdate();
    }

    void removeObject(const int id)
    {
        //delete object from world
        worldMutex.lock();
        const object3d* obj = &object3d::getObjectByID(&world, id);
        delete obj;
        std::erase(world,obj);
        worldMutex.unlock();
        emit worldUpdate();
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