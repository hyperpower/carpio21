"""Build the report fixture through the example runner."""

import argparse
import shutil
import sys
from pathlib import Path
from tempfile import TemporaryDirectory

FIXTURE_DIR = Path(__file__).resolve().parent
sys.path.insert(0, str(FIXTURE_DIR.parent))
import runtool as RT


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--builder", choices=("html", "singlehtml"), default="html")
    args = parser.parse_args()

    with TemporaryDirectory(prefix="carpio-report-") as temporary:
        case = Path(temporary) / "0-0-0-example_report_test_page"
        case.mkdir()
        shutil.copy2(FIXTURE_DIR / "report.rst", case / "report.rst")
        for directory in ("data", "fig"):
            shutil.copytree(
                FIXTURE_DIR / directory, case / directory,
                ignore=shutil.ignore_patterns("__pycache__"),
            )

        # Runer uses the entry point's parent directory to resolve the case.
        runner = RT.Runer(case / "run.py", ["report.rst", "data", "fig"])
        sample_module_path = str(case / "data")
        sys.path.insert(0, sample_module_path)
        try:
            return runner.build_doc(
                builder=args.builder,
                output_dir=FIXTURE_DIR / "build" / args.builder,
                warnings_as_errors=True,
            )
        finally:
            sys.path.remove(sample_module_path)


if __name__ == "__main__":
    sys.exit(main())
