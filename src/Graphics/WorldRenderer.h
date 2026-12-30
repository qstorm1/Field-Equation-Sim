#pragma once


#include <QtQml/qqmlregistration.h>

#include <QOpenGLContext>
#include <QOpenGLFramebufferObject>
#include <QQuickFramebufferObject>
#include <QOpenGLContext>


#include "graphics.h"
#include "src/config.h"


inline shader* currentShader;
inline bool rendererInit = false;
inline bool testMode1 = true;


class WorldRenderer : public QQuickFramebufferObject{
    Q_OBJECT //adds extra info to the Qt compiler that allows it to compile this as an object
    QML_ELEMENT //Says this is a QML object that can be written in QML
    Q_PROPERTY(QStringList world READ getWorld WRITE setWorld NOTIFY worldUpdate)

    void updateCameraDirection()
    {
        if (pitch>89.0f) pitch=89.0f;
        if (pitch<-89.0f) pitch=-89.0f;
        cameraFront=glm::normalize(glm::vec3(
            cos(glm::radians(yaw)) * cos(glm::radians(pitch)),
            sin(glm::radians(pitch)),
            sin(glm::radians(yaw)) * cos(glm::radians(pitch))
        ));
    }
public:



    //when creating the renderer idk
    Renderer *createRenderer() const override;



    //ran whenever QT want's the world data (information on world data layout in world string)
    QStringList getWorld() const
    {
        //doing the computational intensive reservation off of the mutex (doesn't work just concept)
        // worldMutex.lock();
        // const auto memReserve = world.size();
        // worldMutex.unlock();
        //QW.reserve(memReserve);



        //this is the data sent to the gui thread
        //each string in the list is a diffrent object
        QStringList QW;




        //convert object3d array to QStringList
        worldMutex.lock();
        //loop through each object in the world
        for (const auto & i : world)
        {
            //add a string that represents the object to the list of all objects
            //this string is represented by what the return type to object3d toString()
            QW.append(QString::fromStdString(i->toString()));
        }
        worldMutex.unlock();
        return QW;
    }


    //currently unused
    void setWorld(const QStringList& worldInit)
    {
    }

public slots:
    //when saving an object we find it's id then set it's settings to match
    void saveObjectSettings(const int id, const QString& name, const float x,const float y,const float z,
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
        emit worldUpdate();//tells the gui that we updated the world so we should reload stuff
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

    //remove object from world safely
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

    static void updatePauseStatus(const bool pauseStatus)
    {
        isPaused = pauseStatus;
    }

    //the values are a list of ids: to settings that go like this:
    //"id|type|value" ex: "10|double|14.24"
    void updateSettings(QStringList values)
    {

    }
    //the values are a list of ids: to settings that go like this:
    //"id|type|value" ex: "10|double|14.24"
    QStringList getSettings(QStringList values)
    {

    }

    void setScreenFocused(const bool isFocused)
    {
        //TODO: make the mouse teleport to the center of the screen
    }

    void moveForward()
    {
        cameraMutex.lock();
        //these settings only change on the gui thread so theres no need to make a mutex for them
        cameraPos+=forwardMoveExcel.getValue()*cameraFront;
        cameraMutex.unlock();
    }
    void moveBackward()
    {
        cameraMutex.lock();
        //these settings only change on the gui thread so theres no need to make a mutex for them
        cameraPos-=backwardMoveExcel.getValue()*cameraFront;
        cameraMutex.unlock();
    }
    void moveLeft()
    {
        cameraMutex.lock();
        //these settings only change on the gui thread so theres no need to make a mutex for them
        cameraPos -= glm::normalize(glm::cross(cameraFront, cameraUp)) * sideMoveExcel.getValue();
        cameraMutex.unlock();
    }
    void moveRight()
    {
        cameraMutex.lock();
        //these settings only change on the gui thread so theres no need to make a mutex for them
        cameraPos += glm::normalize(glm::cross(cameraFront, cameraUp)) * sideMoveExcel.getValue();
        cameraMutex.unlock();
    }
    void moveUp()
    {
        cameraMutex.lock();
        //these settings only change on the gui thread so theres no need to make a mutex for them
        cameraPos.y-=yMoveExcel.getValue();
        cameraMutex.unlock();
    }
    void moveDown()
    {
        cameraMutex.lock();
        //these settings only change on the gui thread so theres no need to make a mutex for them
        cameraPos.y+=yMoveExcel.getValue();
        cameraMutex.unlock();
    }
    void turnLeft()
    {
        cameraMutex.lock();
        //these settings only change on the gui thread so theres no need to make a mutex for them
        yaw-=sensKey.getValue();
        updateCameraDirection();
        cameraMutex.unlock();
    }
    void turnRight()
    {
        cameraMutex.lock();
        //these settings only change on the gui thread so theres no need to make a mutex for the
        yaw+=sensKey.getValue();
        updateCameraDirection();
        cameraMutex.unlock();
    }
    void turnUp()
    {
        cameraMutex.lock();
        //these settings only change on the gui thread so theres no need to make a mutex for them
        pitch-=sensKey.getValue();
        updateCameraDirection();
        cameraMutex.unlock();
    }
    void turnDown()
    {
        cameraMutex.lock();
        //these settings only change on the gui thread so theres no need to make a mutex for them
        pitch+=sensKey.getValue();
        updateCameraDirection();
        cameraMutex.unlock();
    }
    //called from the Qt code if conditions are met
    void updateMouse(const int centerScreenW, const int centerScreenH)
    {
        const int dx=reinterpret_cast<int>(QCursor::pos().x())-centerScreenW;
        const int dy=reinterpret_cast<int>(QCursor::pos().y())-centerScreenH;

        yaw+=dx*sensX.getValue();
        pitch+=dy*sensY.getValue();
        updateCameraDirection();

        //tp mouse to center of screen (we calculate where it is in the QML code)
        QCursor::setPos(centerScreenW,centerScreenH);
    }


signals:
    void worldUpdate();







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