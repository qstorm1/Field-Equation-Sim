
#include "WorldRenderer.h"
#include <QOpenGLFunctions_3_3_Core>
#include <QQuickOpenGLUtils>



using World = std::vector<object3d*>;





//make this an object that represents a buffer. this buffer contains all of the openGL info
class renderer : public QQuickFramebufferObject::Renderer
{

public:

    bool isInit = false;

    renderer()
    {
        //check if OpenGL is currently loaded (I think)
        if (const QOpenGLContext *context = QOpenGLContext::currentContext(); !context)
        {
            qFatal("Failed to create OpenGL context");
        }

        //load glad for OpenGL
        int check = gladLoadGLLoader([](const char* name)
        {
            return reinterpret_cast<void*>(QOpenGLContext::currentContext()->getProcAddress(name));
        });

        currentShader = new shader(SHADER_DIR "vertex-shader", SHADER_DIR "fragment-shader");

        // if (!QOpenGLFunctions_3_3_Core::initializeOpenGLFunctions())
        // {
        //     qFatal("Failed to initialize OpenGL functions");
        // }
        glPolygonMode(GL_FRONT_AND_BACK, GL_FILL);
    }

    //TODO
    void changeCurrentShader();


    //handle onresize
    QOpenGLFramebufferObject *createFramebufferObject(const QSize &size) override
    {
        settingsMutexR.lock();
        GlobalVariables::aspectRatio = static_cast<float>(size.width()) / static_cast<float>(size.height());
        settingsMutexR.unlock();
        return new QOpenGLFramebufferObject(size.width(), size.height());
    }

    //run when the gui thread and render thread are synchronized (for communicating between user interface and renderer)
    //remember gui thread = QML code and render thread is the openGL code
    void synchronize(QQuickFramebufferObject* thing) override
    {

    }

    /**
     * checks if the main thread has updated the world values, (basically once the tensor calculations are done)
     */
    static void checkWorldUpdate()
    {

    }

    //ran every tick in the rendering thread
    void render() override
    {
        if (!isInit)
        {
            //testInit();
            setUpVertices();
            isInit=true;
        }
        //wait for the world to be available before rendering
        //update gl in case of screen resize
        //the framebufferObject is the frame being rendered
        glViewport(0,0,framebufferObject()->width(),framebufferObject()->height());



        //using the now updated data, we render the data from world in config.h and make sure no other threads are accessing it at the time.
        //this technically means the main thread can't update values until the rendering of this frame is done, so we have to make sure the render fps is lower
        renderFrame();
        //testRenderFrame();

        QQuickOpenGLUtils::resetOpenGLState();
        //render next frame
        update();
    }

    /**
     * turns the objects posistions into spheres and calculates the vao's for them (a thing that handles rendering)
     *
     * @return
     */



