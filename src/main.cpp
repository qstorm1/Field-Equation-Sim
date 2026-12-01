#include "config.h"

//test symbol library   DOUBLE CHECK EVERYTHING WORKS ON LINUX
//this library has random seg faults for whatever the fuck reason idk
#include "configSym.h"

using expression = SymEngine::RCP<const SymEngine::Basic>;
using variable = SymEngine::RCP<const SymEngine::Symbol>;



static void initWorld(std::vector<object3d*> world);

//values that are edited in the main thread (Tensors and stuff are calculated here)
glm::vec3 cameraPos,cameraDirection,cameraUp;
//the world system uses a double buffering system
//world is either
inline std::vector<object3d*> world;


//argc represents the number of command line arguments and argv represents the arguments
int main(int argc, char *argv[])
{

    //set the qmi graphics api to be openGL
    QQuickWindow::setGraphicsApi(QSGRendererInterface::OpenGL);


    //initializes the gui based on the command line arguments
    const QGuiApplication app(argc, argv);

    //The engine responsible for handling .qml files
    QQmlApplicationEngine engine;

    //Connects the engine to the objectCreationFailed signal; when the engine fails, the objectCreationFailed signal is sent.
    //The &app is mostly just context so it can be ignored.
    //The llambda represents what will happen when this signal is received (it will exit).
    //Finally, the last value represents a flag for the signal is handled making sure the exit is run smoothly
    QObject::connect(&engine, &QQmlApplicationEngine::objectCreationFailed,
            &app, []()
            {QCoreApplication::exit(-1);
            },
            Qt::QueuedConnection);





    //setup the initial renderer stuff

    //TODO: set these to be the location saved to file
    //the position the camera is at
    cameraPos = glm::vec3(0.0f, 0.0f, 3.0f);
    //the direction vector of the camera
    cameraDirection = glm::vec3(0.0f, 0.0f, -1.0f);
    //the vector pointing up from the camera
    cameraUp = glm::vec3(0.0f, 1.0f, 0.0f);





    //readWorld();//TODO: reads the data from the world file and put it in starting world
    initWorld(world);


    //load the .qml file into the engine
    engine.loadFromModule("GravitationalLensingSimulationURI","Main");



    //begin the gui loop which will handle everything from now on
    return QGuiApplication::exec();

}




/**
 * Initialize the starter world to the param
 * @param world
 */
static void initWorld(std::vector<object3d*> world)
{
    //object used for testing
    object3d testObj = {(&world), 0, 0.5, 0, 2, 0.1, "test object M"};
    testObj.setShape(0);
    object3d testObj2 = {(&world), 2.0, 0, -3, 2, 1, "test object N"};

    //readWorld();//TODO: reads the data from the world file and put it in starting world
}



//
// void handleInput(GLFWwindow* window)
// {
//     //move forwardMoveExcel distance in the camera forward vector
//     if (glfwGetKey(window, GLFW_KEY_W)==GLFW_PRESS)
//         cameraPos+=(GlobalVariables::forwardMoveExcel * cameraDirection)*GlobalVariables::camSpeed;
//
//     //move forwardMoveExcel distance in the camera forward vector
//     if (glfwGetKey(window, GLFW_KEY_S)==GLFW_PRESS)
//         cameraPos-=(GlobalVariables::backwardMoveExcel*cameraDirection)*GlobalVariables::camSpeed;
//
//     if (glfwGetKey(window, GLFW_KEY_SPACE)==GLFW_PRESS)
//         cameraPos+=(GlobalVariables::yMoveExcel*cameraUp)*GlobalVariables::camSpeed;
//
//     if (glfwGetKey(window, GLFW_KEY_LEFT_SHIFT)==GLFW_PRESS || glfwGetKey(window, GLFW_KEY_RIGHT_SHIFT)==GLFW_PRESS)
//         cameraPos-= (GlobalVariables::yMoveExcel*cameraUp)*GlobalVariables::camSpeed;
//
//             //move sideMoveExcel distance in the camera Right vector
//     if (glfwGetKey(window, GLFW_KEY_A)==GLFW_PRESS)
//         cameraPos-=(GlobalVariables::sideMoveExcel*glm::cross(cameraDirection, cameraUp))*GlobalVariables::camSpeed;
//
//
//     //move sideMoveExcel distance in the camera Right vector
//     if (glfwGetKey(window, GLFW_KEY_D)==GLFW_PRESS)
//         cameraPos+=(GlobalVariables::sideMoveExcel*glm::cross(cameraDirection, cameraUp))*GlobalVariables::camSpeed;
//
//
//     std::cout << GlobalVariables::camSpeed << '\n';
// }


double deltaTime = 0.0f;
double lastFrame = 0.0f;

void runSimulationLoop(const shader* currentShader)
{
    constexpr double currentFrame = 1;//getTime()
    deltaTime=currentFrame-lastFrame;
    lastFrame=currentFrame;

    GlobalVariables::camSpeed = static_cast<float>(deltaTime)*5.0f;

    //handleInput(window);
    //runRenderLoop(currentShader);
}
