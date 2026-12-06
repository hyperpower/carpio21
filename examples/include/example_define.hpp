#ifndef _EXAMPLE_DEFINE_HPP_
#define _EXAMPLE_DEFINE_HPP_

#include <cmath>
#include <cstddef>
#include <limits>
#include <stdexcept>
#include <string>

const std::string FIG_PATH = "./fig/";
const std::string DATA_PATH = "./data/";

const int fig_width  = static_cast<int>(590 * 1.3);
const int fig_height = static_cast<int>(400 * 1.3);
// const int fig_width  = 1800;
// const int fig_height = 1500;

struct HtmlFigureSize {
    int width_px;
    int height_px;
    int font_size_pt;
};

// Compute the canvas width-to-height ratio for one row of square panels.
// Margins and gaps are fractions of the canvas dimensions.
inline constexpr double FigureAspectRatio(std::size_t panel_count,
                                          double left_margin,   double right_margin,
                                          double bottom_margin, double top_margin,
                                          double panel_gap) {
    if (panel_count == 0 || !(left_margin >= 0.0 && right_margin >= 0.0
                             && bottom_margin >= 0.0 && top_margin >= 0.0)
        || !(0.0 <= panel_gap && panel_gap < 1.0)) {
        throw std::invalid_argument("Invalid panel count, margins, or panel gap");
    }

    const double available_height = 1.0 - (bottom_margin + top_margin);
    const double panels_width = 1.0 - (left_margin + right_margin)
                              - static_cast<double>(panel_count - 1) * panel_gap;
    if (available_height <= 0.0 || panels_width <= 0.0) {
        throw std::invalid_argument("The margins and gaps leave no room for the panels");
    }

    return available_height / (panels_width / static_cast<double>(panel_count));
}

inline constexpr double FigureAspectRatio(std::size_t panel_count,
                                          double outer_margin,
                                          double panel_gap) {
    return FigureAspectRatio(panel_count, outer_margin, outer_margin,
                             outer_margin, outer_margin, panel_gap);
}

// Use the displayed image width in CSS pixels, excluding any border or padding.
// The aspect ratio is width divided by height. The pixel scale controls raster
// resolution. The font estimate assumes 96 pixels per inch and fontscale 1.
inline HtmlFigureSize FigureSizeForHtml(double display_width_px,
                                       double aspect_ratio,
                                       double pixel_scale = 2.0,
                                       double html_font_size_px = 16.0) {
    if (!std::isfinite(display_width_px) || display_width_px <= 0.0
        || !std::isfinite(aspect_ratio) || aspect_ratio <= 0.0
        || !std::isfinite(pixel_scale) || pixel_scale <= 0.0
        || !std::isfinite(html_font_size_px) || html_font_size_px <= 0.0) {
        throw std::invalid_argument("Figure settings must be finite and positive");
    }

    const double width = std::round(display_width_px * pixel_scale);
    const double height = std::round(width / aspect_ratio);
    const double actual_scale = width / display_width_px;
    const double font_size = std::round(html_font_size_px * (72.0 / 96.0) * actual_scale);
    constexpr int max_size = (std::numeric_limits<int>::max)();
    if (width < 1.0 || width > max_size || height < 1.0 || height > max_size
        || font_size < 1.0 || font_size > max_size) {
        throw std::out_of_range("Figure dimensions and font size must fit in positive integers");
    }

    return {static_cast<int>(width), static_cast<int>(height), static_cast<int>(font_size)};
}


#endif 
