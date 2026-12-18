#ifndef _O_NORM_HPP_
#define _O_NORM_HPP_

#include "ocommon.hpp"
#include "domain/base/base_norm.hpp"
#include "domain/octree/field/ofield_face.hpp"

namespace carpio::detail {

template<class Accumulator, class FIELD, class Exact>
void AccumulateNorms(Accumulator& norms, const FIELD& field, const Exact& exact,
                     OFieldCenterTag) {
    ForEach(field, [&](const FIELD& f, typename FIELD::cpNode node) {
        norms.add(f(node), node->cell.volume(), exact, [&] { return node->cell.center(); });
    });
}

template<class Accumulator, class FIELD, class Exact>
void AccumulateNorms(Accumulator& norms, const FIELD& field, const Exact& exact,
                     OFieldFaceTag, FaceSelection selection = FaceSelection::All) {
    field._check_revision();
    for (St i = 0; i < field.size(); ++i) {
        const auto& face = field.order()[i];
        if (selection == FaceSelection::Interior && face.is_boundary())  continue;
        if (selection == FaceSelection::Boundary && !face.is_boundary()) continue;
        norms.add(field[i], face.area(), exact, 
                [&] { 
                    return face.center(); }
            );
    }
}

} // namespace carpio::detail

#endif
