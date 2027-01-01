
#include "object3d.h"
#include "../Calculations/Tensor4.h"

[[nodiscard]]bool object3d::isOverlapping(const object3d &other) const{
    //std::cout << "collision check 3 id:"<< id << "\n";
    const double distanceCenter = this->calculateDistance(other);

    const double radiusSum = this->radius + other.radius;
    //std::cout << distanceCenter << ' ' << radiusSum << '\n';
    return radiusSum > distanceCenter;
}

object3d::object3d( std::vector<object3d*>* world,const double x, const double y, const double z,
           const double mass, const double radius, std::string name, const double Vx, const double Vy,
           const double Vz)
        : x(x), y(y), z(z), mass(mass), radius(radius), Vx(Vx), Vy(Vy), Vz(Vz), name(name)
    {

        worldPTR = world;
        id = ++totalIDs;   // gives object custom ID CURRENTLY REMOVED FOR THREAD SAFETY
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
            std::cout << id << '\n';
            this->checkCollision(*world);
        }
        catch (const std::invalid_argument& e)
        {
            throw;
        }




        //keeping id system because it might be useful IDK



        //gives object of name "unnamed" if name parameter is left blank
        this->name = name.empty() ? "unnamed" + std::to_string(id)
                                  : std::move(name);





        //this is only used for destructors right now, I need to research to see if this is safe TODO: that
        //std::cout << worldPTR->size() << ' ';

        //sets the default bounding box for one object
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

    void object3d::calculateCoordinateAcceleration(const Tensor4 &metric, const variable &C1, const variable &C2, const variable &C3, const variable &C4) {
        //get christoffel symbols and 4-velocity
        const auto symbols = Tensor4::getChristoffelSymbols(metric, C1, C2, C3, C4);
        const auto fourVels = getFourVelocity(metric);
        //store memory addresses of acceleration in a list so we can access during for loop
        std::array<double*, 3> accels{&aX, &aY, &aZ};
        for (int m = 1; m < 4; m++) {
            expression sum = SymEngine::zero;
            for (int a = 0; a < 4; a++) {
                for (int b = 0; b < 4; b++) {
                    expression term = SymEngine::mul(symbols[m]->entries[a][b], SymEngine::mul(fourVels[a], fourVels[b]));
                    sum = SymEngine::add(sum, term);
                }
            }

            sum = SymEngine::mul(sum, SymEngine::integer(-1));

            std::cout << m << ' ' << *sum << ' ';

            //sub in values for object's coordinates
            SymEngine::LambdaRealDoubleVisitor v;
            SymEngine::vec_basic inputs{C1, C2, C3, C4};
            v.init(inputs, *sum, true);

            (*accels[m-1]) = v.call({0, x, y, z});
        }
        for (const Tensor4* symbol : symbols) {
            delete symbol;
        }
    }

[[nodiscard]] std::array<expression, 4> object3d::getFourVelocity(const Tensor4 &metric) const{
    //store coordinate velocities
    const std::array<double, 4> coordinateVels{c, Vx, Vy, Vz};
    std::array<expression, 4> fourVels;
    //for each 4-vel component
    for (int i = 0; i < 4; i++) {
        expression term = metric.entries[0][0];
        //for each non-zero row in metric
        for (int j = 1; j < 4; j++) {
            //2g_0j * v^j  / c
            expression component1 = SymEngine::mul(SymEngine::real_double((2*coordinateVels[j])/static_cast<double>(c)), metric.entries[0][j]);
            term = SymEngine::add(term, component1);
            //for each non-zero column in metric
            for (int k = 1; k < 4; k++) {
                //g_0j * v^j * v^k  / c^2
                expression component2 = SymEngine::mul(SymEngine::real_double((coordinateVels[k]*coordinateVels[j])/(static_cast<double>(c)*c)), metric.entries[k][j]);
                term = SymEngine::add(term, component2);
            }
        }
        // v^i/c
        expression denominator = SymEngine::mul(SymEngine::sqrt(term),SymEngine::integer(c));
        fourVels[i] = SymEngine::div(SymEngine::real_double(coordinateVels[i]), denominator);
    }
    return fourVels;
}

[[nodiscard]] double object3d::calculateDistance(const object3d &other) const {
    return sqrt(pow(this->x - other.x,2) + pow(this->y - other.y, 2) + pow(this->z - other.z, 2));
}

