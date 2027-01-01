
#include "config.h"

//test symbol library   DOUBLE CHECK EVERYTHING WORKS ON LINUX
//this library has random seg faults for whatever the fuck reason idk
#include <QOpenGLContext>
#include <thread>

#include <QGuiApplication>
#include <QQmlApplicationEngine>
#include <QQuickStyle>

#include "configSym.h"
#include "symengine/polys/msymenginepoly.h"
#include "Calculations/MetricCalculator.h"

using expression = SymEngine::RCP<const SymEngine::Basic>;
using variable = SymEngine::RCP<const SymEngine::Symbol>;


void mainThread();


//argc represents the number of command line arguments and argv represents the arguments
int main(int argc, char *argv[])
{

    //set the qmi graphics api to be openGL
    QQuickWindow::setGraphicsApi(QSGRendererInterface::OpenGL);
    QQuickStyle::setStyle("Basic");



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




    //readWorld();//TODO: reads the data from the world file and put it in starting world

    worldMutex.lock();
    initWorld(&world);
    worldMutex.unlock();




    //start the primary loop thread
    std::thread mainLoop(mainThread);

    mainLoop.detach();


    //load the .qml file into the engine
    engine.loadFromModule("GravitationalLensingSimulationURI","Main");



    //begin the gui loop which will handle everything from now on
    QGuiApplication::exec();

    //the code that happens after the gui loop

    //clear world from memory
    onClose();



}





/**
 * Everything that isn't rendering or user input happens on this function
 */
void mainThread(){
    constexpr auto frameTime = std::chrono::milliseconds(20);
    auto nextTick = std::chrono::steady_clock::now()+frameTime;
    while (running)
    {

        if (!isPaused)
        {
            worldMutex.lock();
            for (object3d* obj: world)
            {
                //acceleration with geodesic equation
                //ToDo probably has a bug in it and need to test
                //FIX YOUR OBJECT RENDER AND LET ME TELEPORT THE CAMERA PLS
                obj->calculateCoordinateAcceleration(obj->detectMetric(), ct, x, y, z);
                glm::vec3 vel = obj->getVel()+obj->getCoordinateAcceleration();
                std::cout << '\n' << obj->getCoordinateAcceleration()[0] << ' ' <<  obj->getCoordinateAcceleration()[1] << ' ' << obj->getCoordinateAcceleration()[2] <<'\n';
                obj->setVel(vel[0], vel[1], vel[2]);

                obj->setPos(world,obj->getPos()+obj->getVel(),obj->getRadius());
            }
            worldMutex.unlock();

        }

        //I DIDNT MOVE UR CODE BUT IF U WANT TO DO TESTING DO IT AFTER isPaused

        std::this_thread::sleep_until(nextTick);


        //in case it goes overtime
        if (auto now = std::chrono::steady_clock::now(); nextTick <= now)
        {
            nextTick = now+frameTime;
        }



        //CURRENTLY FOR TESTING PURPOSES. REMOVE DURING ACTUAL RUNTIME CALCULATIONS
        if (bool test = false)
        {

            std::cout << "Welcome to the new location of my testing lab!" << '\n';

            auto* o = new object3d{&world, 100, 100, 100, 10000, 10};
            world.push_back(o);
            auto* p = new object3d{&world, 100, 100, 1000, 1, 50, "test 4vel", 128, 0, 123456};
            world.push_back(p);
            //o.setPos(world, 100, 100, 100, 1000);
            //std::cout << o.isOverlapping(p) << '\n';

            auto plan = MetricCalculator::planGrid(world, 16);
            Tensor4 metric   = MetricCalculator::weakFieldMetric(world, x, y, z, "Minkowski", plan.smoothing);
            Tensor4 EMT      = Tensor4::getEnergyMomentumTensor(metric, x, y, z, plan.smoothing);
            Tensor4 Einstein = Tensor4::getEinsteinTensor(metric, EMT);
            MetricCalculator::Settings S = plan.settings;  S.initialData = metric;
            auto result = MetricCalculator::solve(Einstein, ct, x, y, z, S);

            for (object3d* O : world) {
                Tensor4 g = MetricCalculator::metricAroundBody(result, *O, ct, x, y, z, plan.smoothing);
                g.printTensor();
                O->calculateCoordinateAcceleration(g, ct, x, y, z);
                auto accl = O->getCoordinateAcceleration();
                std::cout << accl[0] << ' ' << accl[1] << ' ' << accl[2] << '\n';
            }






            // o->~object3d();
            // p->~object3d();
            //
            // //ToDo: figure out why uncommenting both seg faults
            // delete o;
            // delete p;


            return;
        }


        /*


        DEPRICATED SYSTEM

        update world values
        update settings based on inputted updates
        update renderer only settings
        currently the plan is for the renderer to read the world through a mutex but eventually I want this system:
        there is a "changelog" that connects object id to it's position.
        the renderer will take the previous frame, and the next frame, and will linearly interpolate the object based on the previous frames frame rate
        Whenever an object is created, it updates the render thread and main threads world objects.
        in the synchronize() it will
        a


        thread one gui
        no data received
        data sent (main):
            updated settings
            new user positions (will handle frame rate based movement inside)
            new camera positions (will handle frame rate based movement inside)
            object creation and deletion calls()

        thread two renderer
        data received:
            updates to object creation/deleting
            updates to object positions
            updates to camera movement and user position
            updates to settings: FOV, Speed, Frame rate etc
        no data sent

        thread three main
        data received:

        data sent:
            new object positions
            some set of lines or equation to render?



        future updates:
        in thread two linear interpolation

        */
    }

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
//
// void runSimulationLoop(const shader* currentShader)
// {
//     constexpr double currentFrame = 1;//getTime()
//     deltaTime=currentFrame-lastFrame;
//     lastFrame=currentFrame;
//
//     GlobalVariables::camSpeed = static_cast<float>(deltaTime)*5.0f;
//
//     //handleInput(window);
//     //runRenderLoop(currentShader);
// }
