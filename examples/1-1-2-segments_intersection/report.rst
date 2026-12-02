Problem 1 Two Segments Intersection
===================================

Description
-----------

The example uses ``ClassifySegmentIntersection2()`` from
``intersection_2_segments.hpp`` to classify two closed segments P and Q.
A zero-length segment is treated as a point.

The classifier first rejects disjoint bounding boxes. 
It uses adaptive orientation tests on the original endpoints 
and compares the ordered endpoints along the common line for collinear segments.

.. list-table:: Alternatives in the classification result
   :header-rows: 1

   * - Result type
     - Meaning
   * - ``std::monostate``
     - The segments have no point in common.
   * - ``SegmentCrossing``
     - The interiors cross at one point.
   * - ``SegmentPointContact``
     - One input endpoint is common to both segments. The result records
       where it lies on P and Q.
   * - ``SegmentOverlap``
     - The segments share an interval of positive length. Its two boundaries
       are returned in the direction from the start of P toward its end.

The example uses ``std::get_if`` to inspect the result. When it needs
coordinates or parameters, it calls ``EvaluateSegmentIntersection2()`` with
the original endpoints in the same order. The evaluator returns the point,
its parameter ``alpha`` on P, and its parameter ``beta`` on Q. A start has
parameter 0, an end has parameter 1, and a degenerate segment uses parameter
0. An interior crossing requires interpolation. Contacts and overlap
boundaries reuse existing input coordinates.

Results
-------

The examples show how to interpret and plot the four result types.

No intersection
^^^^^^^^^^^^^^^^^^

The segments are disjoint. The plot shows only the input segments.

There is no geometric parameter pair. Evaluating the ``std::monostate``
result directly returns the default ``point = (0, 0)``, ``alpha = 0``, and
``beta = 0``. The classification distinguishes this default from a real
intersection at the origin.

In this example, the bounding boxes are disjoint and no point is plotted.

.. figure:: fig/NO.png
   :alt: Disjoint segments
   :align: center

   Disjoint segments.


Point Contact
^^^^^^^^^^^^^

A ``SegmentPointContact`` means that P and Q share exactly one point
supplied by an input endpoint. The result records its position on each
segment.

.. list-table:: Possible point contacts
   :header-rows: 1

   * - Case No.
     - Possible positions on P 
     - Possible positions on Q
     - Is Collinear?
   * - 1
     - ``Start`` or ``End``
     - ``Start`` or ``End``
     - ``false``
   * - 2
     - ``Start`` or ``End``
     - ``Start`` or ``End``
     - ``true``
   * - 3
     - ``Start`` or ``End``
     - ``Interior``
     - ``false``
   * - 4
     - ``Interior``
     - ``Start`` or ``End``
     - ``false``
   * - 5
     - ``Degenerate``
     - ``Start`` or ``End``
     - ``false``
   * - 6
     - ``Start`` or ``End``
     - ``Degenerate``
     - ``false``
   * - 7
     - ``Degenerate``
     - ``Interior``
     - ``false``
   * - 8
     - ``Interior``
     - ``Degenerate``
     - ``false``
   * - 9
     - ``Degenerate``
     - ``Degenerate``
     - ``false``

In cases 1 and 2, either endpoint of P can meet either endpoint of Q.
The classifier sets the collinear flag only when two positive-length
segments on the same line meet at one endpoint (case 2).

Evaluation returns ``alpha`` on P and ``beta`` on Q. The parameter is 0
at ``Start`` or ``Degenerate``, 1 at ``End``, and strictly between 0 and 1
at ``Interior``. Reversing a positive-length segment exchanges its start and
end and changes its parameter from *t* to *1 − t*. Swapping P and Q exchanges
the two positions and parameters.

Non-collinear endpoint contact
""""""""""""""""""""""""""""""

Both segments start at ``(-1, 0)``. The positions are ``(Start, Start)``
and the parameter pair is ``(0, 0)``.

.. figure:: fig/CONNECT.png
   :alt: Non-collinear endpoint contact
   :align: center

   Non-collinear endpoint contact.

Collinear endpoint contact
""""""""""""""""""""""""""

P runs from ``(-3, 0)`` to ``(1, 0)`` and Q continues to ``(3, 0)``.
The positions at ``(1, 0)`` are ``(End, Start)`` and the parameter
pair is ``(1, 0)``.

.. figure:: fig/COLLINEAR_CONTACT.png
   :alt: Collinear endpoint contact
   :align: center

   Collinear endpoint contact.

Endpoint touches the interior
"""""""""""""""""""""""""""""

Q starts at ``(2, 0)``, three quarters of the way along P. The positions
are ``(Interior, Start)`` and the parameter pair is ``(0.75, 0)``.

.. figure:: fig/TOUCH.png
   :alt: Endpoint touches the interior
   :align: center

   Endpoint touches the interior.

A zero-length segment meets an endpoint
"""""""""""""""""""""""""""""""""""""""

