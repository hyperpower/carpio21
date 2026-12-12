
.. _sample-problem:

Problem Description
===================

This sample report follows a point moving along a line segment and uses
illustrative data throughout.

Let $x$ be the **position** along a unit segment and let :math:`f(x)` be its
*sample value*. The position takes values between 0 and 1.

.. math::
   :label: sample-function

   f(x) = x^2, \qquad 0 \leq x \leq 1.

The values in :numref:`sample-values` are evaluated using :eq:`sample-function`.

.. note::

   The data describe an illustrative curve. They are placeholders for future
   example output.

.. _sample-algorithm:

Algorithm
=========

#. Choose the sample positions.
#. Evaluate the function at each position.
#. Export the result as a table and a chart.

:numref:`sample-workflow` shows how the steps fit together.

.. _sample-workflow:

.. drawio-figure:: fig/sample-workflow.drawio
   :alt: The input positions are evaluated and exported as a report.
   :align: center

   Workflow from sample positions to the report.

Implementation
--------------

The placeholder C++ implementation evaluates :eq:`sample-function`.

.. code-block:: cpp
   :caption: Evaluate the sample function
   :linenos:

   constexpr double square(double x) noexcept
   {
       return x * x;
   }

The same operation is available in the sample Python module.

.. literalinclude:: data/report_sample.py
   :language: python
   :caption: Python source included from a file

.. autofunction:: report_sample.square

Results
=======

Static image and numbered figure
--------------------------------

:numref:`sample-segment` illustrates the starting position. Use the
``image`` directive for a standalone image, as in the smaller illustration
below the figure.

.. _sample-segment:

.. figure:: fig/frame_1.svg
   :alt: A blue point at position 0.0 on a horizontal unit segment.
   :width: 440px
   :align: center

   Starting position of the example point.

.. image:: fig/frame_1.svg
   :alt: Small preview of the starting position.
   :width: 180px
   :align: center

Animated figure
---------------

Play :numref:`sample-motion` to see the point move through the sampled
positions. Use the frame controls to step through the sequence.

.. _sample-motion:

.. animated-figure:: fig/frame_*.svg
   :alt: A point moving from left to right along a unit segment.
   :align: center
   :fps: 2
   :loop:

   Motion of the sample point through frames 1, 2, and 10.

Interactive Plotly chart
------------------------

In :numref:`sample-curve`, hover over a marker to inspect its coordinates.
Drag to pan. Choose Zoom in the toolbar to zoom, or double-click to reset the axes.

.. plotly-figure:: data/sample_plot.py
   :name: sample-curve
   :align: center
   :depends: data/samples.csv

   Sample values along the unit segment.

Tables and downloads
--------------------

.. _sample-values:

.. csv-table:: Sample values loaded from a CSV file
   :file: data/samples.csv
   :header-rows: 1
   :widths: 40, 60

.. list-table:: Placeholder run times
   :header-rows: 1

   * - Step
     - Wall time
   * - Evaluate
     - 0.20 ms
   * - Export
     - 0.45 ms

.. table:: Placeholder system information
   :class: report-table
   
   ====================  ===================
   Item                  Value
   ====================  ===================
   Execution mode        Serial
   Floating-point type   Double precision
   ====================  ===================

:download:`Download the sample data <data/samples.csv>` or return to the
:ref:`problem description <sample-problem>`.

References
==========

The sample workflow can be used to illustrate report formatting [Sample]_.

.. [Sample] Example reference entry for testing citation formatting.
