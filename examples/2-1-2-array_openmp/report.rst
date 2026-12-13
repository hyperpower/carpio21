
Array Operation Test
======================
One OpenMP team executes five Carpio BLAS operations to compute
:math:`c_i = a_i + b_i - a_i b_i + 5a_i`. Both multiplications reuse the same
temporary array. The timer includes the parallel region and excludes array
allocation, initialization and verification. With :math:`a_i=2` and
:math:`b_i=1`, every output element must equal 11.

Wall Time
---------

For each array length :math:`N` and thread count :math:`p`, the test runs
once to warm up and then records three timings. The median wall time
:math:`T_p(N)` is measured in milliseconds. Both axes use logarithmic scales.

.. figure:: fig/arrayop_time.png
   :alt: Median wall time versus array length for 1, 2, 4, 6 and 8 threads
   :align: center

   Wall time for the five BLAS operations. Lower values indicate faster execution.

Speedup
-------

The second plot uses the same measurements. For each array length, the
baseline is the OpenMP run with one thread. The speedup is

.. math::

   S_p(N) = \frac{T_1(N)}{T_p(N)}.

.. figure:: fig/arrayop_speedup.png
   :alt: Speedup versus array length relative to the one-thread run
   :align: center

   A speedup of 2 means the computation took half the one-thread time.
   Values below 1 indicate a slowdown.

Array Blocking
--------------

This test fixes the array length at 10 million elements and uses eight
threads. Each thread owns a contiguous range of 1,250,000 elements and
completes all five operations on one block before moving to the next.
The last block in each range may be shorter. The test checks all output
elements after each block size.

.. figure:: fig/arrayop_block.png
   :alt: Median wall time for nine block sizes and the unblocked BLAS baseline
   :align: center

   Wall time versus block size. Each K represents 1,024 elements.
   Lower values indicate faster execution.

Both curves use one warm-up and the median of three timed runs. The dashed
line shows the original eight-thread BLAS implementation. Its five passes
synchronize between operations, while the blocked loops work independently.
The difference therefore includes both memory locality and synchronization
effects. Use the solid curve to compare block sizes.

Results and Discussion
----------------------

In this run, all four multithreaded configurations reached their highest
measured speedup at one million elements. With eight threads, the speedup
rose from 5.6 at 500,000 elements to 15.6 at one million, then dropped to
1.65 at two million. From three million elements onward, most timings were
close to the one-thread baseline, and some configurations ran more slowly.

For small arrays, thread coordination can take a substantial fraction of
the total time. For larger arrays, the five operations repeatedly traverse
four double-precision arrays. Their combined size grows from 32 MB at one
million elements to 64 MB at two million and 96 MB at three million.
As more data must come from main memory, the threads may compete for
memory bandwidth.

The peak speedup exceeds the thread count. Cache reuse and timing variation
may contribute to this result. The test measures wall time alone, so it
cannot establish the cause of the peak or a universal array-size threshold.
