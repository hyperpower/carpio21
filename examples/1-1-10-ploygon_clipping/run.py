import os
import sys

PATH_PYTOOLS = os.path.abspath(os.path.join(os.path.dirname(__file__), "../pytools"))
sys.path.append(PATH_PYTOOLS)
import runtool as RT

FILE_ORIGINAL = [
    "main.cpp",
    "edge_intersections_plot.hpp",
    "CMakeLists.txt",
    "run.py",
    "report.rst",
]

if __name__ == "__main__":
    args = RT.parse_args()
    runner = RT.Runer(__file__, FILE_ORIGINAL)
    runner.run(args)
