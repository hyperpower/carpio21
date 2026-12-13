#ifndef _O_BUILD_MATRIX_HPP_
#define _O_BUILD_MATRIX_HPP_

#include "ocommon.hpp"
#include "algebra/matrix/matrix_scr.hpp"

namespace carpio {

template<class FIELD>
void _BuildMatrix(const FIELD&, MatrixSCR_<Vt>&, ArrayListV_<Vt>&,
                  OFieldCenterTag, LinearPolynomialTag) {
    throw std::logic_error("Octree matrix assembly is not implemented");
}

}

#endif
