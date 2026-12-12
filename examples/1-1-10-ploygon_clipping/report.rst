Problem Description
===================

Given two planar polygons :math:`\mathcal{P}` and :math:`\mathcal{Q}`, we want
to find the boundary of their intersection :math:`\mathcal{P} \cap \mathcal{Q}`.
We call :math:`\mathcal{P}` the *clip polygon* and :math:`\mathcal{Q}` the
*subject polygon*. We also consider their union
:math:`\mathcal{P} \cup \mathcal{Q}`, which covers the region of either polygon.

A polygon is a closed chain of straight edges. We write its vertices as
:math:`P = [P_1, P_2, \ldots, P_n]`, where :math:`n \geq 3`. Consecutive
vertices are distinct, and the last edge joins :math:`P_n` to :math:`P_1`.

A polygon is called **simple** if its edges meet only at the endpoints shared by consecutive
edges. It does not cross itself.
Each input may contain several simple polygons, with **disjoint boundaries**
within that input.

A simple example is shown in the figure below. The clip polygon is drawn in blue, 
and the subject polygon is drawn in green. 

.. _fig-polygon-clipping-input:

.. figure:: fig/polygon_clipping_input.svg
   :align: center
   :alt: Blue clip polygon and green subject polygon

   Example input polygons. The clip polygon is drawn in blue, and the subject polygon is drawn in green.

We use the **even-odd rule** to determine the interior of each input. From a
point off the boundary, draw a ray to infinity that avoids the vertices. The
point is inside if the ray crosses the boundary an odd number of times. This
rule allows an inner ring to bound a hole and a ring within that hole to enclose
a filled region again.

The result is a collection of closed rings. These rings can bound separate
regions or holes. The two input boundaries can cross, touch at a vertex, or
overlap along an edge. A shared vertex or edge alone encloses no area, so the
intersection is empty when the inputs only touch.

The problem follows Section 2 of [FHP2019]_.

Algorithm Description
=====================

Following [FHP2019]_, the algorithm has 4 main phases:

- **Build Clipping Data Structure**: Build a data structure that represents the two input polygons and edges. 
- **Intersection Phase**: Find the intersection points and segments of the polygons.
- **Labelling phase**: Label the intersection points and segments to determine how the boundaries meet. 
- **Tracing phase**: Trace the output boundaries from the labelled data structure.


Build clipping data structure
-----------------------------

Before testing edges, a circular doubly linked list is built for each
input boundary. Each clipping node stores its vertex coordinates (``p``),
pointers to the previous and next nodes on the same ring (``prev`` and
``next``), and a pointer to its paired node on the other boundary
(``neighbour``). It also stores whether the vertex came from the input
(``source``), whether it marks an intersection (``intersection``), its
relative position along the original edge when available (``alpha``), the
intersection classification (``label``), and the entry or exit mark
(``enex``). :numref:`fig-clipping-node-card` shows how the links and clipping
fields are displayed. The card labels the edge position ``beta`` for the
second input.

.. _fig-clipping-node-card:

.. figure:: fig/clipping_node_card.svg
   :align: center
   :alt: Annotated card showing the fields and example values of a clipping node

   An example node after intersection detection and labelling. The inserted
   crossing node and its counterpart on the other boundary share the ID
   ``I_01``.

Using the same vertex coordinates as :numref:`fig-polygon-clipping-input`, we
build one linked list for each input. :numref:`fig-clipping-nodes-input` shows the
data structure of two linked lists.
Every card is marked ``Original`` and the only
links are ``prev`` and ``next`` within each list. The intersection flag and
edge position are blank, ``neighbour`` is ``null``, and the classification
and entry or exit mark are ``NONE`` and ``NEITHER``.

.. _fig-clipping-nodes-input:

.. figure:: fig/clipping_nodes_input.svg
   :align: center
   :alt: Nine blue and six green vertex cards linked within their own rings before intersection testing

   Initial node diagram for the example input polygons.


Intersection phase
------------------

