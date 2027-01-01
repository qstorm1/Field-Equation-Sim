/*  OBJECT CLASS STRUCTURE
 *  So far the main differences are a different obj file being rendered (for visual purposes)
 *
 *  Object
 *  ->Black Hole
 *  ->Neutron Star
 *  ->Galaxy
 *  ->Star
 *  ->Planet
 *      ->Mercury, Venus, Earth, ... (+ more if we want)
 *  ->Other
 */

#pragma once




#include <cmath>
#include <format>

#include <string>
#include <stdexcept>
#include <utility>
#include <map>
#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/type_ptr.hpp>
#include <array>
#include <vector>
#include <limits>
#include "../configSym.h"
//#include "../GlobalVariables.h"

#include "src/Logging/logger.h"

class Tensor4;
using expression = SymEngine::RCP<const SymEngine::Basic>;
using variable = SymEngine::RCP<const SymEngine::Symbol>;


constexpr int c = 299792458;
constexpr double G = 6.6743e-11;
constexpr double pi = 3.14159265;
constexpr double lambda = 1.1e-52;



class object3d {
    //track object ID in case we need that or something
    static inline unsigned int totalIDs = 0;
    //tracks current ID's of each object

    //lowkey might not need this
    static inline double MinX, MaxX, MinY, MaxY, MinZ, MaxZ;

    //need min radius to determine cell size
    static inline double rMin;


    //declare attributes
    double x, y, z, mass, radius;   //METERS, METERS, METERS, KILOGRAMS, METERS FOR NOW
    double Vx, Vy, Vz;      //coordinate velocities
    //coordinate accelerations. defaulted to 0 until updated with the geodesic equation
    double aX = 0;
    double aY = 0;
    double aZ = 0;

    unsigned int id;


    /**
     *What shape is rendered:
     *  0 = cube
     *  1 = low-polygon sphere
     *  2 = mid-polygon sphere
     *  3 = high-polygon sphere
     *  TODO: make polygon's a setting
    **/
    int renderType=2;
    //int color=0;

    //Only used for destructor due to it being kinda risky, I think
    //tbh I might research if this is the best way to do this because
    //I might not even need the vectors for world in the heads of the functions
    std::vector<object3d*>* worldPTR;



public:


    std::string name;
    //constructor with default params using an initializer list
    object3d( std::vector<object3d*>* world,
            double x = 0, double y = 0, double z = 0,
            double mass = 1, double radius = 1, std::string name = "Unnamed",
            double Vx = 0, double Vy = 0, double Vz = 0);

    //normal functions

    void calculateCoordinateAcceleration(const Tensor4 &metric, const variable& C1, const variable &C2, const variable &C3, const variable &C4);

    [[nodiscard]] std::array<expression, 4> getFourVelocity(const Tensor4 &metric) const;

    //calculates euclidian distance
    [[nodiscard]] double calculateDistance(const object3d &other) const;

    //return a distance vector from this to other

    [[nodiscard]] glm::vec3 calculateDistanceVector(const object3d &other) const;

    //gets magnitude of newtonian force
    [[nodiscard]] double calculateNewtonForceMagnitude(const object3d &other) const;

    //return a force vector to another object
    [[nodiscard]] glm::vec3 calculateNewtonForceVector(const object3d &other) const;

    //returns the net force being exerted on each object
    glm::vec3 calculateGravitationalField(const std::vector<object3d*>* world) const;

    static double calculateForcePotential(const std::vector<object3d*>& world, double x, double y, double z);

    //returns net acceleration on the object
    glm::vec3 calculateAccelerationField(const std::vector<object3d*>* world) const;

    static double getLargestVelocity();

    static double getLargestMass();

    //Gm/rc^2
    static double maxDistanceFromMassCenter();

    //getter functions
    [[nodiscard]] unsigned int getID() const;

    [[nodiscard]] double getX() const;

    [[nodiscard]] double getY() const;

    [[nodiscard]] double getZ() const;

    [[nodiscard]] glm::vec3 getPos() const;

    [[nodiscard]] glm::vec3 getVel() const;

    [[nodiscard]] double getMass() const;

    [[nodiscard]] double getRadius() const;

    [[nodiscard]] int getShape() const;

    [[nodiscard]] glm::vec3 getCoordinateAcceleration() const;

    //gets the 4 coordinate velocities of an object
    [[nodiscard]] glm::dvec4 get4DVel() const;

    //setter functions

    void setPos(const std::vector<object3d*>& world, double nx, double ny, double nz, double rad);
    void setPos(const std::vector<object3d*>& world, glm::vec3 pos, double rad);

    void setMass(double n);

    void setVel(double xVel, double yVel, double zVel);

    /**
     * Set the shape of this object (will be scaled based on radius)
     * @param shape the type of shape:\n
     *  0 = cube                      \n
     *  1 = low-polygon sphere        \n
     *  2 = mid-polygon sphere        \n
     *  3 = high-polygon sphere
     */
    void setShape(int shape);



    /**
     * Throws invalid_argument error when failing collision check
     * @param world the world of objects to check collisions with
     */
    void checkCollision(const std::vector<object3d*>& world) const noexcept(false);

    //checks if 2 objects overlap
    [[nodiscard]]bool isOverlapping(const object3d &other) const;

    std::string toString();

    void checkValidSpeed() const noexcept(false);

    //operator overrides

    bool operator==(const object3d &other) const;

    //destructor
    ~object3d();

    //static methods

    //gets object by ID
    static object3d& getObjectByID(const std::vector<object3d*>* world, unsigned int num);


    static std::vector<glm::vec3> getAllObjectsPosition(const std::vector<object3d*>* world);

    static std::vector<glm::vec3>getAllObjectsVelocity(const std::vector<object3d*>* world);

    //deletes all objects
    static void deleteAllObjects(std::vector<object3d*>* world);

    //perhaps change this to have custom point struct as an argument
    //possibly unnecessary
    static double calculateMassDensity(const std::vector<object3d*>* world, double xStart, double yStart, double zStart,
        double xEnd, double yEnd, double zEnd);

    //possibly unnecessary
    static std::array<double, 6> getRange();

    //possibly unnecessary
    static double getVolume();
    //possibly unnecessary
    static double getRMin();

    //putting metric calculator at bottom cause it's important and I don't wanna lose it

    //call this every frame to update object metric, assuming the user chooses the "auto" version for their metric in the settings
    Tensor4 detectMetric();

};

