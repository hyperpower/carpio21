import datetime
import sys
from pathlib import Path

from sphinx.environment.adapters.toctree import TocTree

sys.path.insert(0, str(Path(__file__).resolve().parent / 'extensions'))

extensions = ['sphinx.ext.autodoc',
              'sphinx.ext.mathjax',
              'sphinx_math_dollar',
              'sphinx.ext.graphviz',
              'animated_figure',
              'drawio_figure',
              'plotly_figure']

todo_include_todos = True
# templates_path = ['_templates']
master_doc    = 'report'
source_suffix = '.rst'

exclude_patterns = []
# add_function_parentheses = True
#add_module_names = True
# A list of ignored prefixes for module index sorting.
#modindex_common_prefix = []
numfig = True
project = u'Carpio'
copyright = u'2026, Chengsi ZHOU'

math_numfig = True
math_eqref_format   = "Eq.{number}"

version = ''
release = ''

pygments_style = "xcode"

# -- Options for HTML output ---------------------------------------------------
html_sidebars = {
    '**': [
        'about.html',
        'localtoc.html'
        # 'navigation.html',
#         'relations.html',
#         'searchbox.html',
#         'donate.html',
    ]
}
html_theme = 'alabaster'
html_theme_options = {
    "font_family": 'Palatino, "Times New Roman", Times, serif;',
    'page_width': '900px',  # text with 650 figure width 634
    'sidebar_width': '250px',
    "font_size" : '16px',
    "pre_bg" : "#f6f8fa",
}
html_context = {
    'current_time': datetime.datetime.now().strftime('%Y-%m-%d %H:%M:%S'),
}

html_show_sourcelink = False

html_static_path = ['_static']
# AnimateImages 2.3.1 is bundled with its MIT license for offline reports.
html_js_files = ['animate-images.umd.min.js', 'animated-figure.js']
html_css_files = [
    'animated-figure.css',
    'report-color-scheme.css',
    'report-tables.css',
]


def add_singlehtml_local_toc(app, pagename, templatename, context, doctree):
    """Use the report headings when singlehtml has no global toctree."""
    if app.builder.name != "singlehtml" or context.get("display_toc"):
        return
    if app.env.toc_num_entries.get(pagename, 0) <= 1:
        return

    toc = TocTree(app.env).get_toc_for(pagename, app.builder)
    context["toc"] = app.builder.render_partial(toc)["fragment"]
    context["display_toc"] = True


def setup(app):
    app.connect("html-page-context", add_singlehtml_local_toc)
