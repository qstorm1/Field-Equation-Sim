/*
 * Contains all documentation of the tensor classes.
 * Methods exactly the same in Tensor2 or Tensor3 unless otherwise specified in the class
 * Landau-Lifschitz convention used (+ - - -)
 * c is typically not set equal to 1
 * Some helper methods are located in TensorMath.h
 *
 * Sometimes "Stress-Energy-Tensor" is used interchangeably with "Energy-Momentum Tensor:
 * I am trying to keep this consistent thought.
 * EMT is often used as an abbreviation
 */



#ifndef TENSOR4_H
#define TENSOR4_H


#include "../configSym.h"
#include <vector>
#include <sstream>
#include <cmath>
#include <string>
#include <stdexcept>
#include <utility>
#include <map>
#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/type_ptr.hpp>
#include "../Logging/logger.h"
#include "TensorMath.h"
#include "../GlobalVariables.h"



class Tensor4 {
    //might remove these if they become unnecessary
    unsigned short CoV, CtrV;



    std::string coordinateSystem;

    //double check for built in trig simplification method
    static expression trigSimplifyPythSin(const expression &e, const variable &angle);

    static expression trigSimplifyPythCos(const expression &e, const variable &angle);


public:
    std::string name;
    expression entries[4][4];
    Tensor4(const std::string &name, const std::string &coordinateSystem, const unsigned short Co, const unsigned short Ctr);

    Tensor4();

    //gets inverse
    [[nodiscard]] Tensor4 getInverse() const;


    //SUPPORTS COVARIANT TENSORS ONLY UNTIL I GET  IMPLICIT FUNCTIONS WORKING IN SYMENGINE
    //converts from one coordinate system to the other
    Tensor4& convertCoordinates(const std::string & newCoordinateSystem, const variable &C1, const variable &C2, const variable &C3, const variable &C4, const expression &V1, const expression &V2, const expression &V3, const expression &V4);

    //Converts to a usable mat4 for rendering if necessary
    //TODO: replace with LambdaVisitor
    [[nodiscard]] glm::mat4 toMat4(const variable &C1, const variable &C2, const variable &C3, const variable &C4,const double n1, const double n2, const double n3, const double n4) const;

    //gets partial derivative of tensor
    [[nodiscard]]tensorMath::matrix derivative(const variable &V) const;

    //takes covariant derivative of tensor respect to a variable (covariant tensors only)
    [[nodiscard]]Tensor4 covariantDerivative(const Tensor4 &metric, const variable &C1, const variable &C2, const variable &C3, const variable &C4, const int V) const;

    //calculates the average energy momentum tensor over the entire spacetime
    //formula listed in bibliography
    //normally returns the total energy, energy density if avg = true;
    static Tensor4 getEnergyMomentumTensor(const Tensor4& metric, bool avg = false, double volume = -1.0);

    //calculates the LOCAL energy momentum tensor, an energy density
    //every object's contribution is multiplied by a weight W_a(x,y,z)
    static Tensor4 getEnergyMomentumTensor(const Tensor4& metric, const variable& x, const variable& y, const variable& z, double smoothing = 0.0);


    //calculates Christoffel Symbols of covariant tensors
    static std::array<Tensor4*, 4> getChristoffelSymbols(const Tensor4 &metric, const variable &C1, const variable &C2, const variable &C3, const variable &C4);

    //calculates covariant Ricci Tensor
    //shortcut formula derivates from Riemann tensor
    static Tensor4 getRicciTensor(const Tensor4 &metric, const variable &C1, const variable &C2, const variable &C3, variable const &C4);

    //calculates Ricci scalar from covariant metric and Ricci tensor
    static expression getRicciScalar(const Tensor4 &metric, variable const &C1, variable const &C2, variable const &C3, variable const &C4);


    //Calculates Einstein Tensor from metric
    static Tensor4 getEinsteinTensor(const Tensor4& metric, const Tensor4& Ricci, const expression& Scalar);

    //calculates Einstein Tensor from EMT
    //DA: false = no dark energy, true = dark energy
    static Tensor4 getEinsteinTensor(const Tensor4& metric, const Tensor4& EMT, bool DA = false);

    //print tensor in Row-Major order
    void printTensor() const;

    //checks if 2 tensors are the same in the same coordinate system
    //ToDo: check for trig simplification and other test cases
    bool operator==(const Tensor4 &other) const;

    //addition and subtraction of tensors (index per index)
    Tensor4 operator+(const Tensor4 &other) const;

    Tensor4 operator-(const Tensor4 &other) const;

    //multiplication and division by a scalar
    Tensor4 operator*(const double n) const;

    Tensor4 operator/(const double n) const;

    //multiplication and division by a scalar
    Tensor4 operator*(const expression& n) const{
        Tensor4 result(this->name, this->coordinateSystem, this->CoV, this->CtrV);
        for (int i = 0; i < 4; i++) {
            for (int j = 0; j < 4; j++) {
                result.entries[i][j] = SymEngine::mul(this->entries[i][j], n) ;
            }
        }
        return result;
    }

    Tensor4 operator/(const expression& n) const;

    ~Tensor4();

};

#endif