    static int setUpVertices()
    {


        //*many of these comments are @qstorm's interpretation and could possibly be wrong



        //Mid-Poly Sphere



        //A Vertex Array (VAO) it is the super array that handles all the type's of shader. This specific one is just for triangles

        //assign the specific ID that turns this int into a unique buffer
        glGenVertexArrays(1, &sphereVAO);



        //A vertex buffer (VBO) is a list of vertex's that we then send to the gpu to do it's calculations
        //it is used to manage the graphics cards memory which is able to store large numbers of vertex


        //assign a specific ID that turns this int into a unique buffer
        glGenBuffers(1, &sphereVBO);



        //EBO's are used to handle indices (lines connecting vertexes)
        //glGenBuffers(1, &EBO);


        //tells openGL that we want to use this VAO
        glBindVertexArray(sphereVAO);



        //set openGL's vertex buffer to be VBO (or maybe whatever VAO is currently bound?).
        //GL_ARRAY_BUFFER just means it will send an array as a buffer
        //this means the graphics card will need to deal with an array when it gets the data
        glBindBuffer(GL_ARRAY_BUFFER, sphereVBO);



        //glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, EBO);



        //TODO: make less and more poly spheres
        //unit sphere
        //currently there are a dummy set of coordinates given the objectPositions vector will return a single object with position (0,0,0)
        //it's coordinates of (0,0,0) will turn into these coordinates (A square centered around whatever the point is) ->
        const std::vector<float> vecCirc = generateSphere(1,35,35);
        float sphere[vecCirc.size()];
        for (int i = 0; i < vecCirc.size(); i++)
        {
            sphere[i] = vecCirc[i];
        }
        numbOfTrianglesSphere=vecCirc.size()/3;




        //sends the data that is set in the VBO to the GPU
        //change whatever the GL_ARRAY_BUFFER is (the VBO in the main function) to a buffer with our vertices
        //GL_STATIC_DRAW is a configuration given to the graphics card that says the data(testVertices) will only be set once and used a bunch
        //we will likely switch to GL_DYNAMIC_DRAW because we'll be using objects who's coordinates are moving
        glBufferData(GL_ARRAY_BUFFER, static_cast<GLsizeiptr>(sizeof(sphere)), sphere, GL_STATIC_DRAW);




        //glBufferData(GL_ELEMENT_ARRAY_BUFFER, sizeof(indices), indices, GL_STATIC_DRAW);



        //tells openGL how to interpret the value from the VBO
        //VBO definition in setupShaders()
        //we assume the VBO is a long set of memory clumped together
        //the first value is related to vertexShaderSource in graphics.h. it specifies that we want to set the aPos to be whatever the input is
        //the second value states how many items we want for every aPos (x,y,z is 3 items total so 3)
        //the third represents what the type of the items inside the value is (float)
        //the fourth is weather we should normalize the point (ex: screen space = 500-500 , openGL space = 0.5,0.2 (not to scale))
        //the fifth is the distance in memory before making a new aPos
        //the sixth is the offset, meaning the memory distance from the start of the VBO
        glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 3 * sizeof(float), static_cast<void*>(nullptr));

        //Enables the VBO located at index 0 of the VAO (makes the shader we just set turn on)
        glEnableVertexAttribArray(0);


        //unbind buffers
        glBindBuffer(GL_ARRAY_BUFFER, 0);//this is allowed because we already have the VBO saved to the VOA
        glBindVertexArray(0);














        //setup for square (square's used for testing with multiple objects, likely remove in future updates)
        glGenVertexArrays(1, &squareVAO);
        glGenBuffers(1, &squareVBO);
        glBindVertexArray(squareVAO);

        glBindBuffer(GL_ARRAY_BUFFER, squareVBO);

        //unit square
        constexpr float square[] = {
            -0.5f, -0.5f, -0.5f,  0.0f, 0.0f,
             0.5f, -0.5f, -0.5f,  1.0f, 0.0f,
             0.5f,  0.5f, -0.5f,  1.0f, 1.0f,
             0.5f,  0.5f, -0.5f,  1.0f, 1.0f,
            -0.5f,  0.5f, -0.5f,  0.0f, 1.0f,
            -0.5f, -0.5f, -0.5f,  0.0f, 0.0f,

            -0.5f, -0.5f,  0.5f,  0.0f, 0.0f,
             0.5f, -0.5f,  0.5f,  1.0f, 0.0f,
             0.5f,  0.5f,  0.5f,  1.0f, 1.0f,
             0.5f,  0.5f,  0.5f,  1.0f, 1.0f,
            -0.5f,  0.5f,  0.5f,  0.0f, 1.0f,
            -0.5f, -0.5f,  0.5f,  0.0f, 0.0f,

            -0.5f,  0.5f,  0.5f,  1.0f, 0.0f,
            -0.5f,  0.5f, -0.5f,  1.0f, 1.0f,
            -0.5f, -0.5f, -0.5f,  0.0f, 1.0f,
            -0.5f, -0.5f, -0.5f,  0.0f, 1.0f,
            -0.5f, -0.5f,  0.5f,  0.0f, 0.0f,
            -0.5f,  0.5f,  0.5f,  1.0f, 0.0f,

             0.5f,  0.5f,  0.5f,  1.0f, 0.0f,
             0.5f,  0.5f, -0.5f,  1.0f, 1.0f,
             0.5f, -0.5f, -0.5f,  0.0f, 1.0f,
             0.5f, -0.5f, -0.5f,  0.0f, 1.0f,
             0.5f, -0.5f,  0.5f,  0.0f, 0.0f,
             0.5f,  0.5f,  0.5f,  1.0f, 0.0f,

            -0.5f, -0.5f, -0.5f,  0.0f, 1.0f,
             0.5f, -0.5f, -0.5f,  1.0f, 1.0f,
             0.5f, -0.5f,  0.5f,  1.0f, 0.0f,
             0.5f, -0.5f,  0.5f,  1.0f, 0.0f,
            -0.5f, -0.5f,  0.5f,  0.0f, 0.0f,
            -0.5f, -0.5f, -0.5f,  0.0f, 1.0f,

            -0.5f,  0.5f, -0.5f,  0.0f, 1.0f,
             0.5f,  0.5f, -0.5f,  1.0f, 1.0f,
             0.5f,  0.5f,  0.5f,  1.0f, 0.0f,
             0.5f,  0.5f,  0.5f,  1.0f, 0.0f,
            -0.5f,  0.5f,  0.5f,  0.0f, 0.0f,
            -0.5f,  0.5f, -0.5f,  0.0f, 1.0f
        };