We want to find the points and segments shared by the two boundaries.
We compare each original edge of the clip polygon with each original edge of
the subject polygon. 
During these tests we use **half-open edges**. The edge
:math:`[P_1,P_2)` includes :math:`P_1`, and :math:`P_2` is tested as the
start of the next edge. This gives each original vertex one edge that owns it.

For two **non-parallel** edges :math:`[P_1,P_2)` and :math:`[Q_1,Q_2)`, the
supporting lines meet at

.. math::

   I = P_1 + \alpha(P_2-P_1) = Q_1 + \beta(Q_2-Q_1).

The intersection belongs to both edges when :math:`0 \leq \alpha,\beta < 1`.
The two parameters tell us where to insert or reuse a vertex.

- **X-intersection.** Both parameters are strictly between zero and one.
  Insert a copy of :math:`I` into each boundary and link the two copies.

  .. figure:: fig/x_intersections.svg
     :align: center
     :alt: Four pairs of edges crossing at an interior point I

     Four X-intersections. In each case, :math:`I` lies in the interior of
     both edges. Note that :math:`P_2` and :math:`Q_2` are depicted 
     by empty circles and squares to emphasize that we are considering **half-open edges**.

- **T-intersection.** One parameter is zero and the other lies strictly
  between zero and one. Reuse the existing start vertex and insert its copy
  into the other boundary.

  .. figure:: fig/t_intersections.svg
     :align: center
     :alt: Four T-intersections with the start of one edge on the other edge

     Four T-intersections. In each case, :math:`I` is the start of one edge
     and lies in the interior of the other.

- **V-intersection.** Both parameters are zero. Link the two existing start
  vertices.

  .. figure:: fig/v_intersections.svg
     :align: center
     :alt: Four V-intersections where the two edges share their start point

     Four V-intersections. The two edges start at the same point
     :math:`I = P_1 = Q_1`.

Parallel edges on distinct lines have no intersection. 

For **collinear edges**, project each start vertex onto the other edge to find its parameter. 

- For an **X-overlap**, both starts lie in the interior of the opposite edge, so each boundary receives one new vertex.

  .. figure:: fig/x_overlaps.svg
     :align: center
     :alt: Four pairs of collinear edges overlapping between their start vertices

     Four X-overlaps. The dashed gray line shows the common supporting line.
     The overlap runs between :math:`P_1` and :math:`Q_1`.

- For a **T-overlap**, only one start lies in the interior of the opposite edge, so one new vertex is inserted.

  .. figure:: fig/t_overlaps.svg
     :align: center
     :alt: Three configurations in which only one start lies inside the other collinear edge

     Three T-overlaps. In the first two plots, :math:`P_1` lies inside the
     other edge. In the last plot, :math:`Q_1` lies inside the other edge.


  .. figure:: fig/t_overlaps2.svg
     :align: center
     :alt: Three configurations in which only one start lies inside the other collinear edge

     Three T-overlaps. In the first two plots, :math:`P_1` lies inside the
     other edge. In the last plot, :math:`Q_1` lies inside the other edge.

- For a **V-overlap**, the starts coincide and can be linked directly. 

  .. figure:: fig/v_overlaps.svg
     :align: center
     :alt: Three pairs of collinear edges with coincident start vertices

     Three V-overlaps. The first pair points in opposite directions and
     shares only its start point. The second and third pairs point in the
     same direction and share the shorter edge.

