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

inline std::atomic<bool> running(false);
inline World world;
/**
 * Initialize the starter world to the param
 * Makes the world contains an object
 * @param world
 */
static void initWorld(World world)
{
    //object used for testing
    auto* testObj = new object3d(&world, 0, 0.5, 0, 2, 0.1, "test object M");
    testObj->setShape(0);
    auto* testObj2 = new object3d(&world, 2.0, 0, -3, 2, 1, "test object N");

    //readWorld();//TODO: reads the data from the world file and put it in starting world
}


static void deleteWorld(World world)
{
    for (const object3d* obj : world)
    {
        delete obj;
    }
}

/**
 * Code that is run when the gui exits
 */
static void onClose()
{
    deleteWorld(world);
}