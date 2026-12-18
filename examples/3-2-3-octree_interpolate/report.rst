Problem Description
===================

This example tests center-to-face interpolation on a quadtree over the
unit square. We measure errors separately for faces normal to the
:math:`x` and :math:`y` axes. We start with a
:math:`2 \times 2` grid, refine all four root cells, then refine six
of their children. The resulting grid has 34 interior leaves.

Before building the Morton order, we call ``ghost->sync_boundary()``.
It mirrors the refinement of each boundary face into the adjacent ghost
tree. Each boundary leaf now meets a ghost leaf at the same level.
At each corner, the ghost tree mirrors both coordinate directions.
Only the child touching the shared corner follows deeper refinement.

.. figure:: fig/center_to_face.svg
   :align: center
   :alt: Dark blue quadtree grid surrounded by a light gray layer of ghost cells

   Interior cells (dark blue) and ghost cells (light gray).

We refine every interior leaf once per step. The five grids contain
34, 136, 544, 2176 and 8704 leaves. The largest leaf width is
:math:`h=1/n`, where :math:`n=4,8,16,32,64`. On each grid, the same
function supplies the cell-center samples, the Dirichlet boundary
values and the exact solution at the face centers.

In both cases, we exclude boundary faces
because their values come directly from the Dirichlet condition.
Each interior face or subface contributes once. With face length
:math:`s_i` and interpolation error :math:`e_i`, the norms are

.. math::

   L_1 = \frac{\sum_i s_i |e_i|}{\sum_i s_i}, \qquad
   L_2 = \sqrt{\frac{\sum_i s_i e_i^2}{\sum_i s_i}}, \qquad
   L_\infty = \max_i |e_i|.

For each norm :math:`E`, the observed order is
:math:`p=\log_2(E_h/E_{h/2})`. The dashed lines show second-order
convergence.

Case 1. Quadratic function
--------------------------

For :math:`u(x,y)=x^2+2y^2`, the second derivatives are
:math:`u_{xx}=2` and :math:`u_{yy}=4`. On all five grids, the maximum
error on faces normal to the y-axis is twice that on faces normal to
the x-axis. Each refinement reduces both maxima by a factor of four.

.. figure:: fig/center_field_quadratic.svg
   :align: center
   :alt: Quadratic field increasing from the lower left to the upper right

   Quadratic field sampled at the initial cell centers.

.. csv-table:: Quadratic errors and orders for faces normal to the x-axis
   :file: data/error_quadratic_x.csv
   :header-rows: 1

.. figure:: fig/error_quadratic_x.png
   :align: center
   :alt: Quadratic interpolation errors for x-normal faces

   Convergence on faces normal to the x-axis.

.. csv-table:: Quadratic errors and orders for faces normal to the y-axis
   :file: data/error_quadratic_y.csv
   :header-rows: 1

.. figure:: fig/error_quadratic_y.png
   :align: center
   :alt: Quadratic interpolation errors for y-normal faces

   Convergence on faces normal to the y-axis.

Case 2. Sine product
--------------------

For :math:`u(x,y)=\sin(\pi x)\sin(\pi y)`, the maximum error converges
more slowly on the coarsest grids. Its order increases from 1.55 to
1.99 in both directions.

.. figure:: fig/center_field_nonlinear.svg
   :align: center
   :alt: Cell-centered sine product on the initial quadtree

   Nonlinear field sampled at the initial cell centers.

.. csv-table:: Errors and orders for faces normal to the x-axis
   :file: data/error_nonlinear_x.csv
   :header-rows: 1

.. figure:: fig/error_x.png
   :align: center
   :alt: Three error norms versus mesh width for x-normal faces

   Convergence on faces normal to the x-axis.

.. csv-table:: Errors and orders for faces normal to the y-axis
   :file: data/error_nonlinear_y.csv
   :header-rows: 1

.. figure:: fig/error_y.png
   :align: center
   :alt: Three error norms versus mesh width for y-normal faces

   Convergence on faces normal to the y-axis.
