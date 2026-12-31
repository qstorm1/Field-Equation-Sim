cmake_minimum_required(VERSION 3.15.0)
project(Gravitational_Lensing_Simulation)#the name of the project
set(CMAKE_POLICY_VERSION_MINIMUM 3.5)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)


#finds these packages on the computer
find_package(OpenGL REQUIRED)
find_package(Qt6 REQUIRED COMPONENTS Quick QuickControls2)
message(STATUS "Using Qt ${Qt6_VERSION} from ${Qt6_DIR}")#for bug testing

include(FetchContent)

# ---- SymEngine (symbolic math) ----
#I HATE cmake
FetchContent_Declare(
        boost_headers
        URL https://github.com/boostorg/boost/releases/download/boost-1.86.0/boost-1.86.0-b2-nodocs.tar.xz
        SOURCE_SUBDIR do_not_build_boost
)
FetchContent_MakeAvailable(boost_headers)
set(Boost_INCLUDE_DIR "${boost_headers_SOURCE_DIR}" CACHE PATH "" FORCE)
set(BOOST_ROOT "${boost_headers_SOURCE_DIR}" CACHE PATH "" FORCE)

# SymEngine itself
set(INTEGER_CLASS "boostmp" CACHE STRING "" FORCE)
set(WITH_SYMENGINE_RCP ON CACHE BOOL "" FORCE)
set(BUILD_TESTS OFF CACHE BOOL "" FORCE)
set(BUILD_BENCHMARKS OFF CACHE BOOL "" FORCE)
set(BUILD_SHARED_LIBS OFF CACHE BOOL "" FORCE)

FetchContent_Declare(
        symengine
        GIT_REPOSITORY https://github.com/symengine/symengine.git
        GIT_TAG v0.14.0
        GIT_SHALLOW TRUE
)
FetchContent_MakeAvailable(symengine)








#linux only management
if(UNIX AND NOT APPLE)


    #tells cmake where to find the library
    FetchContent_Declare(
            glad
            GIT_REPOSITORY https://github.com/Dav1dde/glad.git
            GIT_TAG
    )
    FetchContent_Declare(
            glm
            GIT_REPOSITORY https://github.com/g-truc/glm.git
            GIT_TAG
    )
    #download the library
    FetchContent_MakeAvailable(glad glm)




    #setup the qt settings for the project in 6.4
    qt_standard_project_setup(REQUIRES 6.5)

    #puts all the .cpp files into a single executable after building (use qt_ at the start because it's a qt executable
    qt_add_executable(Gravitational_Lensing_Simulation
            src/main.cpp
            src/Shader/shader.cpp
            src/Shader/shader.h
            src/Calculations/TensorMath.h
            src/Calculations/Tensor4.cpp
            src/Object/object3d.cpp
    )

    target_include_directories(Gravitational_Lensing_Simulation PRIVATE
            ${CMAKE_CURRENT_SOURCE_DIR}/src/Graphics
    )

    #define and build the .qml stuff
    qt_add_qml_module(Gravitational_Lensing_Simulation
            URI "GravitationalLensingSimulationURI"
            VERSION 1.0
            QML_FILES
                src/QML/Main.qml
            SOURCES
                src/Graphics/WorldRenderer.h
                src/Graphics/WorldRenderer.cpp
            RESOURCES
                assets/gui/create-new-object-icon.png
                assets/gui/settings-icon.png
                assets/gui/play-button-icon.png
                assets/gui/pause-button-icon.png
                assets/gui/crosshair.png

    )


    #imports the libraries into the project so that we can use them in like #include and stuff
    target_link_libraries(Gravitational_Lensing_Simulation PUBLIC
            glad
            OpenGL::GL
            glm::glm
            Qt6::Core
            Qt6::Gui
            Qt6::Qml
            Qt6::Quick
            Qt6::QuickControls2
            Qt6::OpenGL
            #DOUBLE CHECK THIS WORKS PROPERLY ON LINUX
            symengine

    )

    target_compile_options(Gravitational_Lensing_Simulation PRIVATE
            -include glad/glad.h
    )








    #got this from AI (CMake has trash documentation :/)
    #handles the compressing into .deb
    #TODO: understand wtf is going on in this .deb converter

