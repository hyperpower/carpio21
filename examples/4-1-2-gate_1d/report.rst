Problem Description
===================

The 1D gate profile has been initialized as:

.. math::
   x &\in [0.25, 0.75]   , \phi = 1,  \\
   x &\notin [0.25, 0.75], \phi = 0
   :label: eq_initial

The velocity is :math:`u=1` m/s. After 1 seconds (100 steps with :math:`\Delta t = 0.01`), the final profile should be 

.. math::
   x \in [1.25, 1.75]&, \phi = 1,  \\
     else            &, \phi = 0
   :label: eq_final 

.. figure:: fig/illustration.png
   :alt: the gate profile
   :align: center 

   Illustration of the problem.

Results
===================

First Order Upwind
-------------------
The first scheme is first-order upwind (FOU).

.. animated-figure:: fig/fou_phi_*.png
   :name: fig-gate-1d-fou
   :align: center
   :alt: The first-order upwind and exact gate profiles move to the right.
   :fps: 10
   :loop:

   The first-order upwind solution gradually smooths both edges of the gate.

.. figure:: fig/fou_phi-last.png
   :alt: the gate profile
   :align: center 

   First Order Upwind (Last Step).

QUICK 
-------------------
The second scheme is QUICK. Its accuracy is better than FOU.

.. animated-figure:: fig/QUICK_phi_*.png
   :name: fig-gate-1d-quick
   :align: center
   :alt: The QUICK and exact gate profiles move to the right.
   :fps: 10
   :loop:

   The QUICK solution keeps both edges of the moving gate sharper than FOU.

.. figure:: fig/QUICK_phi-last.png
   :alt: the gate profile
   :align: center 

   QUICK (Last Step).

Normal Compare
---------------------
Here, we plot Norm1, Norm2 and Norminf changing with steps.

.. figure:: fig/fou_norm.png
   :alt: the gate profile
   :align: center 

   FOU Norm.

.. figure:: fig/QUICK_norm.png
   :alt: the gate profile
   :align: center 

   QUICK Norm.
