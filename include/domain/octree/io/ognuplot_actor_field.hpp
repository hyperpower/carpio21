#ifndef _O_GNUPLOT_ACTOR_FIELD_HPP_
#define _O_GNUPLOT_ACTOR_FIELD_HPP_

#include "domain/base/base_gnuplot_actor.hpp"
#include "domain/octree/field/ofield_center.hpp"

#include <stdexcept>

namespace carpio {

template<class FIELD>
GnuplotActor _ToGnuplotActorContour(const FIELD& field, OFieldCenterTag) {
    if constexpr (FIELD::Dim == 2) {
        field._check_revision();
        GnuplotActor actor;
        actor.command("using 1:2:3:4:5:6:7 title \"\" ");
        actor.style("with boxxy fs solid fc palette ");
        for (const auto* node : field.order()) {
            const auto& cell = node->cell;
            actor.data().push_back(ToString(
                cell.center(_X_), cell.center(_Y_),
                cell.get(_M_, _X_), cell.get(_P_, _X_),
                cell.get(_M_, _Y_), cell.get(_P_, _Y_),
                field(node), " "));
        }
        return actor;
    } else {
        throw std::logic_error("Octree center field contours require a 2D grid");
    }
}

}

#endif
