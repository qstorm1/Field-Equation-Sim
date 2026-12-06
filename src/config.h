#pragma once

#include <glad/glad.h>

//include our own headers
#include "Logging/logger.h"
#include "Calculations/Tensors.h"
#include "Object/object3d.h"

#include "Graphics/graphics.h"


//QML
#include <QGuiApplication>
#include <QQmlApplicationEngine>
#include <QUrl>
#include <QQuickWindow>

//std library
#include <iostream>
#include <string>
#include <fstream>
#include <ctime>
#include <sstream>
#include <vector>

using World = std::vector<object3d*>;

inline std::atomic running(false);

//WHENEVER EDITING world YOU MUST RUN worldMutex.lock() FIRST AND THEN WHEN YOUR DONE READING/WRITING VALUES USE worldMutex.unlock()
inline std::mutex worldMutex;
inline World world;





//I could do this ig but we can just use worldMutex.lock() and .unlock() whenever editing world
// template <typename T>
// static T useWorld(std::function<T()>)
// {
//     worldMutex.lock();
//
//     worldMutex.unlock();
// }

/**
 * Initialize the starter world to the param
 * Makes the world contains an object
 * @param world
 */
static void initWorld(World* world)
{
    //object used for testing
    auto* testObj = new object3d(world, 0, 0.5, 0, 2, 0.1, "test object M");
    testObj->setShape(0);
    //auto* testObj2 = new object3d(world, 2.0, 0, -3, 2, 1, "test object N");

    //readWorld();//TODO: reads the data from the world file and put it in starting world
}

/**
 * Delete all objects in the world from memory
 * @param world
 */
static void deleteWorld(const World* world)
{
    for (const object3d* obj : *world)
    {
        delete obj;
    }
}



/**
 * Code that is run when the gui exits
 */
static void onClose()
{
    glDeleteVertexArrays(1, &sphereVAO);
    glDeleteBuffers(1, &sphereVBO);
    worldMutex.lock();
    deleteWorld(&world);
    //deletes all objects after window closes for test objects
    object3d::deleteAllObjects(&world);
    worldMutex.unlock();
}
