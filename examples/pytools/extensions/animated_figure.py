"""Add a playable image sequence to a numbered Sphinx figure."""

import re
from pathlib import Path, PurePosixPath

from docutils import nodes
from docutils.parsers.rst import directives
from sphinx import addnodes
from sphinx.directives.patches import Figure


def frame_order(path):
    return tuple(
        int(part) if index % 2 else part
        for index, part in enumerate(re.split(r"([0-9]+)", path.name))
    )


class AnimatedFigure(Figure):
    option_spec = {
        **Figure.option_spec,
        "fps": directives.positive_int,
        "loop": directives.flag,
    }

    def run(self):
        pattern = PurePosixPath(self.arguments[0])
        env = self.state.document.settings.env
        _, directory = env.relfn2path(pattern.parent.as_posix())
        env.note_dependency(directory)
        frames = sorted(
            (path for path in Path(directory).glob(pattern.name) if path.is_file()),
            key=lambda path: (frame_order(path), path.name),
        )
        if not frames:
            raise self.error(f"No animation frames match {self.arguments[0]!r}.")

        fps = self.options.pop("fps", 4)
        loop = "loop" in self.options
        self.options.pop("loop", None)
        frame_uris = [(pattern.parent / frame.name).as_posix() for frame in frames]
        self.arguments[0] = frame_uris[0]
        result = super().run()
        figure = result[0]
        if len(frame_uris) == 1 or not isinstance(figure, nodes.figure):
            return result

        figure["classes"].append("animated-figure")
        next(figure.findall(nodes.image))["classes"].append("animated-figure-poster")

        # Image nodes let Sphinx publish each frame and resolve its URL.
        # The HTML template holds those URLs without initiating image requests.
        frame_list = addnodes.only(expr="html")
        loop_attribute = " data-loop" if loop else ""
        frame_list += nodes.raw(
            "",
            f'<template class="animated-figure-frames" data-fps="{fps}"{loop_attribute}>',
            format="html",
        )
        for uri in frame_uris[1:]:
            frame = nodes.image(uri=uri, alt="")
            frame.source, frame.line = figure.source, figure.line
            frame_list += frame
        frame_list += nodes.raw("", "</template>", format="html")
        figure.insert(1, frame_list)
        return result


def setup(app):
    app.add_directive("animated-figure", AnimatedFigure)
    return {"version": "1.0", "parallel_read_safe": True, "parallel_write_safe": True}
