#pragma once

//include our own headers
#include "Logging/logger.h"
#include "Object/object3d.h"
#include "Graphics/graphics.h"
#include "GlobalVariables.h"
#include "Shader/shader.h"
#include "Calculations/Tensors.h"


//include graphics library
#include <glad/glad.h>
#include <GLFW/glfw3.h>

//graphics matrix library
#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/type_ptr.hpp>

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


inline std::vector<object3d*> world;

void runSimulationLoop(GLFWwindow* window, const shader* currentShader);