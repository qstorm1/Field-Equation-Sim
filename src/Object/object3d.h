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
#include <limits>

#include "src/Logging/logger.h"




constexpr int c = 299792458;
constexpr double G = 6.6743e-11;
constexpr double pi = 3.14159265;
constexpr double lambda = 1.1e-52;


//this should be in a .cpp file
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

    //checks if 2 objects overlap
    [[nodiscard]] bool isOverlapping(const object3d &other) const
    {
        const double distanceCenter = calculateDistance(other);
        const double radiusSum = this->radius + other.radius;
        return radiusSum > distanceCenter;
    }



public:


    std::string name;
    //constructor with default params using an initializer list
    object3d( std::vector<object3d*>* world,const double x = 0, const double y = 0, const double z = 0,
           const double mass = 1, const double radius = 1, std::string name = "", const double Vx = 0, const double Vy = 0,
           const double Vz = 0)
        : x(x), y(y), z(z), mass(mass), radius(radius), Vx(Vx), Vy(Vy), Vz(Vz)
    {
        //checks if user has met the preconditions
        if (mass <= 0) {
            throw std::invalid_argument("mass must be positive");
        }
        if (radius <= 0) {
            throw std::invalid_argument("radius must be positive");
        }

        //checks if velocity exceeds the speed of light

        if (pow( pow(Vx, 2) + pow(Vy, 2) + pow(Vz, 2) , 0.5) >= c) {
            throw std::invalid_argument("velocity faster than speed of light");
        }


        //check if the spawned object is colliding with another object, if it is an error will be thrown
        try
        {
            checkCollision(*world);
        }
        catch (const std::invalid_argument& e)
        {
            throw;
        }




        //keeping id system because it might be useful IDK

        id = ++totalIDs;   // gives object custom ID CURRENTLY REMOVED FOR THREAD SAFETY

        //gives object of name "unnamed" if name parameter is left blank
        this->name = name.empty() ? "unnamed" + std::to_string(id)
                                  : std::move(name);





        //this is only used for destructors right now, I need to research to see if this is safe TODO: that
        worldPTR = world;
        //std::cout << worldPTR->size() << ' ';
        if (worldPTR->size()!=1) {
            if (x<MinX) MinX = x;
            else if (x>MaxX) MaxX = x;

            if (y<MinY) MinY = y;
            else if (y>MaxY) MaxY = y;
        //worldPTR = world;

            if (z<MinZ) MinZ = z;
            else if (z>MaxZ) MaxZ = z;

            if (radius<rMin) rMin = radius;
        }else {
            //std::cout << "Called default ";
            MinX = x;
            MinY = y;
            MinZ = z;
            MaxX = x;
            MaxY = y;
            MaxZ = z;
            rMin = radius;
        }

    }

    //normal functions

    //calculates euclidian distance
    [[nodiscard]] double calculateDistance(const object3d &other) const {
        return sqrt(pow(this->x - other.x,2) + pow(this->y - other.y, 2) + pow(this->z - other.z, 2));
    }

    //return a distance vector from this to other

    [[nodiscard]] glm::vec3 calculateDistanceVector(const object3d &other) const {
        const glm::vec3 distance(other.x-x, other.y-y, other.z-z);
        return distance;
    }

    //gets magnitude of newtonian force
    [[nodiscard]] double calculateNewtonForceMagnitude(const object3d &other) const {
        return (mass * other.mass * G)/(calculateDistance(other) * calculateDistance(other));
    }

    //return a force vector to another object
    [[nodiscard]] glm::vec3 calculateNewtonForceVector(const object3d &other) const {
        glm::vec3 force = glm::normalize(calculateDistanceVector(other));
        force*=calculateNewtonForceMagnitude(other);
        return force;
    }

    //returns the net force being exerted on each object
    glm::vec3 calculateGravitationalField(const std::vector<object3d*>* world) const {
        glm::vec3 total(0.0, 0.0, 0.0);
        //adds each force vector to total
        for (const object3d* obj: *world) {
            if (obj->getID() == id) continue;
            const glm::vec3 force = calculateNewtonForceVector(*obj);
            total+=force;
        }
        return total;
    }

    static double calculateForcePotential(const std::vector<object3d*>& world, const double x, const double y, const double z) {
        //new world for test object to not have collision
        double potential = 0;
        for (const object3d* object : world) {
            //calculates using newtonian force formula
            const double dx = x - object->getX(), dy = y - object->getY(), dz = z - object->getZ();
            const double r = object->getRadius();                  // smoothing length
            potential -= G * object->getMass() / std::sqrt(dx*dx + dy*dy + dz*dz + r*r);
        }
        potential *= -1;
        return potential;
    }

    //returns net acceleration on the object
    glm::vec3 calculateAccelerationField(const std::vector<object3d*>* world) const {
        glm::vec3 force = calculateGravitationalField(world);
        force/=mass;
        return force;
    }

    //getter functions
    [[nodiscard]] unsigned int getID() const {
        return id;
    }

    [[nodiscard]] double getX() const {
        return x;
    }

    [[nodiscard]] double getY() const {
        return y;
    }

    [[nodiscard]] double getZ() const {
        return z;
    }

    [[nodiscard]] glm::vec3 getPos() const
    {
        return glm::vec3{getX(),getY(),getZ()};
    }

    [[nodiscard]] glm::vec3 getVel() const {
        return glm::vec3{getVx(), getVy(), getVz()};
    }

    [[nodiscard]] double getMass() const {
        return mass;
    }

    [[nodiscard]] double getRadius() const{
        return radius;
    }
    [[nodiscard]] int getShape() const
    {
        return renderType;
    }
    [[nodiscard]] double getVx() const {
        return Vx;
    }
    [[nodiscard]] double getVy() const {
        return Vy;
    }
    [[nodiscard]] double getVz() const {
        return Vz;
    }

    [[nodiscard]] glm::dvec4 get4Vel() const {
        return glm::dvec4{c, Vx, Vy, Vz};
    }

    //setter functions

    void setX(const std::vector<object3d*>& world, const double n) {
        const double oldX = x;
        if (n < MinX) MinX = n;
        else if (n > MaxX) MaxX = n;
        x = n;
        //throw exception if 2 objects overlap
        try
        {
            checkCollision(world);
        }
        catch (const std::invalid_argument& e)
        {
            x = oldX;
            MinX = oldX;
            MaxX = oldX;
        }
    }

    void setY(const std::vector<object3d*>& world, const double n) {
        const double oldY = y;
        if (n < MinY) MinY = n;
        else if (n > MaxY) MaxY = n;
        y = n;
        //throw exception if 2 objects overlap
        try
        {
            checkCollision(world);
        }
        catch (const std::invalid_argument& e)
        {
            y = oldY;
            MinY = oldY;
            MaxY = oldY;
        }
    }

    void setZ(const std::vector<object3d*>& world, const double n) {
        const double oldZ = z;
        if (n < MinZ) MinZ = n;
        else if (n > MaxZ) MaxZ = n;
        z = n;
        //throw exception if 2 objects overlap during
        try
        {
            checkCollision(world);
        }
        catch (const std::invalid_argument& e)
        {
            z=oldZ;
            MinZ = oldZ;
            MaxZ = oldZ;
        }
    }

    void setPos(const std::vector<object3d*>& world, const double nx,const double ny,const  double nz,const double rad)
    {
        const double oldX = x;
        const double oldY = y;
        const double oldZ = z;
        const double oldRad = rad;
        x = nx;
        y = ny;
        z = nz;
        radius = rad;

        //throw exception if 2 objects overlap during
        try
        {
            checkCollision(world);
        }
        catch (const std::invalid_argument& e)
        {
            x=oldZ;
            y=oldZ;
            z=oldZ;
            radius=oldRad;
        }
    }

    void setRadius(const std::vector<object3d*>& world, const double n) {
        const double oldRadius = radius;
        radius = n;
        //ToDO: check for min radius resizing
        if (n < rMin) rMin = n;
        //throw exception if 2 objects overlap during
        try
        {
            checkCollision(world);
        }
        catch (const std::invalid_argument& e)
        {
            radius = oldRadius;
            rMin = oldRadius;
        }
    }

    void setMass(const double n) {
        mass = n;
    }

    void setVx(const std::vector<object3d*>& world, const double n) {
        const double oldVx = Vx;
        Vx = n;
        //throw exception if 2 objects overlap
        try
        {
            checkValidSpeed();
        }
        catch (const std::invalid_argument& e)
        {
            Vx = oldVx;
        }
    }

    void setVy(const std::vector<object3d*>& world, const double n) {
        const double oldVy = Vy;
        Vy = n;
        //throw exception if 2 objects overlap
        try
        {
            checkValidSpeed();
        }
        catch (const std::invalid_argument& e)
        {
            Vy = oldVy;
        }
    }

    void setVz(const std::vector<object3d*>& world, const double n) {
        const double oldVz = Vz;
        Vz = n;
        //throw exception if 2 objects overlap
        try
        {
            checkValidSpeed();
        }
        catch (const std::invalid_argument& e)
        {
            Vz = oldVz;
        }
    }

    /**
     * Set the shape of this object (will be scaled based on radius)
     * @param shape the type of shape:\n
     *  0 = cube                      \n
     *  1 = low-polygon sphere        \n
     *  2 = mid-polygon sphere        \n
     *  3 = high-polygon sphere
     */
    void setShape(const int shape)
    {
        renderType = shape;
    }



    /**
     * Throws invalid_argument error when failing collision check
     * @param world the world of objects to check collisions with
     */
    void checkCollision(const std::vector<object3d*>& world) const noexcept(false)
    {
        for (const object3d* other : world)
        {
            if (isOverlapping(*other))
            {
                if (other->getID() == getID())
                {
                    continue;//object cannot collide with itself
                }
                std::stringstream errorMessage;
                errorMessage << "objects cannot overlap: overlapping with: " << other->name + " id: " <<  other->id;
                throw std::invalid_argument(errorMessage.str());
            }
        }
    }

    std::string toString()
    {
        //object3d: id: 3737 pos: 1,1,1 vel:2,2,2 acl: 3,3,3 rad:4, mass:5,color:#0x000000
        //string: 3737|obj|1,1,1|2,2,2|3,3,3|4|5|#0x000000
        //NO VEL, ACL or COLOR CURRENTLY
        return std::format("{}|{}|{},{},{}|{}|{}|",getID(),name,getX(),getY(),getZ(),getMass(),getRadius());
    }


    void checkValidSpeed() const noexcept(false){
        if (pow( pow(Vx, 2) + pow(Vy, 2) + pow(Vz, 2) , 0.5) >= c) {
            throw std::invalid_argument("velocity faster than speed of light");
        }
    }




    //operator overrides

    bool operator==(const object3d &other) const {
        return x == other.x && y == other.y && z == other.z;
    }

    //destructor
    ~object3d() {
        //this just removes the pointer from the world but we don't need to deal with that because it happens in deleteWorld()
        //std::erase(*worldPTR,this);
        std::stringstream ss;
        ss << "Destroyed object: " << id << std::endl;
        logConsole(ss);
    }

    //static methods

    //gets object by ID
    static object3d& getObjectByID(const std::vector<object3d*>* world,const unsigned int num) {
        for (object3d* obj : *world)
        {
            if (obj->getID() == num)
            {
                return *obj;
            }
        }
        throw std::out_of_range("No such object");
    }


    static std::vector<glm::vec3> getAllObjectsPosition(const std::vector<object3d*>* world)
    {
        std::vector <glm::vec3> result;
        for (const object3d* obj : *world)
        {
            result.push_back(obj->getPos());
        }
        return result;
    }

    static std::vector<glm::vec3>getAllObjectsVelocity(const std::vector<object3d*>* world)
    {
        std::vector <glm::vec3> result;
        for (const object3d* obj : *world)
        {
            result.push_back(obj->getVel());
        }
        return result;
    }

    //deletes all objects
    static void deleteAllObjects(std::vector<object3d*>* world) {
        world->clear();
    }

    //perhaps change this to have custom point struct as an argument
    static double calculateMassDensity(const std::vector<object3d*>* world, const double xStart, const double yStart, const double zStart,
        const double xEnd, const double yEnd, const double zEnd) {
        double mass = 0;

        if (xStart > xEnd) {
            throw std::invalid_argument("Starting X value cannot be larger than ending X value.");
        }
        if (yStart > yEnd) {
            throw std::invalid_argument("Starting Y value cannot be larger than ending Y value.");
        }
        if (zStart > zEnd) {
            throw std::invalid_argument("Starting Z value cannot be larger than ending Z value.");
        }

        //adds mass of objects
        for (const object3d* obj: *world) {
            //checks if object is inside given bounds
            if (obj->x > xStart && obj->x < xEnd) {
                if (obj->y > yStart && obj->y < yEnd) {
                    if (obj->z > zStart && obj->z < zEnd) {
                        mass += obj->mass;
                    }
                }
            }
        }
        //Perhaps include calculation for circular segment IF NECESSARY

        const double volume = (xEnd - xStart) * (yEnd - yStart) * (zEnd - zStart);

        return mass/volume;

    }

    static std::array<double, 6> getRange() {
        return std::array<double, 6>{MinX, MinY, MinZ, MaxX, MaxY, MaxZ};
    }

    static double getVolume() {
        return (MaxX-MinX) * (MaxY-MinY) * (MaxZ-MinZ);
    }

    static double getRMin() {
        return rMin;
    }


};

