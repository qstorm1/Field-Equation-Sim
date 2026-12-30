#pragma once
#define  GLM_ENABLE_EXPERIMENTAL

#include <glad/glad.h>

//include our own headers
#include "Logging/logger.h"
#include "Calculations/Tensors.h"
#include "Object/object3d.h"

#include "Graphics/graphics.h"


//graphics matrix library
#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/type_ptr.hpp>
#include <glm/gtx/string_cast.hpp>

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

inline std::atomic running(true);

//WHENEVER EDITING world YOU MUST RUN worldMutex.lock() FIRST AND THEN WHEN YOUR DONE READING/WRITING VALUES USE worldMutex.unlock()
inline std::mutex worldMutex;
//inline World world;


//if the simulation is paused
inline std::atomic isPaused(true);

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
    // //object used for testing
    // auto* testObj = new object3d(world, 3, 2, -1, 2, 1, "Test Square");
    // testObj->setShape(0);
    // //set the given world array to have this value (there will only be one from main that will hold all the data)
    // world->push_back(testObj);


    auto* testObj2 = new object3d( world,0.0, 0, 0, 2, 1, "test object N");
    world->push_back(testObj2);
    // auto* testObj3 = new object3d(world, 2.0, 20, -3, 2, 1, "test object O");
    // world->push_back(testObj3);
    // auto* testObj4 = new object3d(200.0, 0, -3, 2, 1, "test object P");
    // auto* testObj5 = new object3d(50.0, 0, -3, 2, 1, "test object Q");
    // auto* testObj6 = new object3d(30.0, 0, -3, 2, 1, "test object R");
    // auto* testObj7 = new object3d(2.0, 60, -3, 2, 1, "test object S");
    // auto* testObj8 = new object3d(world, 2.0, 30, -3, 2, 1, "test object T");
    // auto* testObj9 = new object3d(world, 2.0, 0, -3, 2, 1, "test object U");
    // auto* testObj10 = new object3d(world, 2.0, 0, -20, 2, 1, "test object V");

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

//I moved world to GlobalVariables so I can use it in my other classes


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
