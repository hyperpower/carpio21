#ifndef _O_NODE_ITERATOR_H_
#define _O_NODE_ITERATOR_H_

#include "domain/octree/octree_define.hpp"

#include <cstddef>
#include <iterator>
#include <optional>
#include <stdexcept>
#include <type_traits>

namespace carpio {

template<class NODE, class POINTER, class REFERENCE>
class ONodeIterator_ {
    template<class, class, class>
    friend class ONodeIterator_;

public:
    typedef std::bidirectional_iterator_tag iterator_category;
    typedef NODE value_type;
    typedef std::ptrdiff_t difference_type;
    typedef POINTER pointer;
    typedef REFERENCE reference;

protected:
    pointer _root;
    pointer _node;
    ONodeIteratorType _type = ONodeIteratorType::ALL;
    St _level = 0;

public:
    ONodeIterator_() :
        _root(nullptr),
        _node(nullptr) {
    }

    ONodeIterator_(pointer root, pointer node,
                   ONodeIteratorType type = ONodeIteratorType::ALL,
                   std::optional<St> level = std::nullopt) :
        _root(root),
        _node(node), _type(type), _level(level.value_or(0)) {
        const bool needs_level = type == ONodeIteratorType::LEVEL
                              || type == ONodeIteratorType::TRUNCATED_LEAF;
        if (needs_level != level.has_value()) {
            throw std::invalid_argument(needs_level ? "Missing traversal level"
                                                    : "Unexpected traversal level");
        }
        if (_node && !_matches()) ++(*this);
    }

    template<
        class ON, class OP, class OR,
        std::enable_if_t<
            std::is_convertible<OP, POINTER>::value,
            int> = 0>
    ONodeIterator_(const ONodeIterator_<ON, OP, OR>& other) :
        _root(other._root),
        _node(other._node), _type(other._type), _level(other._level) {
    }

    bool at_end() const {
        return _node == nullptr;
    }

    reference operator*() const {
        ASSERT(_node != nullptr);
        return *_node;
    }

    pointer operator->() const {
        return &(operator*());
    }

    ONodeIterator_& operator++() {
        ASSERT(_root != nullptr);
        ASSERT(_node != nullptr);

        do {
            _node = _next(_node);
        } while (_node && !_matches());
        return *this;
    }

    ONodeIterator_ operator++(int) {
        ONodeIterator_ old(*this);
        ++(*this);
        return old;
    }

    ONodeIterator_& operator--() {
        ASSERT(_root != nullptr);

        do {
            ASSERT(_node != _root);
            if (!_node) {
                _node = _last_descendant(_root);
            } else if (auto prev = _previous_sibling(_node)) {
                _node = _last_descendant(prev);
            } else {
                _node = _node->father;
            }
        } while (!_matches());
        return *this;
    }

    ONodeIterator_ operator--(int) {
        ONodeIterator_ old(*this);
        --(*this);
        return old;
    }

    template<class ON, class OP, class OR>
    bool operator==(const ONodeIterator_<ON, OP, OR>& other) const {
        return _root == other._root && _node == other._node
            && _type == other._type && _level == other._level;
    }

    template<class ON, class OP, class OR>
    bool operator!=(const ONodeIterator_<ON, OP, OR>& other) const {
        return !(*this == other);
    }

protected:
    bool _matches() const {
        using Type = ONodeIteratorType;
        switch (_type) {
            case Type::ALL: return true;
            case Type::LEAF: return _node->is_leaf();
            case Type::INTERNAL: return _node->has_child();
            case Type::CHILD: return _node->father == _root;
            case Type::LEVEL: return _node->level() == _level;
            case Type::TRUNCATED_LEAF:
                return _node->level() == _level
                    || (_node->level() < _level && _node->is_leaf());
        }
        return false;
    }

    bool _can_descend(pointer node) const {
        using Type = ONodeIteratorType;
        if (_type == Type::CHILD) return node == _root;
        if (_type == Type::LEVEL || _type == Type::TRUNCATED_LEAF) {
            return node->level() < _level;
        }
        return true;
    }

    pointer _next(pointer node) const {
        if (_can_descend(node)) {
            if (auto child = _first_child(node)) return child;
        }
        while (node != _root) {
            if (auto sibling = _next_sibling(node)) return sibling;
            node = node->father;
        }
        return nullptr;
    }

    static pointer _first_child(pointer node) {
        for (St i = 0; i < NODE::NumChildren; ++i) {
            if (node->child[i] != nullptr) {
                return node->child[i];
            }
        }
        return nullptr;
    }

    static pointer _last_child(pointer node) {
        for (St i = NODE::NumChildren; i > 0; --i) {
            const St idx = i - 1;
            if (node->child[idx] != nullptr) {
                return node->child[idx];
            }
        }
        return nullptr;
    }

    static pointer _next_sibling(pointer node) {
        pointer parent = node->father;
        if (parent == nullptr) {
            return nullptr;
        }
        for (St i = node->idx() + 1; i < NODE::NumChildren; ++i) {
            if (parent->child[i] != nullptr) {
                return parent->child[i];
            }
        }
        return nullptr;
    }

    static pointer _previous_sibling(pointer node) {
        pointer parent = node->father;
        if (parent == nullptr || node->idx() == 0) {
            return nullptr;
        }
        for (St i = node->idx(); i > 0; --i) {
            const St idx = i - 1;
            if (parent->child[idx] != nullptr) {
                return parent->child[idx];
            }
        }
        return nullptr;
    }

    pointer _last_descendant(pointer node) const {
        pointer res = node;
        while (_can_descend(res)) {
            pointer last = _last_child(res);
            if (last == nullptr) {
                return res;
            }
            res = last;
        }
        return res;
    }
};

}// namespace carpio

#endif