P is the point ``(2, 0)``, where Q ends. The positions are
``(Degenerate, End)`` and the parameter pair is ``(0, 1)``.

.. figure:: fig/POINT_AT_ENDPOINT.png
   :alt: A zero-length segment meets an endpoint
   :align: center

   A zero-length segment meets an endpoint.

A zero-length segment lies in the interior
""""""""""""""""""""""""""""""""""""""""""

Q is the point ``(1, 0)``, three quarters of the way along P from
``(-2, 0)`` to ``(2, 0)``. The positions are ``(Interior, Degenerate)``
and the parameter pair is ``(0.75, 0)``.

.. figure:: fig/POINT_IN_INTERIOR.png
   :alt: A zero-length segment lies in the interior
   :align: center

   A zero-length segment lies in the interior.

Two zero-length segments coincide
"""""""""""""""""""""""""""""""""

P and Q both represent ``(1, 1)``. The positions are
``(Degenerate, Degenerate)`` and the parameter pair is ``(0, 0)``.

.. figure:: fig/COINCIDENT_POINTS.png
   :alt: Two zero-length segments coincide
   :align: center

   Two zero-length segments coincide.


OVERLAP
^^^^^^^

The collinear segments overlap along part of their lengths. Both boundaries
of the ``SegmentOverlap`` are evaluated to draw the common interval.

Each boundary yields a point and its own parameter pair. The boundaries
are ordered along P, so ``alpha`` increases. The ``beta`` values increase
for matching directions and decrease for opposite directions. Evaluating
the variant directly returns the first boundary along P.

In this example, the first boundary is ``(0, -1)``, with ``alpha = 0``
and ``beta = 1/3``. The last is ``(2, 1)``, with ``alpha = 0.5`` and
``beta = 1``.

.. figure:: fig/OVERLAP.png
   :alt: Partial collinear overlap
   :align: center

   Partial collinear overlap.


SAME
^^^^

The ``SegmentOverlap`` covers both segments completely. Complete overlap
also applies when their directions are opposite.

For complete overlap, the parameter pairs are ``(0, 0)`` and ``(1, 1)``
when the directions match, or ``(0, 1)`` and ``(1, 0)`` when they are
opposite.

In this example, the directions match. The first boundary is
``(-1, -1)`` with parameters ``(0, 0)``, and the last is ``(2, 2)``
with parameters ``(1, 1)``.

.. figure:: fig/SAME.png
   :alt: Complete collinear overlap
   :align: center

   Complete collinear overlap.


INTERSECT
^^^^^^^^^

The interiors cross. The example evaluates the ``SegmentCrossing`` to
compute and plot the common point.

Evaluation returns the computed point and two parameters, both strictly
between 0 and 1.

In this example, the point is approximately ``(0.405281, 0.370264)``,
with ``alpha = 0.567547`` and ``beta = 0.584386``.

.. figure:: fig/INTERSECT.png
   :alt: Interior-to-interior crossing
   :align: center

   Interior-to-interior crossing.


Problem 2 Multiple Segments Intersection 
=========================================

Description
---------------

The input is a set S of segments in the plane (each defined by a pair of points). The output is
a list of all the places where these line segments intersect.

Method 1 Trivial n2
^^^^^^^^^^^^^^^^^^^^^^^

There’s a trivial :math:`O(n^2)` algorithm: Just apply segment intersection to all pairs of segments.
 
Method 2 Sweep Line -- Bentley-Ottmann
^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^

The Bentley-Ottmann algorithm finds all intersections among a set of line segments using a sweep line.
It moves a vertical line from left to right and processes segment endpoints and discovered intersection points as events.
During the sweep, an ordered status structure stores the segments crossing the sweep line, so new intersections only need to be tested between neighboring segments.
For :math:`n` segments and :math:`k` intersections, the typical running time is :math:`O((n + k) \log n)`, which is more efficient than checking every pair when the number of intersections is small.




Example
-------------------------------

Case1 - Normal Intersection
^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^

Segemnts are in trivial case. None of them are vertial nor horizontal. Intersections are expected on segement, not 
on segment ends. Input data are shown in :numref:`table-case1`.


.. _table-case1:
.. csv-table:: Input Segments for case1
   :file: data/bo_case1.txt
   :widths: 25, 25, 25, 25
   :header-rows: 1


Intersection results are shown in :numref:`fig-bo_case1`.


.. _fig-bo_case1:
.. figure:: fig/bo_case1.png
   :alt: Figure intersection case1
   :align: center 

   Normal intersections




