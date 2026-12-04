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
    static expression trigSimplifyPythSin(const expression &e, const variable &angle) {
        SymEngine::map_basic_basic rules;
        rules[SymEngine::pow(SymEngine::sin(angle), SymEngine::integer(2))] = SymEngine::sub(SymEngine::one,SymEngine::pow(SymEngine::cos(angle), SymEngine::integer(2)));
        return SymEngine::expand(SymEngine::expand(e)->subs(rules));
    }

    static expression trigSimplifyPythCos(const expression &e, const variable &angle) {
        SymEngine::map_basic_basic rules;
        rules[SymEngine::pow(SymEngine::cos(angle), SymEngine::integer(2))] = SymEngine::sub(SymEngine::one,SymEngine::pow(SymEngine::sin(angle), SymEngine::integer(2)));
        return SymEngine::expand(SymEngine::expand(e)->subs(rules));
    }


public:
    std::string name;
    expression entries[4][4];
    Tensor4(const std::string &name, const std::string &coordinateSystem, const unsigned short Co, const unsigned short Ctr) {
        this->name = name;
        this->coordinateSystem = coordinateSystem;
        CoV = Co;
        CtrV = Ctr;
        //Each index is set to zero at first.
        for(int i = 0; i < 4; i++){
            for(int j = 0; j < 4; j++){
                entries[i][j] = SymEngine::integer(0);
            }
        }
    }

    Tensor4() {
        name = "Minkowski Metric";
        coordinateSystem = "Minkowski";
        CoV = 2;
        CtrV = 0;
        for(int i = 0; i < 4; i++){
            for(int j = 0; j < 4; j++){
                entries[i][j] = SymEngine::integer(0);
            }
        }
        entries[0][0] = SymEngine::one;
        entries[1][1] = SymEngine::integer(-1);
        entries[2][2] = SymEngine::integer(-1);
        entries[3][3] = SymEngine::integer(-1);
    }

    //gets inverse
    [[nodiscard]] Tensor4 getInverse() const {
        tensorMath::matrix m(4, std::vector<expression>(4));
        for (int i = 0; i < 4; i++)
            for (int j = 0; j < 4; j++)
                m[i][j] = entries[i][j];

        const tensorMath::matrix invM = tensorMath::inverse(m, name);

        Tensor4 inv("Inverse " + name, coordinateSystem, CtrV, CoV);
        for (int i = 0; i < 4; i++)
            for (int j = 0; j < 4; j++)
                inv.entries[i][j] = invM[i][j];

        return inv;
    }

    //SUPPORTS COVARIANT TENSORS ONLY UNTIL I GET  IMPLICIT FUNCTIONS WORKING IN SYMENGINE
    //converts from one coordinate system to the other
    Tensor4& convertCoordinates(const std::string & newCoordinateSystem, const variable &C1, const variable &C2, const variable &C3, const variable &C4, const expression &V1, const expression &V2, const expression &V3, const expression &V4) {
        const expression* expr[4] {&V1, &V2, &V3, &V4};
        const variable* vars[4] {&C1, &C2, &C3, &C4};

        expression J[4][4];
        for (int k = 0; k < 4; k++) {
            for (int i = 0; i < 4; i++) {
                J[k][i] = (*expr[k])->diff(*vars[i]);
            }
        }
        expression oldEntries[4][4];
        for (int k = 0; k < 4; k++) {
            for (int m = 0; m < 4; m++) {
                oldEntries[k][m] = entries[k][m];
            }
        }

        for (int i = 0; i < 4; i++) {
            for (int j = 0; j < 4; j++) {
                expression sum = SymEngine::zero;
                for (int k = 0; k < 4; k++)
                    for (int m = 0; m < 4; m++)
                        sum = SymEngine::add(sum,
                              SymEngine::mul(SymEngine::mul(J[k][i], J[m][j]), oldEntries[k][m]));

                //might remove these if becomes too time expensive
                entries[i][j] = SymEngine::expand(sum);
                entries[i][j] = trigSimplifyPythSin(entries[i][j], *vars[0]);
                entries[i][j] = trigSimplifyPythSin(entries[i][j], *vars[1]);
                entries[i][j] = trigSimplifyPythSin(entries[i][j], *vars[2]);
                entries[i][j] = trigSimplifyPythSin(entries[i][j], *vars[3]);
                entries[i][j] = trigSimplifyPythCos(entries[i][j], *vars[0]);
                entries[i][j] = trigSimplifyPythCos(entries[i][j], *vars[1]);
                entries[i][j] = trigSimplifyPythCos(entries[i][j], *vars[2]);
                entries[i][j] = trigSimplifyPythCos(entries[i][j], *vars[3]);
            }
        }

        return *this;
    }

    //Converts to a usable mat4 for rendering if necessary
    //TODO: replace with LambdaVisitor
    [[nodiscard]] glm::mat4 toMat4(const variable &C1, const variable &C2, const variable &C3, const variable &C4,const double n1, const double n2, const double n3, const double n4) const{
        glm::mat4 m(0.0f);
        for (int i = 0; i < 4; i++) {
            for (int j = 0; j < 4; j++) {
                SymEngine::map_basic_basic rules;
                rules[C1] = SymEngine::real_double(n1);
                rules[C2] = SymEngine::real_double(n2);
                rules[C3] = SymEngine::real_double(n3);
                rules[C4] = SymEngine::real_double(n4);
                expression e = entries[i][j]->subs(rules);
                //god dammit column major order
                m[j][i] = static_cast<float>(SymEngine::eval_double(*e));
            }
        }
        return m;
    }

    //gets partial derivative of tensor
    [[nodiscard]]tensorMath::matrix derivative(const variable &V) const {
        tensorMath::matrix m(4, std::vector<expression>(4));
        for (int i = 0; i < 4; i++) {
            for (int j = 0; j < 4; j++) {
                m[i][j] = this->entries[i][j]->diff(V);
            }
        }
        return m;
    }


    //takes covariant derivative of tensor respect to a variable (covariant tensors only)
    [[nodiscard]]Tensor4 covariantDerivative(const Tensor4 &metric, const variable &C1, const variable &C2, const variable &C3, const variable &C4, const int V) const{
        if (V < 0 || V >=4) throw std::invalid_argument("Variable Index DNE");
        Tensor4 T = *this;
        const variable* vars[4]{&C1, &C2, &C3, &C4};
        //take normal derivatives and symbols
        const auto D = T.derivative(*vars[V]);
        const auto symbols = getChristoffelSymbols(metric, C1, C2, C3, C4);
        for (int a = 0; a < 4; a++) {   //index 1
            for (int b = 0; b < 4; b++) {   //index 2
                expression term = SymEngine::zero;
                for (int l = 0; l < 4; l++) {   //dummy lambda
                    term = SymEngine::add(term, SymEngine::mul(symbols[l]->entries[V][a], this->entries[l][b]));
                    term = SymEngine::add(term, SymEngine::mul(symbols[l]->entries[V][b], this->entries[a][l]));
                }
                T.entries[a][b] = SymEngine::sub(D[a][b], term);
            }
        }
        return T;
    }

    //calculates the average energy momentum tensor over the entire spacetime
    //formula listed in bibliography
    //normally returns the total energy, energy density if avg = true;
    static Tensor4 getEnergyMomentumTensor(const Tensor4& metric, bool avg = false, double volume = object3d::getVolume()) {

        //calculates determinant
        //needs conversion to tensor math matrix
        tensorMath::matrix m(4, std::vector<expression>(4));
        for (int i = 0; i < 4; i++) {
            for (int j = 0; j < 4; j++) {
                m[i][j] = metric.entries[i][j];
            }
        }

        const expression gDet = tensorMath::determinant(m);
        const expression sqrtNegG = SymEngine::sqrt(SymEngine::neg(gDet));

        //create dummy tensor
        Tensor4 EM("Energy-Momentum Tensor", metric.coordinateSystem, 0, 2);

        //loops for every object a
        for (size_t a = 0; a < world.size(); a++) {
            const auto& obj = world[a];

            //creates "4-vector" of c and coordinate velocities
            //technically speaking not a 4-vector
            const expression V[4] = {
                SymEngine::integer(c),
                SymEngine::real_double(obj->getVx()),
                SymEngine::real_double(obj->getVy()),
                SymEngine::real_double(obj->getVz())
            };

            //calculates numerator for each object
            expression interval = SymEngine::zero;
            for (int alpha = 0; alpha < 4; alpha++) {
                for (int beta = 0; beta < 4; beta++) {
                    interval = SymEngine::add(interval,
                        SymEngine::mul(metric.entries[alpha][beta],
                                       SymEngine::mul(V[alpha], V[beta])));
                }
            }
            //calculates denominator for each object
            expression denominator = SymEngine::mul(sqrtNegG, SymEngine::sqrt(interval));

            //adds each component of the EMT
            for (int i = 0; i < 4; i++) {
                for (int j = 0; j < 4; j++) {
                    expression numerator = SymEngine::mul(SymEngine::integer(c),
                                               SymEngine::mul(SymEngine::real_double(obj->getMass()),
                                                   SymEngine::mul(V[i], V[j])));

                    EM.entries[i][j] = SymEngine::add(EM.entries[i][j],
                                                      SymEngine::div(numerator, denominator));
                }
            }
        }

        if (avg) {
            EM = EM/volume;
        }

        return EM;
    }

    //calculates the LOCAL energy momentum tensor, an energy density
    //every object's contribution is multiplied by a weight W_a(x,y,z)
    static Tensor4 getEnergyMomentumTensor(const Tensor4& metric, const variable& x, const variable& y, const variable& z, double smoothing = 0.0) {

        //calculates determinant
        //needs conversion to tensor math matrix
        tensorMath::matrix m(4, std::vector<expression>(4));
        for (int i = 0; i < 4; i++) {
            for (int j = 0; j < 4; j++) {
                m[i][j] = metric.entries[i][j];
            }
        }

        const expression gDet = tensorMath::determinant(m);
        const expression sqrtNegG = SymEngine::sqrt(SymEngine::neg(gDet));

        //create dummy tensor
        Tensor4 EM("Energy-Momentum Tensor", metric.coordinateSystem, 0, 2);

        //loops for every object a
        for (size_t a = 0; a < world.size(); a++) {
            const auto& obj = world[a];

            //creates "4-vector" of c and coordinate velocities
            //technically speaking not a 4-vector
            const expression V[4] = {
                SymEngine::integer(c),
                SymEngine::real_double(obj->getVx()),
                SymEngine::real_double(obj->getVy()),
                SymEngine::real_double(obj->getVz())
            };

            //calculates numerator for each object
            expression interval = SymEngine::zero;
            for (int alpha = 0; alpha < 4; alpha++) {
                for (int beta = 0; beta < 4; beta++) {
                    interval = SymEngine::add(interval,
                        SymEngine::mul(metric.entries[alpha][beta],
                                       SymEngine::mul(V[alpha], V[beta])));
                }
            }
            //calculates denominator for each object
            expression denominator = SymEngine::mul(sqrtNegG, SymEngine::sqrt(interval));

            //weight of this object at (x,y,z):  W = 3/(4 pi rs^3) * (1 + s^2/rs^2)^(-5/2),  s = distance to the object
            const double rs = std::max(obj->getRadius(), smoothing);
            const expression dx = SymEngine::sub(x, SymEngine::real_double(obj->getX()));
            const expression dy = SymEngine::sub(y, SymEngine::real_double(obj->getY()));
            const expression dz = SymEngine::sub(z, SymEngine::real_double(obj->getZ()));
            const expression s2 = SymEngine::add(SymEngine::add(SymEngine::mul(dx, dx), SymEngine::mul(dy, dy)), SymEngine::mul(dz, dz));
            const expression bracket = SymEngine::add(SymEngine::integer(1), SymEngine::div(s2, SymEngine::real_double(rs * rs)));
            const expression weight = SymEngine::mul(SymEngine::real_double(3.0 / (4.0 * std::acos(-1.0) * rs * rs * rs)),
                                                     SymEngine::pow(bracket, SymEngine::rational(-5, 2)));

            //adds each component of the EMT (times the weight instead of dividing by a volume afterwards)
            for (int i = 0; i < 4; i++) {
                for (int j = 0; j < 4; j++) {
                    expression numerator = SymEngine::mul(SymEngine::integer(c),
                                               SymEngine::mul(SymEngine::real_double(obj->getMass()),
                                                   SymEngine::mul(V[i], V[j])));

                    EM.entries[i][j] = SymEngine::add(EM.entries[i][j],
                                                      SymEngine::mul(weight, SymEngine::div(numerator, denominator)));
                }
            }
        }

        return EM;
    }


    //calculates Christoffel Symbols of covariant tensors
    static std::array<Tensor4*, 4> getChristoffelSymbols(const Tensor4 &metric, const variable &C1, const variable &C2, const variable &C3, const variable &C4) {
        //seeds array of variables
        const variable* vars[4]{&C1, &C2, &C3, &C4};
        //gets inverse
        const Tensor4 inv = metric.getInverse();

        //creates an array of symbols
        const std::array<Tensor4*, 4> symbols{
            new Tensor4("Christoffel Symbol 1", metric.coordinateSystem, metric.CoV, metric.CtrV),
            new Tensor4("Christoffel Symbol 2", metric.coordinateSystem, metric.CoV, metric.CtrV),
            new Tensor4("Christoffel Symbol 3", metric.coordinateSystem, metric.CoV, metric.CtrV),
            new Tensor4("Christoffel Symbol 4", metric.coordinateSystem, metric.CoV, metric.CtrV)
        };

        for (int k = 0; k < 4; k++) {           //symbol number
            for (int m = 0; m < 4; m++) {       //inner index
                for (int v = 0; v < 4; v++) {   //outer index
                    expression sum = SymEngine::zero;
                    for (int a = 0; a < 4; a++) {       //dummy summation index
                        auto term = SymEngine::mul(
                            inv.entries[k][a],
                            SymEngine::sub(
                                SymEngine::add(metric.entries[a][v]->diff(*vars[m]),
                                               metric.entries[a][m]->diff(*vars[v])),
                                metric.entries[m][v]->diff(*vars[a])));
                        sum = SymEngine::add(sum, term);
                    }
                    symbols[k]->entries[m][v] = SymEngine::div(sum, SymEngine::integer(2));
                }
            }
        }
        return symbols;
    }

    //calculates covariant Ricci Tensor
    //shortcut formula derivates from Riemann tensor
    static Tensor4 getRicciTensor(const Tensor4 &metric, const variable &C1, const variable &C2, const variable &C3, variable const &C4) {
        Tensor4 Ricci("Ricci Curvature tensor", metric.coordinateSystem, metric.CoV, metric.CtrV);
        //stores Christoffel Symbols and variables in array
        const std::array<Tensor4*, 4> symbols = getChristoffelSymbols(metric, C1, C2, C3, C4);
        const variable* vars[4]{&C1, &C2, &C3, &C4};
        for (int i =0; i <4; i++) {     //ith component of tensor
            for (int j = 0; j < 4; j++) {   //jth component of tensor
                expression sum = SymEngine::integer(0);
                for (int k = 0; k < 4; k++) {   //+ derivatives of Gammas
                    auto term = (symbols[k]->entries[i][j])->diff(*vars[k]);
                    sum = SymEngine::add(sum, term);
                }
                for (int k = 0; k < 4; k++) {   //- derivatives of Gammas
                    auto term = (symbols[k]->entries[i][k])->diff(*vars[j]);
                    sum = SymEngine::sub(sum, term);
                }
                for (int k = 0; k < 4; k++) {
                    for (int m = 0; m < 4; m++) {   //+ squares of Gammas
                        auto term = SymEngine::mul(symbols[k]->entries[i][j], symbols[m]->entries[k][m]);
                        sum = SymEngine::add(sum, term);
                    }
                }
                for (int k = 0; k < 4; k++) {
                    for (int m = 0; m < 4; m++) {   //- squares of Gammas
                        auto term = SymEngine::mul(symbols[k]->entries[i][m], symbols[m]->entries[j][k]);
                        sum = SymEngine::sub(sum, term);
                    }
                }
                Ricci.entries[i][j] = sum;
            }
        }
        for (Tensor4* symbol : symbols) symbol->~Tensor4();
        return Ricci;
    }

    //calculates Ricci scalar from covariant metric and Ricci tensor
    static expression getRicciScalar(const Tensor4 &metric, variable const &C1, variable const &C2, variable const &C3, variable const &C4) {
        //store variables and get inverse
        const Tensor4 Ricci = getRicciTensor(metric, C1, C2, C3, C4);
        const Tensor4 inv = metric.getInverse();
        expression sum = SymEngine::integer(0);
        //sums and loops
        for (int i = 0; i < 4; i++) {
            for (int j = 0; j < 4; j++) {
                expression term = SymEngine::mul(inv.entries[i][j], Ricci.entries[i][j]);
                sum = SymEngine::add(sum, term);
            }
        }
        //Ricci.~Tensor4();
        //inv.~Tensor4();
        return sum;
    }


    //Calculates Einstein Tensor from metric
    static Tensor4 getEinsteinTensor(const Tensor4& metric, const Tensor4& Ricci, const expression& Scalar) {
        Tensor4 E = Ricci - metric * SymEngine::div(Scalar, SymEngine::integer(2)); //definition of Einstein Tensor
        return E;
    }

    //calculates Einstein Tensor from EMT
    //DA: false = no dark energy, true = dark energy
    static Tensor4 getEinsteinTensor(const Tensor4& metric, const Tensor4& EMT, bool DA = false) {
        Tensor4 EMTCoV{metric.name, metric.coordinateSystem, metric.CoV, metric.CtrV};
        for (int m = 0; m < 4; m++) {   //outer index of tensor
            for (int n = 0; n < 4; n++) {   //inter index of tensor
                expression sum = SymEngine::zero;
                for (int a = 0; a < 4; a++) {   //contraction dummy index 1
                    for (int b = 0; b < 4; b++) {   //contraction dummy index 2
                        expression term = SymEngine::mul(metric.entries[m][a], SymEngine::mul(metric.entries[n][b], EMT.entries[a][b]));
                        sum = SymEngine::add(sum, term);
                    }
                }
                EMTCoV.entries[m][n] = sum;
            }
        }
        //Einstein Gravitational Constant
        EMTCoV = EMTCoV * ((8 * pi * G) / (pow(c, 4)));
        //adds dark energy (if included)
        if (DA) EMTCoV = EMTCoV - metric * lambda;
        return EMTCoV;
    }

    //print tensor in Row-Major order
    void printTensor() const{
        std::stringstream ss;
        for (int i = 0; i < 4; i++) {
            for (int j = 0; j < 4; j++) {
                ss << *expand(entries[i][j]) << "\t\t";
            }
            ss << '\n';
        }
        logConsole(ss);
    }

    //checks if 2 tensors are the same in the same coordinate system
    //ToDo: check for trig simplification and other test cases
    bool operator==(const Tensor4 &other) const{
        for (int i = 0; i < 4; i++) {
            for (int j = 0; j < 4; j++) {
                SymEngine::expand(this->entries[i][j]);
                SymEngine::expand(other.entries[i][j]);
                if (!SymEngine::eq(*this->entries[i][j], *other.entries[i][j])) {
                    return false;
                }
            }
        }
        return this->coordinateSystem == other.coordinateSystem && this->CoV == other.CoV && this->CtrV == other.CtrV;
    }

    //addition and subtraction of tensors (index per index)
    Tensor4 operator+(const Tensor4 &other) const{
        Tensor4 result(this->name, this->coordinateSystem, this->CoV, this->CtrV);
        for (int i = 0; i < 4; i++) {
            for (int j = 0; j < 4; j++) {
                result.entries[i][j] = SymEngine::add(this->entries[i][j], other.entries[i][j]) ;
            }
        }
        return result;
    }

    Tensor4 operator-(const Tensor4 &other) const{
        Tensor4 result(this->name, this->coordinateSystem, this->CoV, this->CtrV);
        for (int i = 0; i < 4; i++) {
            for (int j = 0; j < 4; j++) {
                result.entries[i][j] = SymEngine::sub(this->entries[i][j], other.entries[i][j]) ;
            }
        }
        return result;
    }

    //multiplication and division by a scalar
    Tensor4 operator*(const double n) const{
        Tensor4 result(this->name, this->coordinateSystem, this->CoV, this->CtrV);
        for (int i = 0; i < 4; i++) {
            for (int j = 0; j < 4; j++) {
                result.entries[i][j] = SymEngine::mul(this->entries[i][j], SymEngine::real_double(n)) ;
            }
        }
        return result;
    }

    Tensor4 operator/(const double n) const{
        Tensor4 result(this->name, this->coordinateSystem, this->CoV, this->CtrV);
        for (int i = 0; i < 4; i++) {
            for (int j = 0; j < 4; j++) {
                result.entries[i][j] = SymEngine::div(this->entries[i][j], SymEngine::real_double(n)) ;
            }
        }
        return result;
    }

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

    Tensor4 operator/(const expression& n) const{
        Tensor4 result(this->name, this->coordinateSystem, this->CoV, this->CtrV);
        for (int i = 0; i < 4; i++) {
            for (int j = 0; j < 4; j++) {
                result.entries[i][j] = SymEngine::div(this->entries[i][j], n) ;
            }
        }
        return result;
    }

    ~Tensor4() = default;

};

#endif