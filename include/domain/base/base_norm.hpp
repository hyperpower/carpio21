#ifndef _BASE_NORM_HPP_
#define _BASE_NORM_HPP_

#include "domain/base/base_operator.hpp"

#include <algorithm>
#include <cmath>
#include <concepts>
#include <cstddef>
#include <stdexcept>

namespace carpio {

namespace detail {

enum class NormKind { All, L1, L2, Linf };

// Normalize by the total measure of the selected samples.
template<class VT, NormKind Kind>
class NormAccumulator_ {
    VT _weight = 0;
    VT _sum_abs = 0;
    VT _sum_sq = 0;
    VT _maximum = 0;

public:
    // A field-only norm needs no coordinate lookup.
    template<class Exact, class Position>
    void add(VT value, VT weight, const Exact& exact, Position position) {
        if constexpr (!std::same_as<Exact, std::nullptr_t>) {
            const auto p = position();
            value -= exact(p.value(_X_), p.value(_Y_), p.value(_Z_));
        }
        const VT magnitude = std::abs(value);
        if (!std::isfinite(magnitude)) throw std::logic_error("Non-finite norm sample");
        _weight += weight;
        if constexpr (Kind == NormKind::All || Kind == NormKind::L1)
            _sum_abs += weight * magnitude;
        if constexpr (Kind == NormKind::All || Kind == NormKind::L2)
            _sum_sq += weight * magnitude * magnitude;
        if constexpr (Kind == NormKind::All || Kind == NormKind::Linf)
            _maximum = std::max(_maximum, magnitude);
    }

    auto result() const {
        if (!(_weight > 0)) throw std::logic_error("Norm requires a nonempty selection");
        if constexpr (Kind == NormKind::L1) {
            return _sum_abs / _weight;
        } else if constexpr (Kind == NormKind::L2) {
            return std::sqrt(_sum_sq / _weight);
        } else if constexpr (Kind == NormKind::Linf) {
            return _maximum;
        } else {
            return NormResult_<VT>{_sum_abs / _weight, std::sqrt(_sum_sq / _weight), _maximum};
        }
    }
};

// Each grid supplies the traversal for its own field tags.
template<class FIELD, class... Options>
concept NormField = std::floating_point<typename FIELD::ValueType> &&
    requires(NormAccumulator_<typename FIELD::ValueType, NormKind::All>& norms,
             const FIELD& field, Options... options) {
        AccumulateNorms(norms, field, nullptr, typename FIELD::Tag{}, options...);
    };

template<NormKind Kind, class FIELD, class Exact, class... Options>
auto ComputeNorms(const FIELD& field, const Exact& exact, Options... options) {
    NormAccumulator_<typename FIELD::ValueType, Kind> norms;
    AccumulateNorms(norms, field, exact, typename FIELD::Tag{}, options...);
    return norms.result();
}

} // namespace detail

template<detail::NormKind Kind = detail::NormKind::All, detail::NormField FIELD>
auto _Norms(const FIELD& field, typename FIELD::Tag) {
    return detail::ComputeNorms<Kind>(field, nullptr);
}

template<detail::NormKind Kind = detail::NormKind::All, detail::NormField FIELD>
auto _Norms(const FIELD& field, const FunXYZ_Value& exact, typename FIELD::Tag) {
    return detail::ComputeNorms<Kind>(field, exact);
}

template<detail::NormKind Kind = detail::NormKind::All, detail::NormField FIELD>
auto _Norms(const FIELD& field, const FunXYZT_Value& exact, Vt time, typename FIELD::Tag) {
    return detail::ComputeNorms<Kind>(field, [&](Vt x, Vt y, Vt z) {
        return exact(x, y, z, time);
    });
}

template<detail::NormField<FaceSelection> FIELD>
auto _Norms(const FIELD& field, FaceSelection selection, typename FIELD::Tag) {
    return detail::ComputeNorms<detail::NormKind::All>(field, nullptr, selection);
}

template<detail::NormField<FaceSelection> FIELD>
auto _Norms(const FIELD& field, const FunXYZ_Value& exact, FaceSelection selection,
            typename FIELD::Tag) {
    return detail::ComputeNorms<detail::NormKind::All>(field, exact, selection);
}

template<detail::NormField<FaceSelection> FIELD>
auto _Norms(const FIELD& field, const FunXYZT_Value& exact, Vt time,
            FaceSelection selection, typename FIELD::Tag) {
    return detail::ComputeNorms<detail::NormKind::All>(field, [&](Vt x, Vt y, Vt z) {
        return exact(x, y, z, time);
    }, selection);
}

template<detail::NormField FIELD, class... Args>
auto _Norm1(const FIELD& field, const Args&... args) {
    return _Norms<detail::NormKind::L1>(field, args...);
}

template<detail::NormField FIELD, class... Args>
auto _Norm2(const FIELD& field, const Args&... args) {
    return _Norms<detail::NormKind::L2>(field, args...);
}

template<detail::NormField FIELD, class... Args>
auto _NormInf(const FIELD& field, const Args&... args) {
    return _Norms<detail::NormKind::Linf>(field, args...);
}

} // namespace carpio

#endif
