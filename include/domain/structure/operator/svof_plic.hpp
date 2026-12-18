#ifndef _SVOF_PLIC_HPP
#define _SVOF_PLIC_HPP

#include "domain/base/base_operator.hpp"
#include "domain/structure/field/sfield.hpp"
#include "domain/structure/field/sfield_center.hpp"
#include "domain/structure/field/sfield_object.hpp"
#include "domain/structure/field/svector_face.hpp"
#include "domain/structure/operator/sapply_bc.hpp"
#include "domain/structure/grid/uniform.hpp"
#include "domain/structure/ghost/regular.hpp"
#include "domain/structure/order/xyz.hpp"
#include "domain/structure/stencil/sstencil_2x2.hpp"
#include "domain/structure/stencil/sstencil_3x3.hpp"

#include "geometry/fraction/piecewise_linear.hpp"



#include <array>
#include <cmath>
#include <limits>
#include <memory>
#include <string>
#include <type_traits>

namespace carpio{

template<class FIELD>
auto ReconstructInterfacePLIC(
        const FIELD& field, const BoundaryIndex& bi, std::string method,
        SFieldCenterTag){
    EXPAND_FIELD_TAG(FIELD); 
    return _SReconstructInterfacePLIC(field, bi, method, 
           ValueTag(), GridTag(), GhostTag(), OrderTag(), DimTag());
}


// implementation
// Scardovelli, R., Zaleski, S., 2003. 
// Interface reconstruction with least‐square fit and split Eulerian–Lagrangian advection. 
// Numerical Methods in Fluids 41, 251–274. https://doi.org/10.1002/fld.431


template<class FIELD>
auto _SCornerGrad(
    const FIELD& field, const BoundaryIndex& bi,
    const typename FIELD::Index& idx, 
    const CornerDirection& dir, Dim2Tag){
    EXPAND_FIELD(FIELD);

    std::array<ValueType, 2> normal{{ValueType(0), ValueType(0)}};
    typedef SStencil2x2_<ValueType> Stencil;

    Stencil stencil(dir);
    stencil.set_value(field, idx, bi);
    
    normal[0] = -(stencil.grad(field, _X_));
    normal[1] = -(stencil.grad(field, _Y_));
    return normal;
}


// Parker and Youngs' Method
template<class FIELD>
auto _SPLICYoungsNormal(
    const FIELD& field, const BoundaryIndex& bi,
    const typename FIELD::Index& idx, Dim2Tag){
    EXPAND_FIELD(FIELD);
    EXPAND_FIELD_TAG(FIELD);

    std::array<ValueType, 2> normal{{ValueType(0), ValueType(0)}};

    std::array<CornerDirection, 4> corner_dirs{
        CornerDirection(_X_, _M_, _Y_, _M_),
        CornerDirection(_X_, _P_, _Y_, _M_),
        CornerDirection(_X_, _M_, _Y_, _P_),
        CornerDirection(_X_, _P_, _Y_, _P_)};
    
    
    for(auto& dir : corner_dirs){
        auto n = _SCornerGrad(field, bi, idx, dir, DimTag());
        normal[0] += n[0];
        normal[1] += n[1];
    }
    normal[0] /= 4.0;
    normal[1] /= 4.0;
    return normal;
}

// Centered Columns Scheme (CCS)
template<class FIELD>
auto _SPLICCCSNormal(
    const FIELD& field, const BoundaryIndex& bi,
    const typename FIELD::Index& idx, Dim2Tag){
    EXPAND_FIELD(FIELD);
    EXPAND_FIELD_TAG(FIELD);
    // static_assert(std::is_same<GridTag, SGridUniformTag>::value,
            //   "_SPLICCCSNormal requires FIELD::GridTag to be SGridUniformTag");
    
    std::array<ValueType, 2> normal{{ValueType(0), ValueType(0)}};

    typedef SStencil3x3_<ValueType> Stencil;

    Stencil stencil;
    stencil.set_value(field, idx, bi);

    auto mxc = -(stencil.sum_y(_P_) - stencil.sum_y(_M_)) * 0.5;
    auto myc = -(stencil.sum_x(_P_) - stencil.sum_x(_M_)) * 0.5;

    if(std::abs(mxc) < std::abs(myc)){
        normal[0] = mxc;
        normal[1] = 1.0 * Sign(myc);
    }else{
        normal[0] = 1.0 * Sign(mxc);
        normal[1] = myc;
    }
    return normal;
}
  

// Pilliod and Puckett (2004), Eqs. (9)-(11). The sums are in cell units.
// A missing orientation leaves the corresponding three candidates at zero.
template<class T>
auto _SPLICELVIRACandidates(const SStencil3x3_<T>& stencil){
    using Normal = std::array<T, 2>;
    std::array<Normal, 6> candidates{};
    const T hm = stencil.sum_y(_M_);
    const T hc = stencil.sum_y(_C_);
    const T hp = stencil.sum_y(_P_);
    const T wm = stencil.sum_x(_M_);
    const T wc = stencil.sum_x(_C_);
    const T wp = stencil.sum_x(_P_);
    const T sx = T(Sign(hm - hp));
    const T sy = T(Sign(wm - wp));
    if(sy != T(0)){
        candidates[0] = {hm - hc, sy};
        candidates[1] = {(hm - hp) / T(2), sy};
        candidates[2] = {hc - hp, sy};
    }
    if(sx != T(0)){
        candidates[3] = {sx, wm - wc};
        candidates[4] = {sx, (wm - wp) / T(2)};
        candidates[5] = {sx, wc - wp};
    }
    return candidates;
}

// Squared L2 error from Scardovelli and Zaleski (2003), Eq. (4).
template<class T>
T _SPLICELVIRAError(const SStencil3x3_<T>& stencil,
                    const std::array<T, 2>& normal, T dx, T dy){
    const auto [nx, ny] = normal;
    const T alpha = CalAlpha(stencil(1, 1), nx, ny, dx, dy);
    if(!std::isfinite(alpha)){
        return std::numeric_limits<T>::infinity();
    }
    T error = 0;
    for(int q = -1; q <= 1; ++q){
        for(int p = -1; p <= 1; ++p){
            if(p == 0 && q == 0){
                continue;
            }
            // Translate the same line to the neighbor's lower-left origin.
            const T local_alpha = alpha - nx * T(p) * dx - ny * T(q) * dy;
            const T predicted = FractionVolume(nx, ny, local_alpha, dx, dy) / (dx * dy);
            const T residual = predicted - stencil(p + 1, q + 1);
            error += residual * residual;
        }
    }
    return error;
}

template<class FIELD>
auto _SPLICELVIRANormal(
    const FIELD& field, const BoundaryIndex& bi,
    const typename FIELD::Index& idx, Dim2Tag){
    using T = typename FIELD::ValueType;
    using Normal = std::array<T, 2>;
    SStencil3x3_<T> stencil;
    stencil.set_value(field, idx, bi);
    for(St j = 0; j < 3; ++j){
        for(St i = 0; i < 3; ++i){
            if(!std::isfinite(stencil(i, j))){
                return Normal{};
            }
        }
    }

    const T dx = field.grid().s_(_X_, idx);
    const T dy = field.grid().s_(_Y_, idx);
    const T tol = DefaultTolerance<T>();
    Normal best{};
    T best_error = std::numeric_limits<T>::infinity();
    for(const auto& normal : _SPLICELVIRACandidates(stencil)){
        const auto [nx, ny] = normal;
        if(!std::isfinite(nx) || !std::isfinite(ny) ||
           (std::abs(nx) <= tol && std::abs(ny) <= tol)){
            continue;
        }
        const T error = _SPLICELVIRAError(stencil, normal, dx, dy);
        // Strict comparison keeps the first candidate in a tie.
        if(std::isfinite(error) && error < best_error){
            best = normal;
            best_error = error;
        }
    }
    if(!std::isfinite(best_error)){
        best = _SPLICYoungsNormal(field, bi, idx, Dim2Tag{});
        if(!std::isfinite(best[0]) || !std::isfinite(best[1])){
            return Normal{};
        }
    }
    return best;
}

template<class FIELD>
auto _SReconstructInterfacePLIC(
    const FIELD& field, const BoundaryIndex& bi, std::string method,
    ArithmeticTag, SGridUniformTag, SGhostTag, SOrderTag, Dim2Tag){
    EXPAND_FIELD_TAG(FIELD); 
    EXPAND_FIELD(FIELD);
    typedef Line_<ValueType> Line;
    typedef std::shared_ptr<Line> spLine;
    typedef SFieldObject_<FIELD::Dim, spLine, Grid, Ghost, Order> FieldInterface;

    const bool use_ccs = method == "ccs" || method == "CCS";
    const bool use_elvira = method == "elvira" || method == "ELVIRA";
    ASSERT(method.empty() || method == "youngs" || method == "Youngs" || use_ccs || use_elvira);

    FieldInterface res(field.spgrid(), field.spghost(), field.sporder());
    const auto tol = DefaultTolerance<ValueType>();
    const auto& grid = field.grid();

    for(auto& idx : field.order()){
        const auto fraction = field(idx);
        if(fraction <= tol || fraction >= ValueType(1) - tol ||
           (use_elvira && !std::isfinite(fraction))){
            res(idx) = nullptr;
            continue;
        }

        std::array<ValueType, 2> normal;
        if(use_elvira){
            normal = _SPLICELVIRANormal(field, bi, idx, DimTag());
        }else if(use_ccs){
            normal = _SPLICCCSNormal(field, bi, idx, DimTag());
        }else{
            normal = _SPLICYoungsNormal(field, bi, idx, DimTag());
        }
        const auto nx = normal[0];
        const auto ny = normal[1];
        if(std::abs(nx) <= tol && std::abs(ny) <= tol){
            res(idx) = nullptr;
            continue;
        }

        const ValueType dx = grid.s_(_X_, idx);
        const ValueType dy = grid.s_(_Y_, idx);
        const auto alpha = CalAlpha(fraction, nx, ny, dx, dy);
        if(use_elvira && !std::isfinite(alpha)){
            res(idx) = nullptr;
            continue;
        }
        res(idx) = std::make_shared<Line>(nx, ny, alpha);
    }
    return res;
}

}

#endif
