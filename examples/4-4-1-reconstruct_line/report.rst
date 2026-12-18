Problem Description
===================

This example shows a square domain $\Omega = [0, 1] \times [0, 1]$ cut by a line
$ax + by = \alpha$ into two parts, as shown in .

.. figure:: fig/problem_description.png
   :align: center

The domain is discretized by a uniform grid with $N \times N$ cells.
The line cut through each cell, the perprotion of the cell area on the negative side of the line is computed. The volume of friction ($f$) presetted, as shown in .

.. figure:: fig/fraction_preset.png
   :align: center

Interface Reconstruction
==========================

The problem is to reconstruct the interface of the volume fractions in cells. We refer to an  algortihm for solving this problem as a volume-of-fluid **interface reconstruciton algorithm**

PLIC
-------------
PLIC: piecewise linear interface calculation is a numerical representation of the interface using a line segment with an arbitrary orientation.


Youngs
+++++++++++++++++++
Youngs' Method is one of methods to evaluate the interface normal. Present method descript in [Scardovelli2003]_

.. figure:: fig/reconstruct_youngs_n8.png
   :align: center

.. csv-table:: Error Norm of Youngs Reconstruction
   :file: fig/youngs_error_table.txt

Centered Columns Scheme
+++++++++++++++++++++++++++

Method Descript in [Scardovelli2003]_, [Pilliod2004]_

.. figure:: fig/reconstruct_ccs_n8.png
   :align: center

.. csv-table:: Error Norm of CCS Reconstruction
   :file: fig/ccs_error_table.txt

ELVIRA
+++++++++++++++++++

ELVIRA uses backward, centered, and forward differences of the column and
row sums to form up to six candidate normals [Pilliod2004]_. Each candidate
line reproduces the volume fraction in the central cell. ELVIRA selects the
line with the smallest sum of squared volume fraction errors in the eight
neighboring cells [Scardovelli2003]_.

.. figure:: fig/reconstruct_elvira_n8.png
   :align: center
   :alt: ELVIRA interface segments and the prescribed line on an 8 by 8 grid.

   ELVIRA reconstruction on the $8 \times 8$ grid.

The table measures how closely each reconstructed segment preserves its
cell's volume fraction. It does not measure the error in the interface normal.

.. csv-table:: Volume fraction error norms for ELVIRA
   :file: fig/elvira_error_table.txt

Reference
===================

.. [Scardovelli2003] Scardovelli, R., Zaleski, S., 2003. 
                     Interface reconstruction with least‐square fit and split Eulerian–Lagrangian advection. 
                     Numerical Methods in Fluids 41, 251–274. https://doi.org/10.1002/fld.431

.. [Pilliod2004] Pilliod Jr., J.E., Puckett, E.G., 2004. Second-order accurate volume-of-fluid algorithms for tracking material interfaces. Journal of Computational Physics 199, 465–502. https://doi.org/10.1016/j.jcp.2003.12.023
