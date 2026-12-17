#ifndef _O_FIELD_FACE_HPP_
#define _O_FIELD_FACE_HPP_

#include "ofield_values.hpp"

namespace carpio {

template<St DIM, class VT, class GRID, class GHOST, class ORDER>
using OFieldFace_ = OFieldValues_<DIM, VT, GRID, GHOST, ORDER, FaceTag>;

}

#endif