        glBufferData(GL_ARRAY_BUFFER, sizeof(square), square, GL_STATIC_DRAW);
        glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 5 * sizeof(float), static_cast<void*>(nullptr));

        //Enables the VBO located at index 0 of the VAO (makes the shader we just set turn on)
        glEnableVertexAttribArray(0);


        //unbind buffers
        glBindBuffer(GL_ARRAY_BUFFER, 0);//this is allowed because we already have the VBO saved to the VOA
        glBindVertexArray(0);















        //set wireframe mode
        //glPolygonMode(GL_FRONT_AND_BACK, GL_LINE);



        //z-depth test (ask q if u want to know)
        glEnable(GL_DEPTH_TEST);

        return 0;

    //     {
    //     objectPos.x+0.5f, objectPos.y+0.5f, objectPos.z, // top right
    //     objectPos.x+0.5f, objectPos.y-0.5f, objectPos.z, // bottom right
    //     objectPos.x-0.5f, objectPos.y-0.5f, objectPos.z, // bottom left
    //     objectPos.x-0.5f, objectPos.y+0.5f, objectPos.z  // top left
    // };

    // const unsigned int indices[] = {  // note that we start from 0!
    //     0, 1, 3,  // first Triangle
    //     1, 2, 3   // second Triangle
    // };
    }








    static void renderFrame()
    {
        //this sets the background color used when clearing
        glClearColor(0.0f, 0.0f, 0.0f, 0.5f);
        //this clears the color
        glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);





        currentShader->use();


        //current time
        //const float time = QTime::currentTime().msecsSinceStartOfDay();//glfwGetTime();
        // float greenness = sin(time)/4.0f+0.5f;
        // int vertexColorLocation = glGetUniformLocation(currentShader->shaderProgram, "primaryColor");
        // glUniform4f(vertexColorLocation, 0.0f, greenness, 0.0f, 1.0f);




        //Moves all the stuff to where the camera is, this is done using the magic lookAt matrix which I have already done the math for in other projects.
        //The first is the position vector (where the camera is) the second is where the camera is looking at, and the third is where the camera's up direction is.
        auto transView = glm::mat4(1.0f);


        //all settings need to have mutexes
        cameraMutex.lock();
        //transView = glm::translate(transView, glm::vec3(0.0f, 0.0f, -3.0f));
        transView = glm::lookAt(cameraPos, cameraPos+cameraFront, cameraUp);
        cameraMutex.unlock();

        settingsMutexR.lock();
        //TODO: add mutex to this and add setting menu stuff for it 2
        //This makes far things smaller and large things larger. Also normalizes points for us :D
        auto transProjection = glm::perspective(glm::radians(fOV.getValue()), GlobalVariables::aspectRatio, zNear.getValue(),zFar.getValue());
        settingsMutexR.unlock();




        //set the matrix values in the shader to be whatever these values are
        glUniformMatrix4fv(currentShader->getUniform("view"),1,GL_FALSE, glm::value_ptr(transView));
        glUniformMatrix4fv(currentShader->getUniform("projection"),1,GL_FALSE, glm::value_ptr(transProjection));


        worldMutex.lock();

        //loop through each object and render them
        for (const object3d* objectPos : world)
        {
            if (objectPos == nullptr)
                continue;

            //tells openGL to pull the data from the VAO inputted
            if (const int s = objectPos->getShape(); s==1 || s==2 || s==3)
            {
                glBindVertexArray(sphereVAO);
            }
            else
            {
                glBindVertexArray(squareVAO);
            }



            const double radius = objectPos->getRadius();


            //This matrix is responsible from moving objects at (0,0,0) to their correct positions in 3D space.
            //For instance, if you want to rotate an object around it's center, you need to make sure the object
            //is centered around (0,0,0) before rotating. Then you can move the object to it's position in 3D space.
            auto transLocal = glm::mat4(1.0f);
            //first value = matrix we want to transform, second value = angle change, third value = which axis to transform about
            transLocal = glm::scale(transLocal, glm::vec3(radius, radius, radius));
            transLocal = glm::translate(transLocal, objectPos->getPos());

            //transLocal = glm::rotate(transLocal, glm::radians(static_cast<float>(time)*20.0f), glm::vec3(1.0f, 0.0f, 0.0f));
            //transLocal = glm::rotate(transLocal, glm::radians(static_cast<float>(time)*5.0f), glm::vec3(0.0f, 0.0f, 1.0f));



            //set the matrix values in the shader to be whatever these values are
            glUniformMatrix4fv(currentShader->getUniform("local"),1,GL_FALSE, glm::value_ptr(transLocal));


            //idk what this comment is
            //the first element states where in the current VBO we want to start with and the second states how many we want to draw

            //draw 6 triangles??? this is related to the EBO or whatever it's called.
            //glDrawElements(GL_TRIANGLES, 6, GL_UNSIGNED_INT, nullptr);

            if (const int s = objectPos->getShape(); s==1 || s==2 || s==3)
            {
                //draw the triangles on the screen
                glDrawArrays(GL_TRIANGLES, 0, static_cast<GLsizei>(numbOfTrianglesSphere));
            }
            else
            {
                glDrawArrays(GL_TRIANGLES,0,36);
            }



        }
        worldMutex.unlock();
    }













