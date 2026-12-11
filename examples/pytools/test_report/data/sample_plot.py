"""Build the interactive sample curve for the example report."""

import csv
from pathlib import Path

import plotly.graph_objects as go

from plotly_predefine import apply_plotly_defaults


with Path(__file__).with_name("samples.csv").open(encoding="utf-8", newline="") as stream:
    samples = list(csv.DictReader(stream))

fig = go.Figure(
    go.Scatter(
        x=[float(sample["x"]) for sample in samples],
        y=[float(sample["value"]) for sample in samples],
        mode="lines+markers",
    )
)
fig.update_layout(
    template="plotly_white",
    xaxis_title="Position x",
    yaxis_title="Sample f(x)",
    height=340,
)
apply_plotly_defaults(fig)