.. animated-figure:: fig/intersection_steps/*.svg
   :name: fig-intersection-steps
   :align: center
   :alt: Edge pairs tested during the polygon clipping intersection phase

   Edge-pair tests in the intersection phase. Each frame highlights the
   clip and subject edges being compared. Red crosses mark intersections found
   in earlier tests.

Labelling phase
---------------

After the intersection phase, every shared point has a vertex on each
boundary, and the two vertices are linked. The labelling phase first
determines how the boundaries meet. It then marks where a walk along each
boundary enters or exits the interior of the other polygon. 

Classifying an intersection vertex
^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^

At a intersection point :math:`I`, let :math:`P_{-}` and :math:`P_{+}` be its
predecessor and successor on :math:`P`. 
Define :math:`Q_{-}` and :math:`Q_{+}` in the same way on :math:`Q`. 
To classify the contact, 
compare the two neighbours of :math:`Q` with the directed path :math:`P_{-} \to I \to P_{+}`.

.. _fig-clipping-contact-neighbours:

.. figure:: fig/intersection_vertex_neighbours.svg
   :align: center
   :width: 520px
   :alt: A solid blue P path and a dashed green Q path meet at I. The positive side of P is shaded dark gray, and the other side is light gray.

   Local paths at a shared vertex :math:`I`. The solid path follows
   :math:`P_{-} \to I \to P_{+}`, and the dashed path shows :math:`Q_{-} \to I \to Q_{+}`.
   For this right turn, dark gray marks points with positive signed area
   relative to at least one of the two directed edges of :math:`P`.
   The remaining region is light gray.
   Here the two neighbours of :math:`Q` lie on opposite sides of the directed path along :math:`P`.

The two boundary paths through :math:`I` are :math:`P_{-} \to I \to P_{+}`
and :math:`Q_{-} \to I \to Q_{+}`. The relative positions of these 5
points determine which of the 7 intersection types applies. The name of each type describes the change in position of :math:`Q` relative to :math:`P` at :math:`I`. For example, *LEFT_ON* means that :math:`Q` changes from being left of :math:`P` to being on :math:`P` at :math:`I`. *BOUNCING* means that :math:`Q` is on the same side of :math:`P` before and after :math:`I`. The details of the classification are as follows:

- **CROSSING.** See :numref:`fig-clipping-contact-neighbours`.
- **BOUNCING.** if :math:`Q_{-}` and :math:`Q_{+}` lie on the same side of (:math:`P_{-}`, :math:`I`, :math:`P_{+}`), then :math:`P` does not cross :math:`Q` at :math:`I`, and we mark :math:`I` as bouncing.

  .. figure:: fig/intersection_vertex_bouncing.svg
     :align: center
     :width: 640px
     :alt: Two panels show both Q neighbours on the left side of P and both on the right side of P, respectively.

     Both neighbours of :math:`Q` lie on the same side of :math:`P`.
     They lie to the left of :math:`P` in the left panel and to its right
     in the right panel.

- **LEFT_ON.** if :math:`P_{+}` is linked to :math:`Q_{+}` (or :math:`Q_{-}`) and :math:`Q_{-}` (or :math:`Q_{+}`) lies to the right of (:math:`P_{-}`, :math:`I`, :math:`P_{+}`), then :math:`P` changes from being left of :math:`Q` to being on :math:`Q` at :math:`I`.

  .. figure:: fig/intersection_vertex_left_on.svg
     :align: center
     :width: 520px
     :alt: The outgoing edge is shared, and the preceding Q vertex lies to the right of P.

     The outgoing edge is shared, and :math:`Q_{-}` lies to the right of :math:`P`.

- **RIGHT_ON.** if :math:`P_{+}` is linked to :math:`Q_{+}` (or :math:`Q_{-}`) and :math:`Q_{-}` (or :math:`Q_{+}`) lies to the left of (:math:`P_{-}`, :math:`I`, :math:`P_{+}`), then :math:`P` changes from being right of :math:`Q` to being on :math:`Q` at :math:`I`.

  .. figure:: fig/intersection_vertex_right_on.svg
     :align: center
     :width: 520px
     :alt: The outgoing edge is shared, and the preceding Q vertex lies to the left of P.

     The outgoing edge is shared, and :math:`Q_{-}` lies to the left of :math:`P`.

- **ON_ON.** if :math:`P_{+}` is linked to :math:`Q_{+}` (or :math:`Q_{-}`) and :math:`P_{-}` is linked to :math:`Q_{-}` (or :math:`Q_{+}`), then both incident edges at :math:`I` are shared by :math:`P` and :math:`Q`.

  .. figure:: fig/intersection_vertex_on_on.svg
     :align: center
     :width: 520px
     :alt: The incoming and outgoing edges are both shared by P and Q.

     Both incident edges at :math:`I` are shared by :math:`P` and :math:`Q`.

- **ON_LEFT.** if :math:`P_{-}` is linked to :math:`Q_{-}` (or :math:`Q_{+}`) and :math:`Q_{+}` (or :math:`Q_{-}`) lies to the right of (:math:`P_{-}`, :math:`I`, :math:`P_{+}`), then :math:`P` changes from being on :math:`Q` to being left of :math:`Q` at :math:`I`.

  .. figure:: fig/intersection_vertex_on_left.svg
     :align: center
     :width: 520px
     :alt: The incoming edge is shared, and the following Q vertex lies to the right of P.

     The incoming edge is shared, and :math:`Q_{+}` lies to the right of :math:`P`.

- **ON_RIGHT.** if :math:`P_{+}` is linked to :math:`Q_{+}` (or :math:`Q_{-}`) and :math:`Q_{-}` (or :math:`Q_{+}`) lies to the left of (:math:`P_{-}`, :math:`I`, :math:`P_{+}`), then :math:`P` changes from being on :math:`Q` to being right of :math:`Q` at :math:`I`.

  .. figure:: fig/intersection_vertex_on_right.svg
     :align: center
     :alt: The incoming edge is shared, and the following Q vertex lies to the left of P.

     The incoming edge is shared, and :math:`Q_{+}` lies to the left of :math:`P`.


Labelling a shared chain
^^^^^^^^^^^^^^^^^^^^^^^^

When the boundaries begin to overlap at an intersection, follow :math:`P`
along the shared edges until it leaves :math:`Q` on the left or right.
The sides before and after the overlap determine whether the contact is
a bounce or a crossing.

Let :math:`\mathrm{I} = (I_1, I_2, \ldots, I_k)`, with :math:`k > 1`,
be the vertices of a chain of consecutive shared edges on :math:`P`,
listed in traversal order. Label :math:`I_1` as :math:`x/\mathrm{on}`,
the intermediate vertices :math:`I_2, \ldots, I_{k-1}` as
:math:`\mathrm{on}/\mathrm{on}`, and :math:`I_k` as :math:`\mathrm{on}/y`,
where :math:`x, y \in \{\mathrm{left}, \mathrm{right}\}`.

.. figure:: fig/intersection_shared_chain.svg
   :name: fig-intersection-shared-chain
   :align: center
   :alt: Two panels show a shared chain of two edges. It ends at ON_RIGHT on the left and at ON_LEFT on the right.

   The two boundaries share the chain :math:`P_i \to P_{i+1} \to P_{i+2}`.
   In both panels, :math:`P_i` is ``LEFT_ON`` and :math:`P_{i+1}` is ``ON_ON``.
   The left panel shows a delayed crossing because :math:`P_{i+2}` is ``ON_RIGHT``.
   The right panel shows a delayed bounce because :math:`P_{i+2}` is ``ON_LEFT``.

Each polygonal intersection chain :math:`\mathrm{I}` can then be classified as follows:

- **Delayed crossing.** The sides differ, as in ``LEFT_ON`` followed by
  ``ON_RIGHT``. The walk changes side across the chain. Shown in :numref:`fig-intersection-shared-chain`.
- **Delayed bouncing.** The sides match, as in ``LEFT_ON`` followed by
  ``ON_LEFT``. The walk returns to the same side. Shown in :numref:`fig-intersection-shared-chain`.

Note that in the case of a delayed crossing we could actually mark any intersection vertex in :math:`\mathrm{I}` as crossing , as long as all other vertices in :math:`\mathrm{I}` are marked as bouncing.

.. figure:: fig/intersection_labels.svg
   :name: fig-intersection-labels
   :align: center
   :alt: The example polygons with one classification label at each of the nine shared points

   Labels after ``labelIntersections`` for the polygons in
   :numref:`fig-intersection-steps`. 


Marking entries and exits
^^^^^^^^^^^^^^^^^^^^^^^^^

Walk along a boundary ring of :math:`P` and keep track of whether the walk
is inside or outside :math:`Q`. 
Repeat the procedure with :math:`P` and :math:`Q` exchanged. 
Visit rings with ordinary or delayed crossings for both operations. 
For a union, also visit rings with ordinary or delayed
bounces because these contacts can connect parts of the output boundary.

Start at a vertex off the other boundary. 
If every vertex is shared, use an inserted midpoint on an edge that is not shared. 
Use the even-odd rule at this point to set the first mark. 
If the point is outside, the next crossing will be an ``ENTRY``. 
If it is inside, the next crossing will be an ``EXIT``. 
Carry this mark as you walk around the ring.

- **Crossing.** Give the vertex the current mark, then switch ``ENTRY``
  to ``EXIT`` or the other way around.
- **Bouncing.** The walk stays on the same side, so keep the current mark.
  Record the vertex as a candidate for splitting if the walk is inside
  the other polygon for an intersection, or outside for a union. These
  are the parts of the ring that the result keeps.
- **Delayed crossing.** Give both ends of the shared chain the same mark
  and switch it once after the last end. For an intersection, treat the
  first end as the crossing if the walk arrives from inside, or the last
  end if it arrives from outside. For a union, use the opposite end.
  For example, a walk that arrives from outside carries ``ENTRY`` through
  the shared chain. The intersection uses its last end, next to the
  part of the walk inside the other polygon.
- **Delayed bouncing.** Mark the two ends in turn and switch the mark after
  each one. The original mark is restored after the chain because the walk
  returns to the same side. If it arrives from inside for an intersection,
  or from outside for a union, record both ends as crossing candidates.

The following figures show the stored ``enex`` marks and candidate sets
after both calls to ``markEntries`` for the intersection of the polygons in
:numref:`fig-intersection-steps`. The candidate sets are shown before pairing.

.. figure:: fig/intersection_entries_p.svg
   :name: fig-intersection-entries-p
   :align: center
   :alt: Entry and exit marks on P with an empty first candidate set

   Entry and exit marks on :math:`P`. The call returns an empty
   ``firstCandidates`` set.

.. figure:: fig/intersection_entries_q.svg
   :name: fig-intersection-entries-q
   :align: center
   :alt: Entry and exit marks on Q with two split and two crossing candidates

   Entry and exit marks on :math:`Q`. In ``secondCandidates``, ``S`` marks
   two split candidates and ``C`` marks two crossing candidates. A point
   marked ``N / S`` has a split candidate with ``enex`` set to ``NEITHER``.

After marking both polygons, compare the candidates at each pair of linked
vertices. A bounce is split only when both vertices are candidates. Each
ring gets one extra vertex at the same point, and the two pairs are linked
for tracing. At a shared-chain end, both linked vertices are marked as
crossings if both are crossing candidates.

Tracing phase
-------------

Start at an unvisited crossing on :math:`P`. For an intersection, follow
the part of the current ring inside the other polygon. At an ``ENTRY``
vertex, walk forward along ``next`` to an ``EXIT`` vertex. At an ``EXIT``
vertex, walk backward along ``prev`` to an ``ENTRY`` vertex. For a union,
reverse these directions to follow the parts outside the other polygon.
At the opposite mark, switch rings through ``neighbour`` and use the mark
on the new ring to choose the next direction. Returning to the starting
vertex closes one boundary. Repeat from any remaining unvisited crossing
until all such boundaries are closed.

.. figure:: fig/tracing_intersection.svg
   :name: fig-tracing-intersection
   :align: center
   :alt: Gold intersection boundary with a horizontal edge from (3, 0) to (5, 0)

   Intersection :math:`\mathcal{P} \cap \mathcal{Q}`. 

.. figure:: fig/tracing_union.svg
   :name: fig-tracing-union
   :align: center
   :alt: Gold union boundary passing through Q4 between the same two crossings

   Union :math:`\mathcal{P} \cup \mathcal{Q}`. 



.. [FHP2019] Foster, Hormann, and Popa (2019).
   Clipping simple polygons with degenerate intersections.
   https://doi.org/10.1016/j.cagx.2019.100007
