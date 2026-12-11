"""Reusable layout settings for Plotly figures."""

from plotly.graph_objects import Figure


def apply_plotly_defaults(fig: Figure) -> None:
    """Apply the shared margins and initial drag mode."""
    fig.update_layout(
        margin={"l": 0, "r": 0, "t": 0, "b": 0, "pad": 0},
        dragmode="pan",
    )
