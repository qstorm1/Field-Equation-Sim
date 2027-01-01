/*
 * Approximates metric tensor from Einstein Tensor
 * See Tensor4 For conventions
 * Adapted from matrix partial differential equation solver
 * Yeah Claude definitely helped me for this :sob:
 */

#pragma once

#include "Tensor4.h"

#include <symengine/lambda_double.h>

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <optional>
#include <sstream>
#include <stdexcept>
#include <string>
#include <vector>

namespace metricSolverDetail {

constexpr int NG = 10;             // independent components of a symmetric 4x4
constexpr int NS = NG + 4 + 16;    // per-cell sources:  G (10), H (4), d_m H_n (16)
constexpr int NU = 2 * NG;         // per-cell state:    h = g - eta (10), P = d g / d x0 (10)
constexpr std::array<int, 4> IDX{0, 1, 2, 3};

inline int sidx(int a, int b)      // symmetric index pair -> 0..9
{
    if (a > b) std::swap(a, b);
    return a * 4 - a * (a - 1) / 2 + (b - a);
}

inline int etaInt(int a, int b) { return a != b ? 0 : (a == 0 ? 1 : -1); }   // Minkowski diag(1,-1,-1,-1)

using Mat4 = std::array<std::array<double, 4>, 4>;
using Vec4 = std::array<double, 4>;

inline Mat4 inverse4(Mat4 a)       // Gauss-Jordan with partial pivoting
{
    Mat4 inv{};
    for (int i : IDX) inv[i][i] = 1.0;
    for (int col : IDX) {
        int piv = col;
        for (int r = col + 1; r < 4; ++r) if (std::fabs(a[r][col]) > std::fabs(a[piv][col])) piv = r;
        std::swap(a[col], a[piv]);
        std::swap(inv[col], inv[piv]);
        const double d = a[col][col];
        for (int j : IDX) { a[col][j] /= d; inv[col][j] /= d; }
        for (int r : IDX) if (r != col) {
            const double f = a[r][col];
            for (int j : IDX) { a[r][j] -= f * a[col][j]; inv[r][j] -= f * inv[col][j]; }
        }
    }
    return inv;
}

struct Jet {                                          // metric and its derivatives at one point
    Mat4 g{};                                         // g_ab
    std::array<Mat4, 4> dg{};                         // dg[k][a][b]     = d_k g_ab        (k = 0 is x0)
    std::array<std::array<Mat4, 4>, 4> ddg{};         // ddg[k][l][a][b] = d_k d_l g_ab    (ddg[0][0] is left 0)
};

struct PointOut {
    Mat4 Pdot{};                                      // d^2 g_ab / d x0^2 from the field equations
    Vec4 C{};                                         // gauge constraint C_m = H_m + Gamma_m
    Vec4 Hc{};                                        // Hamiltonian/momentum constraint residual g^{0m}(G_mn[g] - G_mn)
};

// Reduced Einstein equations at one point.
inline bool ghPoint(const Jet& J, const double* src, PointOut& out)
{
    const Mat4 gi = inverse4(J.g);
    if (!(gi[0][0] > 0.0) || !std::isfinite(gi[0][0])) return false;   // (+,-,-,-): x0 must be the time coordinate

    double Gl[4][4][4], Gu[4][4][4], dGl[4][4][4][4], dgi[4][4][4], dGu[4][4][4][4];
    for (int r : IDX) for (int m : IDX) for (int n : IDX)
        Gl[r][m][n] = 0.5 * (J.dg[m][r][n] + J.dg[n][r][m] - J.dg[r][m][n]);
    for (int a : IDX) for (int m : IDX) for (int n : IDX) {
        double s = 0; for (int r : IDX) s += gi[a][r] * Gl[r][m][n];
        Gu[a][m][n] = s;
    }
    for (int l : IDX) for (int a : IDX) for (int r : IDX) {
        double s = 0;
        for (int p : IDX) for (int q : IDX) s += gi[a][p] * J.dg[l][p][q] * gi[q][r];
        dgi[l][a][r] = -s;
    }
    for (int l : IDX) for (int r : IDX) for (int m : IDX) for (int n : IDX)
        dGl[l][r][m][n] = 0.5 * (J.ddg[l][m][r][n] + J.ddg[l][n][r][m] - J.ddg[l][r][m][n]);
    for (int l : IDX) for (int a : IDX) for (int m : IDX) for (int n : IDX) {
        double s = 0;
        for (int r : IDX) s += dgi[l][a][r] * Gl[r][m][n] + gi[a][r] * dGl[l][r][m][n];
        dGu[l][a][m][n] = s;
    }

    // Ricci tensor, same index structure as Tensor4::getRicciTensor
    double R[4][4], Rs = 0;
    for (int m : IDX) for (int n : IDX) {
        double s = 0;
        for (int a : IDX) s += dGu[a][a][m][n] - dGu[n][a][m][a];
        for (int a : IDX) for (int b : IDX) s += Gu[a][a][b] * Gu[b][m][n] - Gu[a][n][b] * Gu[b][m][a];
        R[m][n] = s;
    }
    for (int a : IDX) for (int b : IDX) Rs += gi[a][b] * R[a][b];

    // Gauge constraint C_n = H_n + Gamma_n and its covariant derivative
    const double* H  = src + NG;
    const double* dH = src + NG + 4;                  // dH[4*m + n] = d_m H_n
    double dGam[4][4], C[4];
    for (int n : IDX) {
        double s = 0;
        for (int b : IDX) for (int e : IDX) s += gi[b][e] * Gl[n][b][e];
        C[n] = H[n] + s;
    }
    for (int m : IDX) for (int n : IDX) {
        double s = 0;
        for (int b : IDX) for (int e : IDX) s += dgi[m][b][e] * Gl[n][b][e] + gi[b][e] * dGl[m][n][b][e];
        dGam[m][n] = s;
    }
    double nablaC[4][4];
    for (int m : IDX) for (int n : IDX) {
        double s = dH[4 * m + n] + dGam[m][n];
        for (int l : IDX) s -= Gu[l][m][n] * C[l];
        nablaC[m][n] = s;
    }

    // Source: trace-reversed Einstein tensor (4D)  S = G - 1/2 g tr(G)
    double trG = 0;
    for (int a : IDX) for (int b : IDX) trG += gi[a][b] * src[sidx(a, b)];

    const double pref = -0.5 * gi[0][0];              // coefficient of d^2 g_{mn} / d x0^2
    for (int m : IDX) for (int n : IDX) {
        const double Eq = R[m][n] - 0.5 * (nablaC[m][n] + nablaC[n][m]);
        const double S  = src[sidx(m, n)] - 0.5 * J.g[m][n] * trG;
        out.Pdot[m][n] = (S - Eq) / pref;
    }
    for (int n : IDX) {
        out.C[n] = C[n];
        double s = 0;                                  // g^{0m} (G_mn[g] - G_mn): free of d^2g/dx0^2 (constraint equations)
        for (int m : IDX) s += gi[0][m] * (R[m][n] - 0.5 * J.g[m][n] * Rs - src[sidx(m, n)]);
        out.Hc[n] = s;
    }
    return true;
}

struct Grid {
    int n[3];
    double h[3];
    double lo[3];
    std::size_t cells() const { return std::size_t(n[0]) * n[1] * n[2]; }
    std::size_t id(int i, int j, int k) const {       // periodic wrap
        i = (i % n[0] + n[0]) % n[0];
        j = (j % n[1] + n[1]) % n[1];
        k = (k % n[2] + n[2]) % n[2];
        return (std::size_t(i) * n[1] + j) * n[2] + k;
    }
    double coord(int axis, int index) const { return lo[axis] + index * h[axis]; }
};

// 2nd-order centred differences
inline Jet buildJet(const std::vector<double>& u, const Grid& grid, int i, int j, int k)
{
    Jet J;
    auto at = [&](int di, int dj, int dk, int comp) { return u[NU * grid.id(i + di, j + dj, k + dk) + comp]; };
    const int e[3][3] = {{1, 0, 0}, {0, 1, 0}, {0, 0, 1}};
    for (int a : IDX) for (int b = a; b < 4; ++b) {
        const int s = sidx(a, b);
        const double f0 = at(0, 0, 0, s), P0 = at(0, 0, 0, NG + s);
        double d1[3], dP[3], d2[3][3];
        for (int p = 0; p < 3; ++p) {
            const double fp = at(e[p][0], e[p][1], e[p][2], s), fm = at(-e[p][0], -e[p][1], -e[p][2], s);
            const double Pp = at(e[p][0], e[p][1], e[p][2], NG + s), Pm = at(-e[p][0], -e[p][1], -e[p][2], NG + s);
            d1[p] = (fp - fm) / (2 * grid.h[p]);
            dP[p] = (Pp - Pm) / (2 * grid.h[p]);
            d2[p][p] = (fp - 2 * f0 + fm) / (grid.h[p] * grid.h[p]);
        }
        for (int p = 0; p < 3; ++p) for (int q = p + 1; q < 3; ++q) {
            d2[p][q] = d2[q][p] =
                (at(e[p][0] + e[q][0], e[p][1] + e[q][1], e[p][2] + e[q][2], s)
               - at(e[p][0] - e[q][0], e[p][1] - e[q][1], e[p][2] - e[q][2], s)
               - at(-e[p][0] + e[q][0], -e[p][1] + e[q][1], -e[p][2] + e[q][2], s)
               + at(-e[p][0] - e[q][0], -e[p][1] - e[q][1], -e[p][2] - e[q][2], s)) / (4 * grid.h[p] * grid.h[q]);
        }
        J.g[a][b] = J.g[b][a] = etaInt(a, b) + f0;
        J.dg[0][a][b] = J.dg[0][b][a] = P0;
        for (int p = 0; p < 3; ++p) {
            J.dg[1 + p][a][b] = J.dg[1 + p][b][a] = d1[p];
            J.ddg[0][1 + p][a][b] = J.ddg[0][1 + p][b][a] = dP[p];
            J.ddg[1 + p][0][a][b] = J.ddg[1 + p][0][b][a] = dP[p];
            for (int q = 0; q < 3; ++q) J.ddg[1 + p][1 + q][a][b] = J.ddg[1 + p][1 + q][b][a] = d2[p][q];
        }
    }
    return J;
}

// d(state)/dx0 for state = (h, P). Optionally reports max|C_m| and max|Hc_m| over the grid.
// maxHcInterior: same as maxHc but ignoring the outermost 2 cell layers of every axis that has >= 8 cells (see Result).
inline void rhs(const std::vector<double>& u, const std::vector<double>& src, const Grid& grid,
                std::vector<double>& du, double* maxC = nullptr, double* maxHc = nullptr, double* maxHcInterior = nullptr)
{
    double mc = 0, mh = 0, mhi = 0;
    int bad = 0;
#ifdef _OPENMP
#pragma omp parallel for collapse(2) reduction(max : mc, mh, mhi) reduction(+ : bad) schedule(static)
#endif
    for (int i = 0; i < grid.n[0]; ++i)
        for (int j = 0; j < grid.n[1]; ++j)
            for (int k = 0; k < grid.n[2]; ++k) {
                const std::size_t cell = grid.id(i, j, k);
                PointOut o;
                if (!ghPoint(buildJet(u, grid, i, j, k), &src[NS * cell], o)) { ++bad; continue; }
                for (int a : IDX) for (int b = a; b < 4; ++b) {
                    const int s = sidx(a, b);
                    du[NU * cell + s]      = u[NU * cell + NG + s];   // d h / d x0 = P
                    du[NU * cell + NG + s] = o.Pdot[a][b];            // d P / d x0 from the field equations
                }
                const bool inside = (grid.n[0] < 8 || (i >= 2 && i < grid.n[0] - 2)) && (grid.n[1] < 8 || (j >= 2 && j < grid.n[1] - 2))
                                 && (grid.n[2] < 8 || (k >= 2 && k < grid.n[2] - 2));
                for (int n : IDX) {
                    mc = std::max(mc, std::fabs(o.C[n]));
                    mh = std::max(mh, std::fabs(o.Hc[n]));
                    if (inside) mhi = std::max(mhi, std::fabs(o.Hc[n]));
                }
            }
    if (bad) throw std::runtime_error("MetricSolver: g^{00} <= 0 (or singular metric): x0 is not a time coordinate here");
    if (maxC)  *maxC  = std::max(*maxC, mc);
    if (maxHc) *maxHc = std::max(*maxHc, mh);
    if (maxHcInterior) *maxHcInterior = std::max(*maxHcInterior, mhi);
}

// Evaluate a lambdified function of (x0,x,y,z) at every cell;
inline void sample(SymEngine::LambdaRealDoubleVisitor& fn, const Grid& grid, double x0, int nout, std::vector<double>& dst)
{
    double in[4] = {x0, 0, 0, 0};
    for (int i = 0; i < grid.n[0]; ++i) for (int j = 0; j < grid.n[1]; ++j) for (int k = 0; k < grid.n[2]; ++k) {
        in[1] = grid.coord(0, i); in[2] = grid.coord(1, j); in[3] = grid.coord(2, k);
        fn.call(&dst[std::size_t(nout) * grid.id(i, j, k)], in);
    }
}

inline bool spatiallyUniform(const expression& e, const variable& C2, const variable& C3, const variable& C4)
{
    return !SymEngine::has_symbol(*e, *C2) && !SymEngine::has_symbol(*e, *C3) && !SymEngine::has_symbol(*e, *C4);
}


inline bool allFinite(const std::vector<double>& v)
{
    for (double d : v) if (!std::isfinite(d)) return false;
    return true;
}

// Number of positive / non-positive eigenvalues of a symmetric 4x4 matrix (Jacobi rotations)
inline void signatureCount(Mat4 a, int& npos, int& nneg)
{
    for (int sweep = 0; sweep < 60; ++sweep) {
        double off = 0, total = 0;
        for (int i : IDX) for (int j : IDX) { total += a[i][j] * a[i][j]; if (i != j) off += a[i][j] * a[i][j]; }
        if (off <= 1e-28 * total) break;
        for (int p = 0; p < 3; ++p) for (int q = p + 1; q < 4; ++q) {
            if (a[p][q] == 0.0) continue;
            const double theta = (a[q][q] - a[p][p]) / (2.0 * a[p][q]);
            const double t = (theta >= 0 ? 1.0 : -1.0) / (std::fabs(theta) + std::sqrt(theta * theta + 1.0));
            const double cs = 1.0 / std::sqrt(t * t + 1.0), sn = t * cs;
            for (int k : IDX) { const double u1 = a[k][p], u2 = a[k][q]; a[k][p] = cs * u1 - sn * u2; a[k][q] = sn * u1 + cs * u2; }
            for (int k : IDX) { const double u1 = a[p][k], u2 = a[q][k]; a[p][k] = cs * u1 - sn * u2; a[q][k] = sn * u1 + cs * u2; }
        }
    }
    npos = nneg = 0;
    for (int i : IDX) { if (a[i][i] > 0) ++npos; else ++nneg; }
}

// Throws std::invalid_argument unless g has signature (+,-,-,-) with x0 = c*t timelike (what Tensor4 assumes).
inline void requireLorentzian(const Mat4& g, const std::string& where)
{
    for (int a : IDX) for (int b : IDX)
        if (!std::isfinite(g[a][b])) throw std::invalid_argument("MetricSolver: the metric has a non-finite entry at " + where + ".");
    int npos = 0, nneg = 0;
    signatureCount(g, npos, nneg);
    const bool signatureOk = (npos == 1 && nneg == 3);
    const bool timelike = signatureOk && inverse4(g)[0][0] > 0.0;
    if (signatureOk && timelike) return;
    std::ostringstream os;
    os << "MetricSolver: the metric at " << where << " does not have signature (+,-,-,-) with x0 = c*t as the time coordinate ("
       << npos << " positive and " << nneg << " non-positive eigenvalues"
       << (signatureOk ? ", but the x0 = const slices are not spacelike" : "") << "). Tensor4 uses (+,-,-,-): g_00 > 0 and a negative "
       << "spatial block, e.g. g_ii = -(1 - 2*phi/c^2) for a weak field. A wrong sign makes sqrt(-det g) in "
       << "getEnergyMomentumTensor imaginary, which SymEngine later reports as \"Not Implemented\".";
    throw std::invalid_argument(os.str());
}

// fn.init() with a readable error instead of SymEngine's ("Not Implemented", "LambdaDouble can only represent real valued infinity", ...)
inline void lambdifyOrThrow(SymEngine::LambdaRealDoubleVisitor& fn, const SymEngine::vec_basic& in,
                            const SymEngine::vec_basic& out, bool cse, const char* what)
{
    try {
        fn.init(in, out, cse);
    } catch (const std::exception& e) {
        throw std::invalid_argument(std::string("MetricSolver: could not turn the ") + what + " into real numbers (SymEngine says: \""
            + e.what() + "\"). Common causes: a complex value (e.g. sqrt of a negative number, which happens when the metric does "
            "not have signature (+,-,-,-)), a division by zero (e.g. an averaging volume of 0), or a symbol that is not one of the "
            "four coordinates you passed.");
    }
}

// Throws if any lambdified source value (G, H, dH) is NaN/inf, naming the component and cell.
inline void requireFiniteSources(const std::vector<double>& src, const Grid& grid, double x0, const char* when)
{
    for (std::size_t cell = 0; cell < grid.cells(); ++cell) for (int q = 0; q < NS; ++q) {
        const double v = src[NS * cell + q];
        if (std::isfinite(v)) continue;
        std::ostringstream os;
        os << "MetricSolver: ";
        if (q < NG) { for (int a : IDX) for (int b = a; b < 4; ++b) if (sidx(a, b) == q) os << "G_" << a << b; }
        else if (q < NG + 4) os << "the gauge function H_" << (q - NG);
        else os << "the derivative d_" << ((q - NG - 4) / 4) << " H_" << ((q - NG - 4) % 4);
        const std::size_t k = cell % grid.n[2], j = (cell / grid.n[2]) % grid.n[1], i = cell / (std::size_t(grid.n[1]) * grid.n[2]);
        os << " is not finite (" << v << ") on " << when << " at cell (" << i << "," << j << "," << k << "), x0 = " << x0
           << ". Check for a division by zero (e.g. an averaging volume of 0) or a singular metric.";
        throw std::invalid_argument(os.str());
    }
}

} // namespace metricSolverDetail


