"""Include Plotly HTML fragments or Python-generated plots as numbered figures."""

import runpy
from pathlib import Path

from docutils import nodes
from docutils.parsers.rst import directives
from sphinx.directives.patches import Figure
from sphinx.errors import SphinxError
from sphinx.transforms.post_transforms import SphinxPostTransform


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

    @staticmethod
    def render_script(source):
        from plotly.io import to_html

        figure = runpy.run_path(str(source)).get("fig")
        if figure is None:
            raise ValueError("The Python file must define a Plotly figure named 'fig'.")
        return to_html(
            figure,
            full_html=False,
            include_plotlyjs=False,
            config={"responsive": True},
        )


def setup(app):
    app.add_directive("plotly-figure", PlotlyFigure)
    app.add_post_transform(RenderPlotlyFigures)
    return {"version": "1.0", "parallel_read_safe": True, "parallel_write_safe": True}
