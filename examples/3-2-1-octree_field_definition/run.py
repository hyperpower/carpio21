import os
import sys

sys.path.append(os.path.abspath(os.path.join(os.path.dirname(__file__), "../pytools")))
import runtool as RT

FILE_ORIGINAL = [
    "CMakeLists.txt",
    "main.cpp",
    "dim1.h",
    "dim2.h",
    "dim3.h",
    "report.rst",
    "run.py",
]

if __name__ == "__main__":
    runner = RT.Runer(__file__, FILE_ORIGINAL)
    runner.run(RT.parse_args())
