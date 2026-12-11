"""Export draw.io diagrams to SVG or include them as Sphinx figures."""

import argparse
import os
import shutil
import subprocess
import sys
from pathlib import Path
from tempfile import TemporaryDirectory


def _find_drawio() -> str:
    for name in ("drawio", "draw.io"):
        executable = shutil.which(name)
        if executable:
            return executable

    if sys.platform == "win32":
        locations = (
            ("ProgramFiles", "draw.io"),
            ("LOCALAPPDATA", "Programs/draw.io"),
        )
        for variable, directory in locations:
            if base := os.environ.get(variable):
                candidate = Path(base) / directory / "draw.io.exe"
                if candidate.is_file():
                    return str(candidate)
    elif sys.platform == "darwin":
        candidate = Path("/Applications/draw.io.app/Contents/MacOS/draw.io")
        if candidate.is_file():
            return str(candidate)

    raise FileNotFoundError(
        "Could not find draw.io Desktop. Add it to PATH or specify its executable."
    )


def export_svg(
    source: str | Path,
    output: str | Path | None = None,
    *,
    executable: str | Path | None = None,
) -> Path:
    """Export a draw.io file to SVG and return the absolute output path.

    By default, write an SVG next to the source with the same base name.
    """
    source = Path(source).resolve(strict=True)
    if not source.is_file():
        raise ValueError(f"Expected a draw.io file: {source}")

    destination = (
        Path(output).absolute() if output is not None else source.with_suffix(".svg")
    )
    if destination.suffix.lower() != ".svg":
        raise ValueError(f"Expected an output path ending in .svg: {destination}")
    if destination.resolve() == source:
        raise ValueError("The SVG output must differ from the source file.")

    drawio = str(executable) if executable is not None else _find_drawio()
    with TemporaryDirectory(prefix="drawio-", dir=destination.parent) as directory:
        exported = Path(directory) / "diagram.svg"
        result = subprocess.run(
            [
                drawio,
                "--export",
                "--format", "svg",
                "--border", "8",
                "--output", str(exported),
                str(source),
            ],
            capture_output=True,
            encoding="utf-8",
            errors="replace",
        )
        has_svg = exported.is_file() and exported.stat().st_size > 0
        if result.returncode or not has_svg:
            message = f"draw.io failed to export {source} (exit code {result.returncode})"
            if result.returncode == 0:
                message = f"draw.io did not produce an SVG for {source}"
            diagnostics = "\n".join(
                stream.strip() for stream in (result.stderr, result.stdout) if stream.strip()
            )
            raise RuntimeError(f"{message}\n{diagnostics}" if diagnostics else message)
        exported.replace(destination)

    return destination


def main() -> None:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("source", type=Path, help="Path to the draw.io file")
    parser.add_argument("-o", "--output", type=Path, help="Output SVG path")
    parser.add_argument("--executable", help="Path to the draw.io executable")
    args = parser.parse_args()

    try:
        output = export_svg(args.source, args.output, executable=args.executable)
    except (OSError, ValueError, RuntimeError) as error:
        parser.exit(1, f"{parser.prog}: error: {error}\n")
    print(output)


def setup(app):
    # The standalone exporter only needs the standard library.
    from docutils import nodes
    from sphinx.directives.patches import Figure
    from sphinx.errors import SphinxError
    from sphinx.transforms.post_transforms.images import ImageConverter

    class DrawIOFigure(Figure):
        def run(self):
            argument = self.arguments[0]
            if "://" in argument or Path(argument).suffix.lower() != ".drawio":
                raise self.error("drawio-figure requires a local .drawio file.")

            env = self.state.document.settings.env
            relative, filename = env.relfn2path(argument)
            env.note_dependency(relative)
            if not Path(filename).is_file():
                raise self.error(f"draw.io file not found: {argument}")

            result = super().run()
            if isinstance(result[0], nodes.figure):
                image = next(result[0].findall(nodes.image))
                # Docutils strips spaces when it normalizes the image URI.
                image["uri"] = argument
                image["drawio_figure"] = True
            return result

    class DrawIOConverter(ImageConverter):
        conversion_rules = [("application/x-drawio", "image/svg+xml")]

        def guess_mimetypes(self, node):
            return ["application/x-drawio"] if node.get("drawio_figure") else []

        def is_available(self):
            return True

        def convert(self, source, destination):
            try:
                export_svg(source, destination, executable=self.config.drawio_binary_path)
            except (OSError, RuntimeError, ValueError) as error:
                raise SphinxError(f"Could not export draw.io diagram {source}: {error}") from error
            return True

    app.add_config_value("drawio_binary_path", None, "env", types=(str,))
    app.add_directive("drawio-figure", DrawIOFigure)
    app.add_post_transform(DrawIOConverter)
    return {"version": "1.0", "parallel_read_safe": True, "parallel_write_safe": False}


if __name__ == "__main__":
    main()