[[nodiscard]] glm::vec3 object3d::calculateDistanceVector(const object3d &other) const {
    const glm::vec3 distance(other.x-x, other.y-y, other.z-z);
    return distance;
}

[[nodiscard]] double object3d::calculateNewtonForceMagnitude(const object3d &other) const {
    return (mass * other.mass * G)/(calculateDistance(other) * calculateDistance(other));
}

[[nodiscard]] glm::vec3 object3d::calculateNewtonForceVector(const object3d &other) const {
    glm::vec3 force = glm::normalize(calculateDistanceVector(other));
    force*=calculateNewtonForceMagnitude(other);
    return force;
}

glm::vec3 object3d::calculateGravitationalField(const std::vector<object3d*>* world) const {
    glm::vec3 total(0.0, 0.0, 0.0);
    //adds each force vector to total
    for (const object3d* obj: *world) {
        if (obj->getID() == id) continue;
        const glm::vec3 force = calculateNewtonForceVector(*obj);
        total+=force;
    }
    return total;
}

double object3d::calculateForcePotential(const std::vector<object3d*>& world, const double x, const double y, const double z) {
    double potential = 0;
    for (const object3d* object : world) {
        //calculates using newtonian force formula
        const double dx = x - object->x, dy = y - object->y, dz = z - object->z;
        const double r = object->getRadius();                  // smoothing length
        potential -= G * object->getMass() / std::sqrt(dx*dx + dy*dy + dz*dz + r*r);
    }
    potential *= -1;
    return potential;
}

glm::vec3 object3d::calculateAccelerationField(const std::vector<object3d*>* world) const {
    glm::vec3 force = calculateGravitationalField(world);
    force/=mass;
    return force;
}

double object3d::getLargestVelocity() {
    double vel = 0;
    for (const object3d* o : world) {
        if (const double v = sqrt(o->Vx * o->Vx + o->Vy * o->Vy + o->Vz * o->Vz); v > vel) vel = v;
    }
    return vel;
}

double object3d::getLargestMass() {
    double mass = 0;
    for (const object3d* o : world) {
        if (o->mass > mass) mass = o->mass;
    }
    return mass;
}

double object3d::maxDistanceFromMassCenter() {
    double DMS = 0;
    for (const object3d* o : world) {
        if (const double r = (G * o->mass) / (o->radius * c * c) > DMS) DMS = o->mass;
    }
    return DMS;
}

[[nodiscard]] double object3d::getX() const{
    return this->x;
}

[[nodiscard]] double object3d::getY() const{
    return this->y;
}

[[nodiscard]] double object3d::getZ() const{
    return this->z;
}

[[nodiscard]] unsigned int object3d::getID() const {
    return id;
}

[[nodiscard]] glm::vec3 object3d::getPos() const{
    return glm::vec3{x,y,z};
}

[[nodiscard]] glm::vec3 object3d::getVel() const {
    return glm::vec3{Vx, Vy, Vz};
}

[[nodiscard]] double object3d::getMass() const {
    return mass;
}

[[nodiscard]] double object3d::getRadius() const{
    return radius;
}

[[nodiscard]] int object3d::getShape() const
{
    return renderType;
}

[[nodiscard]] glm::dvec4 object3d::get4DVel() const {
    return glm::dvec4{c, Vx, Vy, Vz};
}

[[nodiscard]] glm::vec3 object3d::getCoordinateAcceleration() const{
    return glm::vec3{aX, aY, aZ};
}

void object3d::setPos(const std::vector<object3d*>& world, const double nx,const double ny,const  double nz,const double rad)
{
    const double oldX = x;
    const double oldY = y;
    const double oldZ = z;
    const double oldRad = radius;
    x = nx;
    y = ny;
    z = nz;
    //no negative radius
    if (rad > 0) radius = rad;

    //throw exception if 2 objects overlap during
    try
    {
        checkCollision(world);
    }
    catch (const std::invalid_argument& e)
    {
        x=oldX;
        y=oldY;
        z=oldZ;
        radius=oldRad;
    }
}

void object3d::setPos(const std::vector<object3d*>& world,const glm::vec3 pos,const double rad)
{
    setPos(world,pos.x,pos.y,pos.z,rad);
}

void object3d::setMass(const double n) {
    if (n > 0) mass = n;
}

