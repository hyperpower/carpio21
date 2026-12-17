#ifndef _O_FIELD_VALUES_HPP_
#define _O_FIELD_VALUES_HPP_

#include "ofield.hpp"
#include "domain/octree/grid/oface.hpp"
#include "algebra/algebra_define.hpp"
#include "algebra/array/array_list_v.hpp"

#include <algorithm>
#include <concepts>
#include <functional>
#include <stdexcept>
#include <type_traits>

namespace carpio {

struct OFieldCenterTag : public OFieldTag {};
struct OFieldFaceTag : public OFieldTag {};

template<St DIM, class VT, class GRID, class GHOST, class ORDER, class LOCATION>
class OFieldValues_ : public OField_<DIM, VT, GRID, GHOST, ORDER> {
    template<St, class, class, class, class, class>
    friend class OFieldValues_;

    template<class T>
    using Field = OFieldValues_<DIM, T, GRID, GHOST, ORDER, LOCATION>;
    using Scalar = std::conditional_t<std::is_arithmetic_v<VT>, VT, Vt>;

public:
    using Base = OField_<DIM, VT, GRID, GHOST, ORDER>;
    using Self = OFieldValues_<DIM, VT, GRID, GHOST, ORDER, LOCATION>;
    using LocationTag = LOCATION;
    static_assert(std::same_as<LocationTag, typename ORDER::LocationTag>);
    static constexpr bool IsCenter = std::same_as<LocationTag, CenterTag>;
    using Tag = std::conditional_t<IsCenter, OFieldCenterTag, OFieldFaceTag>;
    using Entity = typename ORDER::Entity;
    using Face = OFace_<GRID>;
    using cpNode = typename Base::cpNode;
    using ValueType = typename Base::ValueType;
    using Arr = ArrayListV_<ValueType>;
    using FunXYZ_Value  = std::function<ValueType(Vt, Vt, Vt)>;
    using FunXYZT_Value = std::function<ValueType(Vt, Vt, Vt, Vt)>;
    using spGrid  = typename Base::spGrid;
    using spGhost = typename Base::spGhost;
    using spOrder = typename Base::spOrder;

protected:
    Arr _arr;
public:
    OFieldValues_(spGrid grid, spGhost ghost, spOrder order) :
        Base(grid, ghost, order) {
        if (!grid || !ghost || !order || order->spgrid() != grid || order->spghost() != ghost) {
            throw std::invalid_argument("Octree field requires the order's grid and ghost");
        }
        reset();
    }

    OFieldValues_(const Self& other) :
        Base(other), _arr(other._copy_array()) {}

    Self& operator=(const Self& other) {
        if (this != &other) {
            *this = Self(other);
        }
        return *this;
    }

    OFieldValues_(Self&&)   = default;
    Self& operator=(Self&&) = default;

    // Reinitialize values explicitly after rebuilding the shared order.
    void reset() {
        _arr = Arr(this->order().size(), ValueType{});
        this->_sync_revision();
    }

    St size() const {
        return _arr.size();
    }

    ValueType& operator()(const Entity& entity) {
        return _arr[this->_index(entity)];
    }

    const ValueType& operator()(const Entity& entity) const {
        return _arr[this->_index(entity)];
    }

    ValueType& operator[](St idx) {
        this->_check_index(idx);
        return _arr[idx];
    }

    const ValueType& operator[](St idx) const {
        this->_check_index(idx);
        return _arr[idx];
    }

    void assign(const ValueType& value) {
        this->_check_revision();
        std::fill(_arr.begin(), _arr.end(), value);
    }

    void assign(const FunXYZ_Value& fun) {
        this->_check_revision();
        St i = 0;
        for (const auto& entity : this->order()) {
            const auto center = _center(entity);
            _arr[i++] = fun(center.value(_X_), center.value(_Y_), center.value(_Z_));
        }
    }

    void assign(const FunXYZT_Value& fun, Vt time) {
        assign([&](Vt x, Vt y, Vt z) { return fun(x, y, z, time); });
    }

    template<class Fun>
        requires std::is_invocable_r_v<ValueType, Fun&, const Entity&>
    void assign(Fun fun) {
        this->_check_revision();
        St i = 0;
        for (const auto& entity : this->order()) {
            _arr[i++] = std::invoke(fun, entity);
        }
    }

    void assign(const Arr& values) {
        this->_check_revision();
        if (values.size() != size()) {
            throw std::invalid_argument("Solver array size does not match the field");
        }
        std::copy(values.begin(), values.end(), _arr.begin());
    }

    Arr to_array() const {
        this->_check_revision();
        return _copy_array();
    }

    Self new_compatible_zero() const {
        this->_check_revision();
        return Self(this->_spgrid, this->_spghost, this->_sporder);
    }

    Axes axis() const requires std::same_as<LocationTag, FaceTag> {
        return this->order().axis();
    }

    Self new_compatible_coe_one() const requires IsCenter {
        auto result = new_compatible_zero();
        if constexpr (std::is_arithmetic_v<ValueType>) {
            result.assign(ValueType{1});
        } else {
            result.assign([](cpNode node) {
                return _DataInitial_<ValueType>::InitCoeOne(node);
            });
        }
        return result;
    }

