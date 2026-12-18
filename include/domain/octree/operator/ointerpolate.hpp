#ifndef _O_INTERPOLATE_HPP_
#define _O_INTERPOLATE_HPP_

#include "ocommon.hpp"
#include "algebra/misc/interpolate.hpp"
#include "domain/octree/field/ofield_face.hpp"
#include "domain/octree/order/oorder_morton_face.hpp"
#include "domain/octree/grid/oface.hpp"

#include <cmath>
#include <optional>

namespace carpio {

namespace detail {

template<class FIELD>
class FaceInterpolator {
    static_assert(FIELD::Dim == 2, "Virtual point interpolation currently supports 2D grids");
    // TODO: Reconstruct both tangential coordinates for 3D refinement interfaces.
    using Value = typename FIELD::ValueType;
    using cpNode = typename FIELD::cpNode;
    using Face = OFace_<typename FIELD::Grid>;
    using Point = typename FIELD::Grid::Point;
    using Inter = AInterpolate_<Vt, Value>;
    // A point on the line through the current cell center, parallel to the search axis.
    struct Sample {
        Vt coordinate;
        Value value;
    };

    const FIELD& _field;
    const BoundaryIndex* _bi;
    Vt _time;

    Value _boundary(cpNode node, cpNode ghost, Axes axis, Orientation side,
                    const Point& point) const {
        if (!_bi) return _extrapolate(node, axis, side, point(axis));
        if (!ghost) throw std::invalid_argument("Boundary lookup requires a ghost node");
        const auto id = _field.ghost().boundary_id(node, ghost, axis, side);
        const auto bc = _bi->find(id);
        if (!bc) throw std::invalid_argument("Missing boundary condition");
        const Vt g = bc->value(point(_X_), point(_Y_), 0.0, _time);
        if (bc->type() == BoundaryCondition::_BC1_) return Value(g);
        if (bc->type() == BoundaryCondition::_BC2_) {
            // Match the sign convention of the structured-grid ghost formula.
            return _field(node) - g * std::abs(point(axis) - node->cell.center(axis));
        }
        throw std::invalid_argument("Unsupported octree interpolation boundary condition");
    }

    // TODO: Compare with volume-weighted restriction of the refined neighbor.
    // TODO: When lo and hi differ in level, evaluate whether recursive interpolation
    // improves accuracy enough to justify a larger stencil and more complex equations.
    Sample _between_fine_centers(cpNode lo, cpNode hi, Axes axis, Vt projection) const {
        const auto t = OrthogonalAxis2D(axis);
        const auto a = lo->cell.center();
        const auto b = hi->cell.center();
        const Vt w = (projection - a(t)) / (b(t) - a(t));
        // Unequal refinement levels also change the axial coordinate of R.
        return {AInterpolate_<Vt, Vt>::Linear_r(w, a(axis), b(axis)),
                Inter::Linear_r(w, _field(lo), _field(hi))};
    }

    std::optional<Sample> _sample_side(cpNode current, Axes axis, Orientation side,
                                       bool allow_boundary) const {
        const auto axis_o = OrthogonalAxis2D(axis);
        const auto pcc    = current->cell.center(); // point current center
        const Vt   pcc_o  = pcc(axis_o);
        cpNode lo = nullptr, hi = nullptr, ghost = nullptr;
        for (const auto& face : _field.grid().faces(current, axis, side)) {
            const auto neighbor = face.neighbor();
            if (face.is_boundary() || !neighbor->has_order_idx()) {
                if (std::abs(face.center()(axis_o) - pcc_o) <= face.area() / 2) {
                    ghost = neighbor;
                }
                continue;
            }
            const auto pnc = neighbor->cell.center(); // point neighbor center
            // Same-level neighbor.
            if (neighbor->level() == current->level()) {
                return Sample{pnc(axis), _field(neighbor)};
            }
            // Coarser neighbor.
            if (neighbor->level() < current->level()) {
                // Only this branch recurses. Each call strictly decreases the level.
                // TODO: Consider local barycentric interpolation as a nonrecursive alternative.
                return Sample{pnc(axis), _virtual_value(neighbor, axis_o, pcc_o)};
            }
            // Finer neighbor.
            if (pnc(axis_o) < pcc_o) {
                if (!lo || pnc(axis_o) > lo->cell.center(axis_o)) lo = neighbor;
            } else if (!hi || pnc(axis_o) < hi->cell.center(axis_o)) {
                hi = neighbor;
            }
        }
        if (lo && hi) return _between_fine_centers(lo, hi, axis, pcc_o);
        if (allow_boundary && ghost && _bi) {
            auto pbc = pcc;  // point boundary center
            pbc(axis) = current->cell.get(side, axis);
            return Sample{pbc(axis), _boundary(current, ghost, axis, side, pbc)};
        }
        return std::nullopt;
    }

