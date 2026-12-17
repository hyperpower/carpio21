#ifndef _O_FIELD_CENTER_HPP_
#define _O_FIELD_CENTER_HPP_

#include "ofield_values.hpp"

namespace carpio {

template<St DIM, class VT, class GRID, class GHOST, class ORDER>
using OFieldCenter_ = OFieldValues_<DIM, VT, GRID, GHOST, ORDER, CenterTag>;

}

#endif
