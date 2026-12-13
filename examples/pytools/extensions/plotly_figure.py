"""Include Plotly HTML fragments or Python-generated plots as numbered figures."""

import runpy
from math import isfinite
from pathlib import Path

from docutils import nodes
from docutils.parsers.rst import directives
from sphinx.directives.patches import Figure
from sphinx.errors import SphinxError
from sphinx.transforms.post_transforms import SphinxPostTransform


_INHERIT_PAGE_FONT = """
const plot = document.getElementById('{plot_id}');
const fontFamily = getComputedStyle(plot.parentElement).fontFamily;
return document.fonts.ready.then(() => Plotly.relayout(plot, {'font.family': fontFamily}));
"""


_INHERIT_PAGE_FONT_SIZE = """
const plot = document.getElementById('{plot_id}');
const size = parseFloat(getComputedStyle(plot.parentElement).fontSize);
if (size >= 1) return Plotly.relayout(plot, {'font.size': size});
"""


class PlotlyFigure(Figure):
    option_spec = {
        "align": Figure.option_spec["align"],
        "name": Figure.option_spec["name"],
        "depends": directives.unchanged,
    }

    def run(self):
        settings = self.state.document.settings
        if not settings.file_insertion_enabled or not settings.raw_enabled:
            raise self.warning("plotly-figure requires file insertion and raw HTML.")

        argument = self.arguments[0]
        if "://" in argument or Path(argument).suffix.lower() not in (".py", ".div"):
            raise self.error("plotly-figure requires a local .py or .div file.")

        relative, filename = settings.env.relfn2path(argument)
        settings.env.note_dependency(relative)
        if not Path(filename).is_file():
            raise self.error(f"Plotly source file not found: {argument}")

        dependencies = self.options.pop("depends", "")
        for dependency in dependencies.splitlines():
            if dependency.strip():
                relative, _ = settings.env.relfn2path(dependency.strip())
                settings.env.note_dependency(relative)

        result = super().run()
        if isinstance(result[0], nodes.figure):
            image = next(result[0].findall(nodes.image))
            placeholder = nodes.raw("", "", format="html", plotly_source=filename)
            placeholder.source, placeholder.line = self.state_machine.get_source_and_line(
                self.lineno
            )
            image.replace_self(placeholder)
            # Sphinx needs a nonempty caption to assign a figure number.
            if Path(filename).suffix.lower() == ".div" and not self.content:
                result[0] += nodes.caption("", Path(filename).stem.replace("_", " "))
        return result


class RenderPlotlyFigures(SphinxPostTransform):
    default_priority = 500
    formats = ("html",)

    def run(self, **kwargs):
        needs_plotlyjs = False
        for node in list(self.document.findall(nodes.raw)):
            if filename := node.get("plotly_source"):
                source = Path(filename)
                try:
                    if source.suffix.lower() == ".py":
                        html = self.render_script(source)
                        needs_plotlyjs = True
                    else:
                        html = source.read_text(encoding="utf-8")
                except (Exception, SystemExit) as error:
                    raise SphinxError(f"Could not render Plotly figure {source}: {error}") from error

                node.replace_self(nodes.raw("", html, format="html"))

        if needs_plotlyjs:
            from plotly.offline import get_plotlyjs

            self.document.insert(0, nodes.raw("", f"<script>{get_plotlyjs()}</script>", format="html"))

    def render_script(self, source):
        import plotly.graph_objects as go
        from plotly.io import to_html

        figure = runpy.run_path(str(source)).get("fig")
        if figure is None:
            raise ValueError("The Python file must define a Plotly figure named 'fig'.")

        figure = go.Figure(figure)
        margin = {"l": 0, "r": 0, "t": 0, "b": 0, "pad": 0}
        margin.update(figure.layout.margin.to_plotly_json())
        dragmode = figure.layout.dragmode
        figure.update_layout(margin=margin, dragmode="pan" if dragmode is None else dragmode)

        theme_options = self.config.html_theme_options
        post_scripts = []
        if figure.layout.font.family is None:
            family = theme_options.get("font_family")
            if family:
                figure.layout.font.family = family.strip().removesuffix(";").rstrip()
            else:
                post_scripts.append(_INHERIT_PAGE_FONT)

        size = theme_options.get("font_size")
        if figure.layout.font.size is None and size is not None:
            css_size = str(size).strip().removesuffix(";").rstrip().lower()
            try:
                pixels = float(css_size.removesuffix("px"))
            except ValueError:
                post_scripts.append(_INHERIT_PAGE_FONT_SIZE)
            else:
                if isfinite(pixels) and pixels >= 1:
                    figure.layout.font.size = pixels

        return to_html(
            figure,
            full_html=False,
            include_plotlyjs=False,
            post_script=post_scripts or None,
            config={"responsive": True},
        )


def setup(app):
    app.add_directive("plotly-figure", PlotlyFigure)
    app.add_post_transform(RenderPlotlyFigures)
    return {"version": "1.1", "parallel_read_safe": True, "parallel_write_safe": True}