void object3d::setVel(const double xVel, const double yVel, const double zVel) {
    const glm::vec3 oldVel{Vx, Vy, Vz};
    Vx = xVel;
    Vy = yVel;
    Vz = zVel;

    try
    {
        checkValidSpeed();
    }
    catch (const std::invalid_argument& e)
    {
        Vx = oldVel[0];
        Vy = oldVel[1];
        Vz = oldVel[2];
        std::cout << "Error " << (pow( pow(Vx, 2) + pow(Vy, 2) + pow(Vz, 2) , 0.5) >= c) << std::endl;
    }

}

void object3d::setShape(const int shape){
    renderType = shape;
}

void object3d::checkCollision(const std::vector<object3d*>& world) const noexcept(false){
    for (const object3d* other : world)
    {
        //std::cout << this->id << ' ' << other->id << '\n';
        if (this->isOverlapping(*other))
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



//the world data
//This is the layout:
//given world(0) = object3d: id: 3737 name: obj pos: 1,1,1 vel:2,2,2 acl: 3,3,3 rad:4, mass:5,color:#0x000000
//QStringList(0) = 3737|obj|1,1,1|4|5|2,2,2|
//id|name|pos|rad|mass|vel

std::string object3d::toString(){
    //object3d: id: 3737 pos: 1,1,1 vel:2,2,2 acl: 3,3,3 rad:4, mass:5,color:#0x000000
    //string: 3737|obj|1,1,1|4|5|2,2,2|
    //NO ACL or COLOR CURRENTLY
    return std::format("{}|{}|{},{},{}|{}|{}|{},{},{}|",getID(),name,x,y,z,getMass(),getRadius(),Vx,Vy,Vz);
}

void object3d::checkValidSpeed() const noexcept(false){
    if (pow( pow(Vx, 2) + pow(Vy, 2) + pow(Vz, 2) , 0.5) >= c) {
        throw std::invalid_argument("velocity faster than speed of light");
    }
}

bool object3d::operator==(const object3d &other) const {
    return this->id == other.id;
}

object3d::~object3d() {
    //this just removes the pointer from the world but we don't need to deal with that because it happens in deleteWorld()
    //std::erase(*worldPTR,this);
    std::stringstream ss;
    ss << "Destroyed object: " << id << std::endl;
    logConsole(ss);
}

object3d& object3d::getObjectByID(const std::vector<object3d*>* world,const unsigned int num) {
    for (object3d* obj : *world)
    {
        if (obj->getID() == num)
        {
            return *obj;
        }
    }
    throw std::out_of_range("No such object");
}

std::vector<glm::vec3> object3d::getAllObjectsPosition(const std::vector<object3d*>* world)
{
    std::vector <glm::vec3> result;
    for (const object3d* obj : *world)
    {
        result.push_back(obj->getPos());
    }
    return result;
}

std::vector<glm::vec3> object3d::getAllObjectsVelocity(const std::vector<object3d*>* world)
{
    std::vector <glm::vec3> result;
    for (const object3d* obj : *world)
    {
        result.push_back(obj->getVel());
    }
    return result;
}

void object3d::deleteAllObjects(std::vector<object3d*>* world) {
    world->clear();
}

double object3d::calculateMassDensity(const std::vector<object3d*>* world, const double xStart, const double yStart, const double zStart,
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

std::array<double, 6> object3d::getRange() {
    return std::array<double, 6>{MinX, MinY, MinZ, MaxX, MaxY, MaxZ};
}

double object3d::getVolume() {
    return (MaxX-MinX) * (MaxY-MinY) * (MaxZ-MinZ);
}

double object3d::getRMin() {
    return rMin;
}

Tensor4 object3d::detectMetric() {

        if (world.empty()) {
            return Tensor4{};
        }else if (object3d::getLargestVelocity() >= 500000 && object3d::maxDistanceFromMassCenter() < 1e-5) {   //weak field approximation
            Tensor4 m{"Weak Metric", "Minkowski", 2, 0};
            const double potential = 2 * object3d::calculateForcePotential(world, x, y, z) / (c * c);
            for (int i = 0; i < 4; i++) m.entries[i][i] = SymEngine::add(m.entries[i][i], SymEngine::real_double(potential));
            return m;
        }

        //checks for PN and PM levels (check for speed trade off)

        //Schwarzschild metric and others

        //last resort numerical approximation (pray we never have to use this)

        return Tensor4{};

}

