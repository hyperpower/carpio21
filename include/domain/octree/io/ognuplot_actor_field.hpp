#ifndef _O_GNUPLOT_ACTOR_FIELD_HPP_
#define _O_GNUPLOT_ACTOR_FIELD_HPP_

#include "domain/base/base_gnuplot_actor.hpp"
#include "domain/octree/field/ofield_center.hpp"

#include <stdexcept>

namespace carpio {

template<class FIELD>
GnuplotActor _ToGnuplotActorContour(const FIELD&, OFieldCenterTag) {
    throw std::logic_error("Octree field contours are not implemented");
}

}

#endif
