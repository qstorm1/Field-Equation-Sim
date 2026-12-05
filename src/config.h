
#pragma once

#define GLM_ENABLE_EXPERIMENTAL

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
#include <glm/gtx/string_cast.hpp>


//std library
#include <iostream>
#include <string>
#include <fstream>
#include <ctime>
#include <sstream>
#include <vector>


//I moved world to GlobalVariables so I can use it in my other classes

void runSimulationLoop(GLFWwindow* window, const shader* currentShader);