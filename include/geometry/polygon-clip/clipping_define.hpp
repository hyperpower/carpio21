#ifndef _CLIPPING_DEFINE_HPP_
#define _CLIPPING_DEFINE_HPP_

namespace carpio {

/**
 * @brief Classifies a vertex at an intersection between polygon boundaries.
 *
 * For an overlap, the two parts of a label describe the incoming and outgoing
 * sides in traversal order. ON denotes a shared boundary edge.
 */
enum IntersectionLabel {
    NONE,              ///< No active intersection classification.
    CROSSING,          ///< The boundaries cross at an isolated vertex.
    BOUNCING,          ///< The boundaries touch at a vertex and stay on the same side.
    LEFT_ON,           ///< The overlap starts on the left side.
    RIGHT_ON,          ///< The overlap starts on the right side.
    ON_ON,             ///< Both incident edges belong to the overlap.
    ON_LEFT,           ///< The overlap ends on the left side.
    ON_RIGHT,          ///< The overlap ends on the right side.
    DELAYED_CROSSING,  ///< Endpoint of an overlap that connects opposite sides.
    DELAYED_BOUNCING   ///< Endpoint of an overlap that connects the same side.
};

/**
 * @brief Marks how a traversal passes through an intersection.
 */
enum EntryExitLabel {
    EXIT,    ///< The traversal leaves the interior of the other polygon.
    ENTRY,   ///< The traversal enters the interior of the other polygon.
    NEITHER  ///< No entry or exit is marked.
};

inline EntryExitLabel Opposite(EntryExitLabel status) {
    if (status == ENTRY) return EXIT;
    if (status == EXIT) return ENTRY;
    return NEITHER;
}

/**
 * @brief Selects which vertices or edges a clipping iterator visits.
 */
enum IteratorType {
    SOURCE,                 ///< Visit original vertices or original edges.
    INTERSECTION,           ///< Visit vertices marked as intersections.
    CROSSING_INTERSECTION,  ///< Visit intersection vertices labeled CROSSING.
    ALL                     ///< Visit all vertices or edges, including those created by splitting.
};

}

#endif
