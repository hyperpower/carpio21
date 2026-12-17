Problem Description
===================

An octree face connects an owner leaf to a neighboring leaf. Its normal
points out of the owner along the axis and orientation given by the face.
At a physical boundary, the owner is an interior leaf and the neighbor
is a ghost cell.

Face traversal
--------------

Use ``grid.faces()`` to visit each interior face once. Equal-level faces
point along the negative axis. At a refinement interface the normal points
from the fine leaf to the coarse leaf. Boundary normals point outward.
Use ``grid.faces(node)`` for all outward faces of one interior leaf.
Pass an axis to ``grid.faces(axis)`` or ``grid.faces(node, axis)`` to restrict
the traversal to faces normal to that axis.

Where a coarse cell meets several finer cells, each fine leaf touching
the interface contributes one subface. The sum of the subface measures
equals the measure of the coarse side.

Two dimensions
--------------

The grid has three rows and three columns of unit squares. Root indices
start at the lower left. Each root is split into four children. We then
refine the upper right child of root (1, 0) and the upper left child of
root (2, 1), giving 42 leaves.

The shaded node is the upper right child of the central root (1, 1).
Iterating over five faces.

.. figure:: fig/octree_face_2d.svg
   :align: center
   :alt: Five arrows point from near the owner center toward five colored face centers.

   The dot marks the owner center. Each arrow points to the midpoint of
   a different colored face. The two diagonal arrows point toward the
   orange and blue subfaces on the right.

Three dimensions
----------------

A face is a rectangle. Its measure is the area of the rectangle.

.. TODO: Add the 3D example.