namespace MetricCalculator {

struct Settings {
    std::array<double, 3> lo{0, 0, 0};     // periodic box [lo, hi) in x, y, z, METERS. Covers all the distance the
    std::array<double, 3> hi{1, 1, 1};     //objects might travel and then some
    std::array<int, 3> cells{0, 0, 0};     // grid cells per axis: 0 = automatic (1 if everything is uniform in space, else 16); or 1, or >= 4
    double x0Start = 0;                    // x0 = c*t of the start slice [m]
    double duration = 0;                   // evolve this far in x0 [m]. 0 = no evolution: the local solution on the start slice
    // ---- free data that G cannot determine --------------------------------------------------------------------
    std::optional<Tensor4> initialData;    // metric on the start slice; its value and d/dx0 at x0Start are used.
    bool expanding = true;                 // automatic Friedmann data only: expanding (true) or collapsing (false)
    std::optional<std::array<expression, 4>> gaugeSource;   // H_mu(x0,x,y,z), lower index. Default: keep the coordinates of
                                           // the initial data (H = -Gamma[initialData]); zeros give harmonic coordinates
    // ---- output -----------------------------------------------------------------------------------------------
    std::optional<std::array<double, 3>> expandAt;   // (x,y,z) about which the returned Tensor4 is expanded. Default: box centre
    std::string coordinateSystem = "Minkowski";      // label stored in the returned Tensor4
    // ---- numerics ---------------------------------------------------------------------------------------------
    double cfl = 0.25;                     // step = cfl * smallest cell size (RK4 is stable up to ~0.8)
    int steps = 0;                         // 0 = from cfl (200 if no axis has more than one cell)
    bool cse = true;                       // common-subexpression elimination when lambdifying
    bool verbose = false;                  // print a summary through logConsole (warnings are always printed)
};

struct Result {
    metricSolverDetail::Grid grid{};
    std::string coordinateSystem;
    std::string initialDataKind;                      // what was used as initial data
    double x0End = 0;
    std::vector<double> state;                        // per cell: h = g - eta (10, upper triangle), d g/d x0 (10)
    std::vector<double> d2t;                          // per cell: d^2 g / d x0^2 (10) from the field equations
    double gaugeViolation = 0;                        // max |C_mu| at x0End: ~0 only if G was a valid Einstein tensor
    double initialGaugeViolation = 0;                 // same at x0Start (should be ~0: H must match the initial data)
    double initialConstraintResidual = 0;             // max |g^{0m}(G_mn[g0] - G_mn)| over the whole box at x0Start [1/m^2]
    double initialConstraintResidualInterior = 0;     // same, ignoring the outermost 2 cell layers. If this is small but the whole-box value is
                                                      // large, the initial data are not periodic (the box faces see a jump): see Settings
    double sourceScale = 0;                           // max |G_mn| at x0Start [1/m^2], to judge the residual against

