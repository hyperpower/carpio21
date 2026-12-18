#ifndef _SNORM_HPP
#define _SNORM_HPP

#include "domain/base/base_norm.hpp"
#include "domain/structure/field/sfield_center.hpp"
#include "domain/structure/field/sfield_face.hpp"
#include "domain/structure/field/sfield_vertex.hpp"

namespace carpio::detail {

template<class Accumulator, class FIELD, class Exact>
void AccumulateNorms(Accumulator& norms, const FIELD& field, const Exact& exact,
                     SFieldCenterTag) {
    const auto& grid = field.grid();
    for (const auto& idx : field.order()) {
        norms.add(field(idx), grid.volume(idx), exact, [&] { return grid.c(idx); });
    }
}

template<class Accumulator, class FIELD, class Exact>
void AccumulateNorms(Accumulator& norms, const FIELD& field, const Exact& exact,
                     SFieldVertexTag) {
    // Preserve equal weighting over the vertices represented by the order.
    for (const auto& idx : field.order()) {
        norms.add(field(idx), 1, exact, [&] { return field.grid().v(idx); });
    }
}

template<class Accumulator, class FIELD, class Exact>
void AccumulateNorms(Accumulator& norms, const FIELD& field, const Exact& exact,
                     SFieldFaceTag, FaceSelection selection = FaceSelection::All) {
    const auto& grid = field.grid();
    const auto axis = field.face_axe();
    for (const auto& face : field.order()) {
        if (selection != FaceSelection::All) {
            const bool boundary = field.ghost().is_boundary_face(face, axis);
            if (boundary != (selection == FaceSelection::Boundary)) continue;
        }
        const auto cell = grid.face_index_to_cell_index(face, axis);
        // Only the upper boundary uses the positive side of its adjacent cell.
        const auto side = face[axis] == cell[axis] ? _M_ : _P_;
        norms.add(field(face), grid.fa(axis, side, cell), exact,
                  [&] { return grid.f(axis, side, cell); });
    }
}

} // namespace carpio::detail

#endif