private:
    /**
    * Test values copied from learnopengl.com
    */


    // set up vertex data (and buffer(s)) and configure vertex attributes
    // ------------------------------------------------------------------

    unsigned int VBOO = 0, VAOO = 0, EBOO = 0;
    const char *vertexShaderSourcee = "#version 330 core\n"
        "layout (location = 0) in vec3 aPos;\n"
        "void main()\n"
        "{\n"
        "   gl_Position = vec4(aPos.x, aPos.y, aPos.z, 1.0);\n"
        "}\0";
    const char *fragmentShaderSourcee = "#version 330 core\n"
        "out vec4 FragColor;\n"
        "void main()\n"
        "{\n"
        "   FragColor = vec4(1.0f, 0.5f, 0.2f, 1.0f);\n"
        "}\n\0";

    unsigned int shaderProgramm=0;


    /**
     * Coppied from learnopengl.com to be used as dummy code
     */
    void testInit()
    {
        float verticess[] = {
            0.5f,  0.5f, 0.0f,  // top right
            0.5f, -0.5f, 0.0f,  // bottom right
           -0.5f, -0.5f, 0.0f,  // bottom left
           -0.5f,  0.5f, 0.0f   // top left
       };
        unsigned int indicess[] = {  // note that we start from 0!
            0, 1, 3,  // first Triangle
            1, 2, 3   // second Triangle
        };

        unsigned int vertexShader = glCreateShader(GL_VERTEX_SHADER);
        glShaderSource(vertexShader, 1, &vertexShaderSourcee, NULL);
        glCompileShader(vertexShader);
        // check for shader compile errors
        int success;
        char infoLog[512];
        glGetShaderiv(vertexShader, GL_COMPILE_STATUS, &success);
        if (!success)
        {
            glGetShaderInfoLog(vertexShader, 512, NULL, infoLog);
            std::cout << "ERROR::SHADER::VERTEX::COMPILATION_FAILED\n" << infoLog << std::endl;
        }
        // fragment shader
        unsigned int fragmentShader = glCreateShader(GL_FRAGMENT_SHADER);
        glShaderSource(fragmentShader, 1, &fragmentShaderSourcee, NULL);
        glCompileShader(fragmentShader);
        // check for shader compile errors
        glGetShaderiv(fragmentShader, GL_COMPILE_STATUS, &success);
        if (!success)
        {
            glGetShaderInfoLog(fragmentShader, 512, NULL, infoLog);
            std::cout << "ERROR::SHADER::FRAGMENT::COMPILATION_FAILED\n" << infoLog << std::endl;
        }
        // link shaders
        shaderProgramm = glCreateProgram();
        glAttachShader(shaderProgramm, vertexShader);
        glAttachShader(shaderProgramm, fragmentShader);
        glLinkProgram(shaderProgramm);
        // check for linking errors
        glGetProgramiv(shaderProgramm, GL_LINK_STATUS, &success);
        if (!success) {
            glGetProgramInfoLog(shaderProgramm, 512, NULL, infoLog);
            std::cout << "ERROR::SHADER::PROGRAM::LINKING_FAILED\n" << infoLog << std::endl;
        }
        // glDeleteShader(vertexShader);
        // glDeleteShader(fragmentShader);


        glGenVertexArrays(1, &VAOO);
        glGenBuffers(1, &VBOO);
        glGenBuffers(1, &EBOO);
        // bind the Vertex Array Object first, then bind and set vertex buffer(s), and then configure vertex attributes(s).
        glBindVertexArray(VAOO);

        glBindBuffer(GL_ARRAY_BUFFER, VBOO);
        glBufferData(GL_ARRAY_BUFFER, sizeof(verticess), verticess, GL_STATIC_DRAW);

        glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, EBOO);
        glBufferData(GL_ELEMENT_ARRAY_BUFFER, sizeof(indicess), indicess, GL_STATIC_DRAW);

        glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 3 * sizeof(float), (void*)0);
        glEnableVertexAttribArray(0);

        // note that this is allowed, the call to glVertexAttribPointer registered VBO as the vertex attribute's bound vertex buffer object so afterwards we can safely unbind
        glBindBuffer(GL_ARRAY_BUFFER, 0);

        // remember: do NOT unbind the EBO while a VAO is active as the bound element buffer object IS stored in the VAO; keep the EBO bound.
        //glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, 0);

        // You can unbind the VAO afterwards so other VAO calls won't accidentally modify this VAO, but this rarely happens. Modifying other
        // VAOs requires a call to glBindVertexArray anyways so we generally don't unbind VAOs (nor VBOs) when it's not directly necessary.
        glBindVertexArray(0);
    }

    /**
    * Coppied from learnopengl.com to be used as dummy code
    */
    void testRenderFrame() const
    {
        //processInput(window);

        //render
        //------
        glClearColor(0.2f, 0.3f, 0.3f, 1.0f);
        glClear(GL_COLOR_BUFFER_BIT);

        // // draw our first triangle
        glUseProgram(shaderProgramm);
        glBindVertexArray(VAOO); // seeing as we only have a single VAO there's no need to bind it every time, but we'll do so to keep things a bit more organized
        glDrawElements(GL_TRIANGLES, 6, GL_UNSIGNED_INT, 0);
    }



};


QQuickFramebufferObject::Renderer *WorldRenderer::createRenderer() const
{
    return new renderer;
}