    // Metric at (x,y,z) on the final slice (trilinear interpolation, periodic).
    [[nodiscard]] std::array<std::array<double, 4>, 4> metricAt(double x, double y, double z) const {
        using namespace metricSolverDetail;
        const double p[3] = {x, y, z};
        int i0[3]; double f[3];
        for (int a = 0; a < 3; ++a) {
            const double s = (p[a] - grid.lo[a]) / grid.h[a], fl = std::floor(s);
            i0[a] = static_cast<int>(fl); f[a] = s - fl;
        }
        std::array<std::array<double, 4>, 4> g{};
        for (int di = 0; di < 2; ++di) for (int dj = 0; dj < 2; ++dj) for (int dk = 0; dk < 2; ++dk) {
            const double w = (di ? f[0] : 1 - f[0]) * (dj ? f[1] : 1 - f[1]) * (dk ? f[2] : 1 - f[2]);
            const std::size_t cell = grid.id(i0[0] + di, i0[1] + dj, i0[2] + dk);
            for (int a : IDX) for (int b = a; b < 4; ++b) g[a][b] += w * state[NU * cell + sidx(a, b)];
        }
        for (int a : IDX) for (int b = a; b < 4; ++b) { g[a][b] += etaInt(a, b); g[b][a] = g[a][b]; }
        return g;
    }

