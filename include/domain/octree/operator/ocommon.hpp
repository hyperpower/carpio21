#ifndef _O_COMMON_HPP_
#define _O_COMMON_HPP_

#include "domain/base/base_operator.hpp"
#include "domain/octree/field/ofield_center.hpp"

#include <concepts>
#include <functional>
#include <memory>
#include <utility>

namespace carpio {

// The order already selects the active leaves and excludes ghost cells.
template<class FIELD, class FUN>
    requires std::same_as<typename FIELD::Tag, OFieldCenterTag> &&
             std::invocable<FUN&, FIELD&, typename FIELD::cpNode>
void ForEach(FIELD& field, FUN&& fun) {
    field._check_revision();
    for (auto node : field.order()) {
        std::invoke(fun, field, node);
    }
}

template<class FIELD, 
         St DIM = FIELD::Dim, 
         class VT = typename FIELD::ValueType,
         class GRID  = typename FIELD::Grid, 
         class GHOST = typename FIELD::Ghost,
         class ORDER = typename FIELD::Order>
class OOperatorCommon_ {
public:
    static constexpr St Dim = DIM;
    using Field = FIELD;
    using ValueType = VT;
    using Grid = GRID;
    using cpNode = typename Grid::const_pNode;
    using Ghost = GHOST;
    using Order = ORDER;
    using BI = BoundaryIndex;
    using spBI = std::shared_ptr<BI>;

    void set_boundary_index(const BI& bi) {
        _spbi = std::make_shared<BI>(bi);
    }

    void set(const BI& bi) {
        set_boundary_index(bi);
    }

    template<class FUN>
    void Loop(Field& field, FUN&& fun) const {
        ForEach(field, std::forward<FUN>(fun));
    }

protected:
    spBI _spbi;
};

// Keep one volume-weighted value per leaf, including polynomial coefficients.
template<class FIELD>
FIELD IntVolume(const FIELD& field, OFieldCenterTag) {
    auto result = field.new_compatible_zero();
    ForEach(result, [&](FIELD& output, typename FIELD::cpNode node) {
        output(node) = field(node) * node->cell.volume();
    });
    return result;
}

}

#endif