#    install(TARGETS Gravitational_Lensing_Simulation
#            RUNTIME DESTINATION bin
#            COMPONENT app)

#    set(CPACK_DEB_COMPONENT_INSTALL ON)
#    set(CPACK_COMPONENTS_ALL app)
#    set(CPACK_DEBIAN_APP_FILE_NAME DEB-DEFAULT)
#    set(CPACK_DEBIAN_APP_PACKAGE_NAME "gravitational-lensing-simulation")
#    set(CPACK_GENERATOR "DEB")
#    set(CPACK_PACKAGE_NAME "gravitational-lensing-simulation")
#    set(CPACK_PACKAGE_VERSION "0.1.1")
#    set(CPACK_PACKAGE_CONTACT "Qstorm don't email")
#    set(CPACK_PACKAGE_DESCRIPTION_SUMMARY "Gravitational lensing simulation")
#    set(CPACK_DEBIAN_PACKAGE_MAINTAINER "Qstorm don't email")
#    set(CPACK_DEBIAN_PACKAGE_SECTION "science")
#    set(CPACK_DEBIAN_FILE_NAME DEB-DEFAULT)
#    set(CPACK_DEBIAN_PACKAGE_SHLIBDEPS ON)  # auto-detect runtime deps (needs dpkg-shlibdeps)
#    include(CPack)







    

elseif(WIN32 OR WIN64)


    cmake_minimum_required(VERSION 3.16)
    project(Gravitational_Lensing_Simulation LANGUAGES CXX C)

    set(CMAKE_CXX_STANDARD 20)

    # Find Qt6 on Windows
    find_package(Qt6 REQUIRED COMPONENTS Core Gui Qml Quick QuickControls2 OpenGL)
    qt_standard_project_setup(REQUIRES 6.12.1)

    qt_add_executable(Gravitational_Lensing_Simulation
            src/main.cpp
            src/Shader/shader.cpp
            src/Shader/shader.h
            dependencies/windows/glad/glad.c
            src/Calculations/TensorMath.h
            src/Graphics/WorldRenderer.cpp
            src/Graphics/WorldRenderer.h
            src/Calculations/Tensor4.cpp
            src/Object/object3d.cpp
    )

    target_include_directories(Gravitational_Lensing_Simulation PRIVATE
            dependencies/windows
            ${CMAKE_CURRENT_SOURCE_DIR}/src/Graphics
    )

    # Build QML module
    qt_add_qml_module(Gravitational_Lensing_Simulation
            URI "GravitationalLensingSimulationURI"
            VERSION 1.0
            QML_FILES
            src/QML/Main.qml
            SOURCES
            src/Graphics/WorldRenderer.h
            src/Graphics/WorldRenderer.cpp
            RESOURCES
            assets/gui/create-new-object-icon.png
            assets/gui/settings-icon.png
            assets/gui/play-button-icon.png
            assets/gui/pause-button-icon.png
            assets/gui/crosshair.png
    )

    target_link_libraries(Gravitational_Lensing_Simulation PUBLIC
            ${CMAKE_SOURCE_DIR}/dependencies/windows/GLFW/libglfw3.a
            opengl32
            symengine
            Qt6::Core
            Qt6::Gui
            Qt6::Qml
            Qt6::Quick
            Qt6::QuickControls2
            Qt6::OpenGL
    )

    target_compile_options(Gravitational_Lensing_Simulation PRIVATE
            -include glad/glad.h
    )

    #builds to build folder
    set_target_properties(Gravitational_Lensing_Simulation PROPERTIES
            RUNTIME_OUTPUT_DIRECTORY "${CMAKE_SOURCE_DIR}/build/windows")

endif ()

target_include_directories(Gravitational_Lensing_Simulation PRIVATE
        ${symengine_SOURCE_DIR}
        ${symengine_BINARY_DIR}
        ${boost_headers_SOURCE_DIR})

#The location of the shader folder
target_compile_definitions(Gravitational_Lensing_Simulation PRIVATE SHADER_DIR="${CMAKE_SOURCE_DIR}/src/Shader/shaders/")
