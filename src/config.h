#pragma once

//include our own headers
#include "Logging/logger.h"
#include "Calculations/Tensors.h"
#include "Object/object3d.h"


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



static void initWorld(std::vector<object3d*> world);
inline std::vector<object3d*> world;