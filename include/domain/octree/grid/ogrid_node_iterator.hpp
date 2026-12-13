#ifndef _OGRID_NODE_ITERATOR_H_
#define _OGRID_NODE_ITERATOR_H_

#include "ogrid_root_iterator.hpp"
#include "onode_iterator.hpp"

namespace carpio {

/// Traverse selected subtrees in root index order without storing a node list.
template<class GRID, class NODE, class POINTER, class REFERENCE>
class OGridNodeIterator_ {
    template<class, class, class, class>
    friend class OGridNodeIterator_;

public:
    using iterator_category = std::bidirectional_iterator_tag;
    using value_type = NODE;
    using difference_type = std::ptrdiff_t;
    using pointer = POINTER;
    using reference = REFERENCE;
    using RootIterator = OGridRootIterator_<GRID, NODE, POINTER, REFERENCE>;
    using NodeIterator = ONodeIterator_<NODE, POINTER, REFERENCE>;

    OGridNodeIterator_() = default;

    OGridNodeIterator_(RootIterator root, ONodeIteratorType type,
                       std::optional<St> level = std::nullopt)
        : _root(root), _type(type), _level(level) {
        _seek_forward();
    }

    template<class G, class N, class P, class R>
        requires std::is_convertible_v<G*, GRID*> && std::is_convertible_v<P, POINTER>
    OGridNodeIterator_(const OGridNodeIterator_<G, N, P, R>& other)
        : _root(other._root), _first(other._first), _node(other._node),
          _type(other._type), _level(other._level) {}

    reference operator*() const { return *_node; }
    pointer operator->() const { return _node.operator->(); }
    reference root() const { return *_root; }
    auto root_indices() const { return _root.indices(); }

    OGridNodeIterator_& operator++() {
        ++_node;
        if (_node.at_end()) {
            ++_root;
            _seek_forward();
        }
        return *this;
    }

    OGridNodeIterator_ operator++(int) {
        auto old = *this;
        ++*this;
        return old;
    }

    OGridNodeIterator_& operator--() {
        if (_root.at_end() || _node == _first) {
            do {
                --_root;
                const auto range = _root->nodes(_type, _level);
                _first = range.begin();
                _node = range.end();
            } while (_first == _node);
        }
        --_node;
        return *this;
    }

    OGridNodeIterator_ operator--(int) {
        auto old = *this;
        --*this;
        return old;
    }

    bool operator==(const OGridNodeIterator_& other) const {
        return _root == other._root && _type == other._type && _level == other._level
            && (_root.at_end() || _node == other._node);
    }

private:
    RootIterator _root;
    NodeIterator _first; // First matching node, which may be below the root.
    NodeIterator _node;
    ONodeIteratorType _type = ONodeIteratorType::ALL;
    std::optional<St> _level;

    void _seek_forward() {
        while (!_root.at_end()) {
            _first = _root->nodes(_type, _level).begin();
            _node = _first;
            if (!_node.at_end()) return;
            ++_root;
        }
    }
};

} // namespace carpio

#endif