    Value _extrapolate(cpNode node, Axes axis, Orientation side, Vt x) const {
        const auto inner = _sample_side(node, axis, Opposite(side), false);
        if (!inner) return _field(node);
        return Inter::Linear(x, node->cell.center(axis), inner->coordinate,
                             _field(node), inner->value);
    }

    // The target is projected from a finer neighboring cell.
    Value _virtual_value(cpNode node, Axes axis, Vt target) const {
        const Vt origin = node->cell.center(axis);
        const auto side = target > origin ? _P_ : _M_;
        const auto sample = _sample_side(node, axis, side, true);
        if (!sample) return _extrapolate(node, axis, side, target);
        return Inter::Linear(target, origin, sample->coordinate, _field(node), sample->value);
    }

public:
    FaceInterpolator(const FIELD& field, const BoundaryIndex* bi, Vt time)
        : _field(field), _bi(bi), _time(time) {}

    Value operator()(const Face& face) const {
        auto c = face.owner();
        auto p = face.neighbor();
        const auto axis = face.axis();
        if (!c || static_cast<St>(axis) >= FIELD::Dim) {
            throw std::invalid_argument("Invalid interpolation face");
        }
        const auto f = face.center();
        if (face.is_boundary() || !p->has_order_idx()) {
            return _boundary(c, p, axis, face.orientation(), f);
        }
        // Use the same ordering from either side of an interior face.
        if (face.is_canonical()) std::swap(c, p);
        const auto t = OrthogonalAxis2D(axis);
        // TODO: Compare direct two-point weighting and least-squares gradient reconstruction.
        const auto q = face.is_same_level() ? _field(c) : _virtual_value(c, t, f(t));
        return Inter::Linear(f(axis), c->cell.center(axis), p->cell.center(axis),
                             q, _field(p));
    }
};

template<class CENTER, class RESULT>
void fill_faces(const CENTER& field, RESULT& result, const BoundaryIndex* bi) {
    field._check_revision();
    result._check_revision();
    if (&field.order() != &result.order().center_order()) {
        throw std::invalid_argument("Interpolation requires the same center order");
    }
    FaceInterpolator<CENTER> interpolate(field, bi, 0.0);
    St i = 0;
    for (const auto& face : result.order()) {
        result[i++] = interpolate(face);
    }
}

template<class FIELD>
auto make_faces(const FIELD& field, Axes axis, const BoundaryIndex* bi) {
    using GridType = typename FIELD::Grid;
    using Ghost = typename FIELD::Ghost;
    using Order = OOrderMorton_<GridType, Ghost, FaceTag>;
    using Result = OFieldFace_<FIELD::Dim, typename FIELD::ValueType, GridType, Ghost, Order>;
    field._check_revision();
    auto order = std::make_shared<Order>(field.sporder(), axis);
    Result result(order->spgrid(), order->spghost(), order);
    fill_faces(field, result, bi);
    return result;
}

} // namespace detail

template<class FIELD>
auto InterpolateAtFace(const FIELD& field, const OFace_<typename FIELD::Grid>& face) {
    field._check_revision();
    field.order().get_order(face.owner());
    return detail::FaceInterpolator<FIELD>(field, nullptr, 0.0)(face);
}

template<class FIELD>
auto InterpolateAtFace(const FIELD& field, const OFace_<typename FIELD::Grid>& face,
                       const BoundaryIndex& bi, Vt time = 0.0) {
    field._check_revision();
    field.order().get_order(face.owner());
    return detail::FaceInterpolator<FIELD>(field, &bi, time)(face);
}

template<class FIELD>
auto InterpolateCenterToFace(const FIELD& field, Axes axis, OFieldCenterTag) {
    return detail::make_faces(field, axis, nullptr);
}

template<class FIELD>
auto InterpolateCenterToFace(const FIELD& field, const BoundaryIndex& bi,
                             Axes axis, OFieldCenterTag) {
    return detail::make_faces(field, axis, &bi);
}

template<class CENTER, class RESULT>
void InterpolateCenterToFace(const CENTER& field, RESULT& result,
                             OFieldCenterTag, OFieldFaceTag) {
    detail::fill_faces(field, result, nullptr);
}

// Disambiguate the generic scalar and vector overloads with default boundary arguments.
template<class CENTER, St DIM, class VT, class GRID, class GHOST, class ORDER>
void InterpolateCenterToFace(const CENTER& field,
                             OFieldFace_<DIM, VT, GRID, GHOST, ORDER>& result,
                             const BoundaryIndex& bi) {
    detail::fill_faces(field, result, &bi);
}


template<class FIELD>
typename FIELD::ValueType GradientNormal(
        const FIELD&, const OFace_<typename FIELD::Grid>&) {
    throw std::logic_error("Octree face normal gradients are not implemented");
}

}

#endif