    // Same as Tensor4::toMat4 (float, column-major) but from the numerical solution
    [[nodiscard]] glm::mat4 metricMat4(double x, double y, double z) const {
        const auto g = metricAt(x, y, z);
        glm::mat4 m(0.0f);
        for (int i = 0; i < 4; i++) for (int j = 0; j < 4; j++) m[j][i] = static_cast<float>(g[i][j]);
        return m;
    }

    // Symbolic Tensor4: 2nd-order Taylor polynomial in (C1..C4) about the grid cell nearest to (x,y,z) at x0End.
    // Uses the metric, all first derivatives and all second derivatives (d^2/dx0^2 from the field equations).
    [[nodiscard]] Tensor4 toTensor4(const variable& C1, const variable& C2, const variable& C3, const variable& C4,
                                    double x, double y, double z) const {
        using namespace metricSolverDetail;
        const variable* vars[4] = {&C1, &C2, &C3, &C4};
        const double p[3] = {x, y, z};
        int idx[3];
        for (int a = 0; a < 3; ++a) idx[a] = static_cast<int>(std::lround((p[a] - grid.lo[a]) / grid.h[a]));
        Jet J = buildJet(state, grid, idx[0], idx[1], idx[2]);
        const std::size_t cell = grid.id(idx[0], idx[1], idx[2]);
        for (int a : IDX) for (int b = a; b < 4; ++b)
            J.ddg[0][0][a][b] = J.ddg[0][0][b][a] = d2t[NG * cell + sidx(a, b)];
        const double centre[4] = {x0End, grid.coord(0, idx[0]), grid.coord(1, idx[1]), grid.coord(2, idx[2])};
        expression d[4];
        for (int m : IDX)
            d[m] = centre[m] == 0.0 ? expression(*vars[m]) : SymEngine::sub(*vars[m], SymEngine::real_double(centre[m]));
        Tensor4 out("Metric (numerical, 2nd-order Taylor)", coordinateSystem, 2, 0);
        for (int a : IDX) for (int b : IDX) {
            expression sum = SymEngine::real_double(J.g[a][b]);
            for (int m : IDX) {
                if (J.dg[m][a][b] != 0.0)
                    sum = SymEngine::add(sum, SymEngine::mul(SymEngine::real_double(J.dg[m][a][b]), d[m]));
            }
            for (int m : IDX) for (int n : IDX) {
                if (J.ddg[m][n][a][b] != 0.0)
                    sum = SymEngine::add(sum, SymEngine::mul(SymEngine::real_double(0.5 * J.ddg[m][n][a][b]),
                                                             SymEngine::mul(d[m], d[n])));
            }
            out.entries[a][b] = sum;
        }
        return out;
    }
};

// Evaluates the metric at the point `at` = (x0, x, y, z) and throws std::invalid_argument with a plain explanation unless it has
// signature (+,-,-,-). (A wrong sign otherwise surfaces much later as SymEngine's "Not Implemented".)
inline void requireLorentzian(const Tensor4& metric, const variable& C1, const variable& C2, const variable& C3,
                              const variable& C4, const std::array<double, 4>& at = {0, 0, 0, 0})
{
    using namespace metricSolverDetail;
    const SymEngine::vec_basic in{C1, C2, C3, C4};
    SymEngine::vec_basic out(NG);
    for (int a = 0; a < 4; ++a) for (int b = a; b < 4; ++b) out[sidx(a, b)] = metric.entries[a][b];
    SymEngine::LambdaRealDoubleVisitor fn;
    lambdifyOrThrow(fn, in, out, false, "metric");
    double res[NG];
    fn.call(res, at.data());
    Mat4 g{};
    for (int a = 0; a < 4; ++a) for (int b = a; b < 4; ++b) g[a][b] = g[b][a] = res[sidx(a, b)];
    std::ostringstream where;
    where << "(x0,x,y,z) = (" << at[0] << ", " << at[1] << ", " << at[2] << ", " << at[3] << ")";
    metricSolverDetail::requireLorentzian(g, where.str());
}

// Gauge functions H_mu = -Gamma_mu[metric] = -g^{ab} Gamma_{mu ab}: they keep the coordinates of a reference metric.
inline std::array<expression, 4> gaugeFromMetric(const Tensor4& metric, const variable& C1, const variable& C2,
                                                 const variable& C3, const variable& C4)
{
    const variable* vars[4] = {&C1, &C2, &C3, &C4};
    const Tensor4 inv = metric.getInverse();
    std::array<expression, 4> H;
    for (int n = 0; n < 4; n++) {
        expression sum = SymEngine::zero;
        for (int b = 0; b < 4; b++) {
            for (int e = 0; e < 4; e++) {
                const expression Gl = SymEngine::mul(SymEngine::rational(1, 2),
                    SymEngine::sub(SymEngine::add(metric.entries[n][e]->diff(*vars[b]),
                                                  metric.entries[n][b]->diff(*vars[e])),
                                   metric.entries[b][e]->diff(*vars[n])));
                sum = SymEngine::add(sum, SymEngine::mul(inv.entries[b][e], Gl));
            }
        }
        H[n] = SymEngine::neg(sum);
    }
    return H;
}

// Weak-field metric of smoothed point masses, signature (+,-,-,-), as a SYMBOLIC function of (x, y, z):
//     g_00 = 1 + 2 phi/c^2,   g_ii = -(1 - 2 phi/c^2),   phi = -sum_a G m_a / sqrt(|x - x_a|^2 + r_a^2)
// smoothing: MINIMUM smoothing length [m]; each body uses max(its radius, smoothing). Give getEnergyMomentumTensor(metric, x, y, z, smoothing) the same value.
// Valid while |phi|/c^2 << 1 and speeds << c. `bodies` is any range of pointers with getX/getY/getZ/getMass/getRadius.
template <class Bodies>
inline Tensor4 weakFieldMetric(const Bodies& bodies, const variable& x, const variable& y, const variable& z,
                               const std::string& coordinateSystem = "Minkowski", double smoothing = 0.0)
{
    auto sq = [](const expression& e) { return SymEngine::mul(e, e); };
    auto shifted = [](const variable& v, double p) { return SymEngine::sub(v, SymEngine::real_double(p)); };
    expression phi = SymEngine::zero;
    for (const auto& b : bodies) {
        const expression r2 = SymEngine::add(SymEngine::add(sq(shifted(x, b->getX())), sq(shifted(y, b->getY()))),
                                             SymEngine::add(sq(shifted(z, b->getZ())), SymEngine::real_double(std::max(b->getRadius(), smoothing) * std::max(b->getRadius(), smoothing))));
        phi = SymEngine::sub(phi, SymEngine::div(SymEngine::real_double(::G * b->getMass()), SymEngine::sqrt(r2)));
    }
    const expression twoPhi = SymEngine::mul(SymEngine::real_double(2.0 / (double(::c) * double(::c))), phi);   // 2 phi / c^2
    Tensor4 g("Weak-field metric", coordinateSystem, 2, 0);
    g.entries[0][0] = SymEngine::add(SymEngine::integer(1), twoPhi);
    for (int i = 1; i < 4; ++i) g.entries[i][i] = SymEngine::neg(SymEngine::sub(SymEngine::integer(1), twoPhi));
    return g;
}

// Chooses a box, cell count and smoothing length
//   box     : a cube centred on the bodies, half-side = max(boxFactor * (half the extent of the bodies incl. their radii), 10 * largest radius)
//   cells   : cellsPerAxis in every direction (cost grows as cells^3)
//   smoothing: 3 cell sizes, so every body is smoothed over at least 3 cells (a body bigger than that keeps its own radius)
struct GridPlan {
    Settings settings;               // lo, hi and cells filled in; everything else default
    double smoothing = 0;            // [m]
    double cellSize = 0;             // [m]
    double distanceToFaces = 0;      // [m] from the outermost body surface to the nearest box face
};

template <class Bodies>
inline GridPlan planGrid(const Bodies& bodies, int cellsPerAxis = 32, double boxFactor = 3.0)
{
    if (cellsPerAxis < 8) throw std::invalid_argument("MetricSolver::planGrid: use at least 8 cells per axis");
    double lo[3] = {1e300, 1e300, 1e300}, hi[3] = {-1e300, -1e300, -1e300}, rmax = 0;
    bool any = false;
    for (const auto& b : bodies) {
        const double p[3] = {b->getX(), b->getY(), b->getZ()}, r = b->getRadius();
        for (int a = 0; a < 3; ++a) { lo[a] = std::min(lo[a], p[a] - r); hi[a] = std::max(hi[a], p[a] + r); }
        rmax = std::max(rmax, r);
        any = true;
    }
    if (!any) throw std::invalid_argument("MetricSolver::planGrid: there are no bodies");
    double halfExtent = 0;
    for (int a = 0; a < 3; ++a) halfExtent = std::max(halfExtent, 0.5 * (hi[a] - lo[a]));
    const double halfSide = std::max(boxFactor * halfExtent, 10.0 * rmax);
    GridPlan plan;
    for (int a = 0; a < 3; ++a) {
        const double mid = 0.5 * (lo[a] + hi[a]);
        plan.settings.lo[a] = mid - halfSide;
        plan.settings.hi[a] = mid + halfSide;
        plan.settings.cells[a] = cellsPerAxis;
    }
    plan.cellSize = 2.0 * halfSide / cellsPerAxis;
    plan.smoothing = 3.0 * plan.cellSize;
    plan.distanceToFaces = halfSide - halfExtent;
    return plan;
}

// H_mu = 0: harmonic coordinates
inline std::array<expression, 4> harmonicGauge()
{
    return {expression(SymEngine::zero), expression(SymEngine::zero), expression(SymEngine::zero), expression(SymEngine::zero)};
}

// Full solver: returns the numerical solution and diagnostics. getMetric() below wraps it.
inline Result solve(const Tensor4& einstein, const variable& C1, const variable& C2, const variable& C3,
                    const variable& C4, const Settings& s = Settings())
{
    using namespace metricSolverDetail;
    const variable* vars[4] = {&C1, &C2, &C3, &C4};

    //validate
    if (!(s.duration >= 0)) throw std::invalid_argument("MetricSolver: duration must be >= 0");
    if (!(s.cfl > 0 && s.cfl <= 0.5)) throw std::invalid_argument("MetricSolver: cfl must be in (0, 0.5]");
    for (int a = 0; a < 3; ++a) {
        if (!(s.hi[a] > s.lo[a])) throw std::invalid_argument("MetricSolver: hi must be larger than lo");
        if (s.cells[a] < 0 || (s.cells[a] > 1 && s.cells[a] < 4))
            throw std::invalid_argument("MetricSolver: cells must be 0 (automatic), 1 (ignorable axis) or >= 4");
    }

    //one cell per axis is enough when nothing depends on x, y, z
    bool uniform = true;
    for (int a = 0; a < 4; ++a) for (int b = a; b < 4; ++b) {
        uniform = uniform && spatiallyUniform(einstein.entries[a][b], C2, C3, C4);
        if (s.initialData) uniform = uniform && spatiallyUniform(s.initialData->entries[a][b], C2, C3, C4);
    }
    if (s.gaugeSource) for (int n = 0; n < 4; ++n) uniform = uniform && spatiallyUniform((*s.gaugeSource)[n], C2, C3, C4);

    Grid grid{};
    double hmin = 0;
    for (int a = 0; a < 3; ++a) {
        grid.n[a] = s.cells[a] > 0 ? s.cells[a] : (uniform ? 1 : 16);
        grid.lo[a] = s.lo[a];
        grid.h[a] = (s.hi[a] - s.lo[a]) / grid.n[a];
        if (grid.n[a] > 1 && (hmin == 0 || grid.h[a] < hmin)) hmin = grid.h[a];
    }
    const std::size_t N = grid.cells();
    const int steps = s.duration == 0 ? 0
                    : (s.steps > 0 ? s.steps : (hmin > 0 ? static_cast<int>(std::ceil(s.duration / (s.cfl * hmin))) : 200));
    const double dt = steps > 0 ? s.duration / steps : 0.0;

    // initial data and gauge
    Tensor4 initTensor;                                // default Tensor4 = diag(1,-1,-1,-1)
    std::array<expression, 4> H = harmonicGauge();
    std::string kind;
    if (s.initialData) {
        initTensor = *s.initialData;
        kind = "user-supplied";
        H = s.gaugeSource ? *s.gaugeSource : gaugeFromMetric(initTensor, C1, C2, C3, C4);
    } else {
        // Look at G on the start slice and pick data that satisfy the Einstein constraints (which involve only G_0nu).
        const SymEngine::vec_basic in0{C1, C2, C3, C4};
        SymEngine::vec_basic gExpr(NG);
        for (int a = 0; a < 4; ++a) for (int b = a; b < 4; ++b) gExpr[sidx(a, b)] = einstein.entries[a][b];
        SymEngine::LambdaRealDoubleVisitor gFn;
        lambdifyOrThrow(gFn, in0, gExpr, s.cse, "Einstein tensor");
        std::vector<double> G0(NG * N);
        sample(gFn, grid, s.x0Start, NG, G0);
        for (double v : G0) if (!std::isfinite(v))
            throw std::invalid_argument("MetricSolver: the Einstein tensor is not finite on the start slice (division by zero, e.g. an "
                                        "averaging volume of 0, or a singular metric).");

        double scale = 0, g0nu = 0, g0i = 0, spread = 0;
        for (std::size_t cell = 0; cell < N; ++cell) {
            for (int q = 0; q < NG; ++q) {
                scale  = std::max(scale, std::fabs(G0[NG * cell + q]));
                spread = std::max(spread, std::fabs(G0[NG * cell + q] - G0[q]));
            }
            for (int nu = 0; nu < 4; ++nu) g0nu = std::max(g0nu, std::fabs(G0[NG * cell + sidx(0, nu)]));
            for (int i = 1; i < 4; ++i)    g0i  = std::max(g0i,  std::fabs(G0[NG * cell + sidx(0, i)]));
        }
        const double tol = 1e-9 * scale, G00 = G0[sidx(0, 0)];
        if (g0nu <= tol) {
            kind = "Minkowski (G_0nu = 0 on the start slice)";
        } else if (spread <= tol && g0i <= tol && G00 > 0) {
            // Flat Friedmann data: g = diag(1, -a^2, -a^2, -a^2), a = 1 + hub*(x0 - x0Start). The Hamiltonian constraint
            // G_00 = 3 hub^2 fixes |hub|; the momentum constraint holds because G_0i = 0.
            const double hub = (s.expanding ? 1.0 : -1.0) * std::sqrt(G00 / 3.0);
            const expression dx = s.x0Start == 0.0 ? expression(C1) : SymEngine::sub(C1, SymEngine::real_double(s.x0Start));
            const expression a = SymEngine::add(SymEngine::integer(1), SymEngine::mul(SymEngine::real_double(hub), dx));
            initTensor = Tensor4("Flat FLRW start", s.coordinateSystem, 2, 0);
            initTensor.entries[0][0] = SymEngine::integer(1);
            for (int i = 1; i < 4; ++i) initTensor.entries[i][i] = SymEngine::neg(SymEngine::mul(a, a));
            H[0] = SymEngine::div(SymEngine::mul(SymEngine::integer(3), SymEngine::real_double(hub)), a);   // -Gamma_0
            std::ostringstream os;
            os << "flat Friedmann data, " << (s.expanding ? "expanding" : "collapsing") << ", d(ln a)/dx0 = " << hub;
            kind = os.str();
        } else {
            throw std::invalid_argument(
                "MetricSolver: no initial data were given and none can be chosen automatically. Automatic data exist only "
                "if G_0nu = 0 on the start slice (Minkowski start), or if G is uniform in space with G_00 > 0 and G_0i = 0 "
                "(flat Friedmann start). Otherwise set Settings::initialData to a metric that satisfies the Hamiltonian and "
                "momentum constraints.");
        }
        if (s.gaugeSource) H = *s.gaugeSource;
    }

    // symbolic -> numeric: lambdify G, H, dH and the initial data once
    SymEngine::vec_basic in{C1, C2, C3, C4}, srcExpr(NS), initExpr(NU);
    for (int a = 0; a < 4; a++) for (int b = a; b < 4; b++) {
        srcExpr[sidx(a, b)]       = einstein.entries[a][b];
        // store h = g - eta; expand() cancels the "1" exactly so tiny deviations survive
        initExpr[sidx(a, b)]      = SymEngine::expand(SymEngine::sub(initTensor.entries[a][b], SymEngine::integer(etaInt(a, b))));
        initExpr[NG + sidx(a, b)] = initTensor.entries[a][b]->diff(C1);
    }
    for (int n = 0; n < 4; n++) {
        srcExpr[NG + n] = H[n];
        for (int m = 0; m < 4; m++) srcExpr[NG + 4 + 4 * m + n] = H[n]->diff(*vars[m]);
    }
    SymEngine::LambdaRealDoubleVisitor srcFn, initFn;
    lambdifyOrThrow(srcFn, in, srcExpr, s.cse, "Einstein tensor and gauge functions");
    lambdifyOrThrow(initFn, in, initExpr, s.cse, "initial data");

    // ---- start slice and diagnostics -----------------------------------------------------------------------------
    std::vector<double> u(NU * N), k1(NU * N), k2(NU * N), k3(NU * N), k4(NU * N), tmp(NU * N);
    std::vector<double> s0(NS * N), sh(NS * N), s1(NS * N);   // sources at x0, x0+dt/2, x0+dt
    sample(initFn, grid, s.x0Start, NU, u);
    sample(srcFn, grid, s.x0Start, NS, s0);
    requireFiniteSources(s0, grid, s.x0Start, "the start slice");
    if (!allFinite(u)) throw std::invalid_argument("MetricSolver: the initial data are not finite (check initialData for a division by zero).");
    for (std::size_t cell = 0; cell < N; ++cell) {           // the initial metric must be Lorentzian (+,-,-,-) everywhere
        Mat4 g0{};
        for (int a = 0; a < 4; ++a) for (int b = a; b < 4; ++b) g0[a][b] = g0[b][a] = etaInt(a, b) + u[NU * cell + sidx(a, b)];
        metricSolverDetail::requireLorentzian(g0, "cell " + std::to_string(cell) + " of the initial data");
    }

    Result res;
    res.grid = grid;
    res.coordinateSystem = s.coordinateSystem;
    res.initialDataKind = kind;
    res.x0End = s.x0Start + s.duration;
    for (std::size_t cell = 0; cell < N; ++cell)
        for (int q = 0; q < NG; ++q) res.sourceScale = std::max(res.sourceScale, std::fabs(s0[NS * cell + q]));
    {
        std::vector<double> du(NU * N);
        rhs(u, s0, grid, du, &res.initialGaugeViolation, &res.initialConstraintResidual, &res.initialConstraintResidualInterior);
    }
    if (s.initialData && res.initialConstraintResidualInterior > 0.5 * res.sourceScale && res.initialConstraintResidualInterior > 0) {
        std::stringstream ss;
        ss << "MetricSolver WARNING: the initial data violate the Hamiltonian/momentum constraints by "
           << res.initialConstraintResidualInterior << " 1/m^2 (max|G| = " << res.sourceScale
           << "); the result will not solve G[g] = G.\n";
        logConsole(ss);
    } else if (s.initialData && s.duration > 0 && res.initialConstraintResidual > 2.0 * res.initialConstraintResidualInterior
               && res.initialConstraintResidual > 0.05 * res.sourceScale) {
        std::stringstream ss;
        ss << "MetricSolver NOTE: the initial data are fine in the interior (residual " << res.initialConstraintResidualInterior
           << " 1/m^2) but not at the box faces (" << res.initialConstraintResidual << " 1/m^2): they are not periodic, e.g. the field of one "
           << "isolated body. The error spreads inward at the speed of light, so keep duration smaller than the distance from the bodies to "
           << "the nearest face, or use a larger box.\n";
        logConsole(ss);
    }

    // RK4 evolution in x0
    for (int step = 0; step < steps; ++step) {
        const double x0 = s.x0Start + step * dt;
        sample(srcFn, grid, x0 + 0.5 * dt, NS, sh);
        sample(srcFn, grid, x0 + dt, NS, s1);
        requireFiniteSources(sh, grid, x0 + 0.5 * dt, "a later slice");
        requireFiniteSources(s1, grid, x0 + dt, "a later slice");
        rhs(u, s0, grid, k1);
        for (std::size_t q = 0; q < u.size(); ++q) tmp[q] = u[q] + 0.5 * dt * k1[q];
        rhs(tmp, sh, grid, k2);
        for (std::size_t q = 0; q < u.size(); ++q) tmp[q] = u[q] + 0.5 * dt * k2[q];
        rhs(tmp, sh, grid, k3);
        for (std::size_t q = 0; q < u.size(); ++q) tmp[q] = u[q] + dt * k3[q];
        rhs(tmp, s1, grid, k4);
        for (std::size_t q = 0; q < u.size(); ++q) u[q] += dt / 6.0 * (k1[q] + 2 * k2[q] + 2 * k3[q] + k4[q]);
        s0.swap(s1);
        if (!std::isfinite(u[0])) throw std::runtime_error("MetricSolver: solution blew up (check G, initial data, gauge)");
    }

    //final slice: store state, d^2 g/dx0^2 and the gauge-constraint violation
    std::vector<double> du(NU * N);
    double mc = 0, mh = 0;
    rhs(u, s0, grid, du, &mc, &mh);
    res.gaugeViolation = mc;
    res.d2t.resize(NG * N);
    for (std::size_t cell = 0; cell < N; ++cell)
        for (int q = 0; q < NG; ++q) res.d2t[NG * cell + q] = du[NU * cell + NG + q];
    res.state = std::move(u);

    if (s.verbose) {
        std::stringstream ss;
        ss << "MetricSolver: " << grid.n[0] << "x" << grid.n[1] << "x" << grid.n[2] << " cells, " << steps
           << " RK4 steps, initial data: " << kind << "\n"
           << "  start slice : gauge violation " << res.initialGaugeViolation << ", constraint residual "
           << res.initialConstraintResidual << " (interior " << res.initialConstraintResidualInterior << ", max|G| = " << res.sourceScale << ")\n"
           << "  end slice   : gauge violation " << res.gaugeViolation
           << "  (should drop ~4x per grid doubling if G is a valid Einstein tensor)\n";
        logConsole(ss);
    }
    return res;
}

// Analytic metric sampled on a grid, in the same layout as a solver Result (h = g - eta, time derivatives 0). Used to measure the
// discretisation error of a known field, see metricAroundBody().
inline Result sampleMetricOnGrid(const Tensor4& metric, const metricSolverDetail::Grid& grid, const variable& C1, const variable& C2,
                                 const variable& C3, const variable& C4, const std::string& coordinateSystem, double x0)
{
    using namespace metricSolverDetail;
    const SymEngine::vec_basic in{C1, C2, C3, C4};
    SymEngine::vec_basic out(NU);
    for (int a = 0; a < 4; ++a) for (int b = a; b < 4; ++b) {
        out[sidx(a, b)] = SymEngine::expand(SymEngine::sub(metric.entries[a][b], SymEngine::integer(etaInt(a, b))));
        out[NG + sidx(a, b)] = SymEngine::integer(0);
    }
    SymEngine::LambdaRealDoubleVisitor fn;
    lambdifyOrThrow(fn, in, out, true, "analytic metric");
    Result res;
    res.grid = grid;
    res.coordinateSystem = coordinateSystem;
    res.x0End = x0;
    res.state.assign(NU * grid.cells(), 0.0);
    res.d2t.assign(NG * grid.cells(), 0.0);
    sample(fn, grid, x0, NU, res.state);
    return res;
}

// Gets individual metric around body (approx)
template <class Body>
inline Tensor4 metricAroundBody(const Result& r, const Body& body, const variable& C1, const variable& C2, const variable& C3,
                                const variable& C4, double smoothing = 0.0)
{
    const double xa = body.getX(), ya = body.getY(), za = body.getZ();
    const Tensor4 total = r.toTensor4(C1, C2, C3, C4, xa, ya, za);                       // solver metric, polynomial about the nearest node
    const std::array<const Body*, 1> only{&body};
    const Tensor4 selfExact = weakFieldMetric(only, C2, C3, C4, r.coordinateSystem, smoothing);   // this body's own field, analytic
    const Result selfOnGrid = sampleMetricOnGrid(selfExact, r.grid, C1, C2, C3, C4, r.coordinateSystem, r.x0End);
    const Tensor4 selfGrid = selfOnGrid.toTensor4(C1, C2, C3, C4, xa, ya, za);           // the same field as the grid represents it
    Tensor4 out("Metric around body (self-field corrected)", r.coordinateSystem, 2, 0);
    for (int a = 0; a < 4; ++a) for (int b = 0; b < 4; ++b)
        out.entries[a][b] = SymEngine::add(SymEngine::sub(total.entries[a][b], selfGrid.entries[a][b]), selfExact.entries[a][b]);
    return out;
}

//call this function to solve for metric
inline Tensor4 getMetric(const Tensor4& Einstein, const variable& C1, const variable& C2, const variable& C3,
                         const variable& C4, const Settings& settings = Settings())
{
    const Result r = solve(Einstein, C1, C2, C3, C4, settings);
    std::array<double, 3> at;
    for (int a = 0; a < 3; ++a) at[a] = settings.expandAt ? (*settings.expandAt)[a] : 0.5 * (settings.lo[a] + settings.hi[a]);
    return r.toTensor4(C1, C2, C3, C4, at[0], at[1], at[2]);
}

} // namespace MetricSolver