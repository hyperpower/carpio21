Problem Description
=============================

This test case illustrates definition of a field on octree field.

A root cell starts at level zero. Refining a cell halves its width along
each axis, creating two children in one dimension, four in two dimensions
and eight in three dimensions. A cell with no children is a *leaf*.

Each example starts with two root cells per axis on the unit domain.
We refine the root nearest the corner with all coordinates equal to one,
then refine its child nearest the same corner. 
The green dots mark where a cell-centered scalar would be stored. 
Each leaf contributes one dot. Only the leaves are shown, 
so the dots are not evenly spaced.

One dimension
-------------

In one dimension the tree is binary. The example checks that locating each center
returns the same leaf.

.. figure:: fig/binary_grid.svg
   :align: center
   :alt: Four leaf intervals with crosses at their endpoints and dots at their centers

   Octree in one dimension.

Two dimensions
--------------

In a quadtree, each refinement replaces one square with four smaller
squares.

.. figure:: fig/quadtree_grid.svg
   :align: center
   :alt: Ten squares with two successive refinements in the upper right corner

   Octree in two dimensions.

Three dimensions
----------------

In an octree each refinement replaces one cube with eight children.
The grid in :numref:`fig-octree-grid` contains 22 leaves. 

.. plotly-figure:: fig/octree_grid.div
   :name: fig-octree-grid
   :align: center

   Octree in three dimensions.