    Self new_inverse() const requires std::is_arithmetic_v<ValueType> {
        return ValueType{1} / *this;
    }

    Self new_volume() const requires IsCenter {
        auto result = new_compatible_zero();
        for (auto node : this->order()) {
            result(node) = node->cell.volume();
        }
        return result;
    }

    Self new_inverse_volume() const requires IsCenter {
        auto result = new_compatible_zero();
        for (auto node : this->order()) {
            result(node) = 1.0 / node->cell.volume();
        }
        return result;
    }

    Self operator-() const {
        return _transform(std::negate<>{});
    }

    template<class T>
        requires Addable<VT, T>
    auto operator+(const Field<T>& rhs) const {
        return _combine(rhs, std::plus<>{});
    }

    template<class T>
        requires Subtractable<VT, T>
    auto operator-(const Field<T>& rhs) const {
        return _combine(rhs, std::minus<>{});
    }

    template<class T>
        requires Multipliable<VT, T>
    auto operator*(const Field<T>& rhs) const {
        return _combine(rhs, std::multiplies<>{});
    }

    template<class T>
        requires Divisible<VT, T>
    auto operator/(const Field<T>& rhs) const {
        return _combine(rhs, std::divides<>{});
    }

    Self operator+(const ValueType& rhs) const {
        return _transform([&](const auto& v) { return v + rhs; });
    }

    Self operator-(const ValueType& rhs) const {
        return _transform([&](const auto& v) { return v - rhs; });
    }

    Self operator*(Scalar rhs) const {
        return _transform([&](const auto& v) { return v * rhs; });
    }

    Self operator/(Scalar rhs) const {
        return _transform([&](const auto& v) { return v / rhs; });
    }

    friend Self operator+(const ValueType& lhs, const Self& rhs) {
        return rhs + lhs;
    }

    friend Self operator-(const ValueType& lhs, const Self& rhs) {
        return rhs._transform([&](const auto& v) { return lhs - v; });
    }

    friend Self operator*(Scalar lhs, const Self& rhs) {
        return rhs * lhs;
    }

    friend Self operator/(Scalar lhs, const Self& rhs) requires std::is_arithmetic_v<VT> {
        return rhs._transform([&](const auto& v) { return lhs / v; });
    }

    template<class T>
        requires requires(const Self& a, const T& b) { { a + b } -> std::same_as<Self>; }
    Self& operator+=(const T& rhs) {
        return _update(rhs, std::plus<>{});
    }

    template<class T>
        requires requires(const Self& a, const T& b) { { a - b } -> std::same_as<Self>; }
    Self& operator-=(const T& rhs) {
        return _update(rhs, std::minus<>{});
    }

    template<class T>
        requires requires(const Self& a, const T& b) { { a * b } -> std::same_as<Self>; }
    Self& operator*=(const T& rhs) {
        return _update(rhs, std::multiplies<>{});
    }

    template<class T>
        requires requires(const Self& a, const T& b) { { a / b } -> std::same_as<Self>; }
    Self& operator/=(const T& rhs) {
        return _update(rhs, std::divides<>{});
    }

private:
    static auto _center(const Entity& entity) {
        if constexpr (IsCenter) return entity->cell.center();
        else return entity.center();
    }

    template<class UnaryOp>
    Self _transform(UnaryOp op) const {
        auto result = new_compatible_zero();
        std::transform(_arr.begin(), _arr.end(), result._arr.begin(), op);
        return result;
    }

    template<class T>
    void _check_compatible(const Field<T>& rhs) const {
        this->_check_revision();
        if (this->_sporder != rhs._sporder) {
            throw std::invalid_argument("Octree fields must share the same order");
        }
        rhs._check_revision();
    }

    template<class T, class BinaryOp>
    auto _combine(const Field<T>& rhs, BinaryOp op) const {
        _check_compatible(rhs);
        using Result = std::invoke_result_t<BinaryOp, const VT&, const T&>;
        Field<Result> result(this->_spgrid, this->_spghost, this->_sporder);
        std::transform(_arr.begin(), _arr.end(), rhs._arr.begin(),
                       result._arr.begin(), op);
        return result;
    }

    template<class T, class BinaryOp>
    Self& _update(const Field<T>& rhs, BinaryOp op) {
        _check_compatible(rhs);
        std::transform(_arr.begin(), _arr.end(), rhs._arr.begin(), _arr.begin(), op);
        return *this;
    }

    template<class T, class BinaryOp>
    Self& _update(T rhs, BinaryOp op) {
        this->_check_revision();
        // Convert integer literals to the polynomial coefficient type.
        using Operand = std::conditional_t<std::is_arithmetic_v<T>, Scalar, ValueType>;
        const Operand value(rhs);
        std::transform(_arr.begin(), _arr.end(), _arr.begin(),
                       [&](const auto& v) { return op(v, value); });
        return *this;
    }

    Arr _copy_array() const {
        // ArrayListV_'s copy routine requires a nonempty source.
        return size() == 0 ? Arr{} : Arr(_arr);
    }
};

}

#endif
