// plot_line_tab5.cpp
//
// lineq-arduino
// Copyright (c) 2026 by David R. Van Wagner
// MIT License

#include "config.h"

#include "plot_line.h"

#include <cmath>

int left = 0;
int top = 0;
int width = 1280;
int height = 601;
int scale = 30; // pixels per unit

static bool clip_line_to_plot(double& x0, double& y0, double& x1, double& y1) {
    const double dx = x1 - x0;
    const double dy = y1 - y0;
    const double p[] = { -dx, dx, -dy, dy };
    const double q[] = {
        x0 - left,
        left + width - 1 - x0,
        y0 - top,
        top + height - 1 - y0
    };
    double t0 = 0;
    double t1 = 1;

    for (int i = 0; i < 4; ++i) {
        if (p[i] == 0) {
            if (q[i] < 0) {
                return false;
            }
            continue;
        }

        double t = q[i] / p[i];
        if (p[i] < 0) {
            if (t > t1) {
                return false;
            }
            if (t > t0) {
                t0 = t;
            }
        } else {
            if (t < t0) {
                return false;
            }
            if (t < t1) {
                t1 = t;
            }
        }
    }

    const double original_x0 = x0;
    const double original_y0 = y0;
    x0 = original_x0 + t0 * dx;
    y0 = original_y0 + t0 * dy;
    x1 = original_x0 + t1 * dx;
    y1 = original_y0 + t1 * dy;
    return true;
}

static int colors[] = { TFT_RED, TFT_GREEN, TFT_BLUE, TFT_YELLOW, TFT_CYAN, TFT_MAGENTA, TFT_ORANGE, TFT_PURPLE };
static int color_index = -1;

void init_plot() {
    M5.Display.fillRect(left, top, width, height, TFT_BLACK); // Clear the display area for the line

    M5.Display.drawLine(left + width / 2, top, left + width / 2, top + height - 1, TFT_WHITE); // Draw the y-axis
    M5.Display.drawLine(left, top + height / 2, left + width - 1, top + height / 2, TFT_WHITE); // Draw the x-axis

    const int origin_x = left + width / 2;
    const int origin_y = top + height / 2;
    for (int unit = -(width / (2 * scale)); unit <= width / (2 * scale); ++unit) {
        if (unit == 0) {
            continue;
        }
        int x = origin_x + unit * scale;
        if (x >= left && x < left + width) {
            int tick_length = unit % 5 == 0 ? 21 : 7;
            int tick_start = -tick_length / 2;
            int tick_end = tick_start + tick_length - 1;
            M5.Display.drawLine(x, origin_y + tick_start, x, origin_y + tick_end, TFT_WHITE);
        }
    }
    for (int unit = -(height / (2 * scale)); unit <= height / (2 * scale); ++unit) {
        if (unit == 0) {
            continue;
        }
        int y = origin_y + unit * scale;
        if (y >= top && y < top + height) {
            int tick_length = unit % 5 == 0 ? 21 : 7;
            int tick_start = -tick_length / 2;
            int tick_end = tick_start + tick_length - 1;
            M5.Display.drawLine(origin_x + tick_start, y, origin_x + tick_end, y, TFT_WHITE);
        }
    }
}

void plot_line(struct line line) {
    static int init_done = 0;
    if (!init_done) {
        init_plot();
        init_done = 1;
    }

    color_index = (color_index + 1) % (sizeof(colors) / sizeof(*colors));
    int color = colors[color_index];

    double x0 = left;
    double x1 = left + width - 1;
    double center_x = left + width / 2.0;
    double center_y = top + height / 2.0;

    if (line.type == LINE_TYPE_POINT) {
        const double point_x = frac_to_double(line.point.x);
        const double point_y = frac_to_double(line.point.y);
        if (!std::isfinite(point_x) || !std::isfinite(point_y)) {
            return;
        }

        const int pixel_x = static_cast<int>(std::lround(center_x + point_x * scale));
        const int pixel_y = static_cast<int>(std::lround(center_y - point_y * scale));
        if (pixel_x >= left && pixel_x < left + width &&
            pixel_y >= top && pixel_y < top + height) {
            M5.Display.fillCircle(pixel_x, pixel_y, 3, color);
        }
        return;
    }

    double slope = frac_to_double(line.slope);
    double y_intercept = frac_to_double(line.y_intercept);
    if (!std::isfinite(slope) || !std::isfinite(y_intercept)) {
        return;
    }

    double y0 = center_y - (slope * (x0 - center_x) / scale + y_intercept) * scale;
    double y1 = center_y - (slope * (x1 - center_x) / scale + y_intercept) * scale;
    if (clip_line_to_plot(x0, y0, x1, y1)) {
        M5.Display.drawLine(static_cast<int>(x0), static_cast<int>(y0),
                            static_cast<int>(x1), static_cast<int>(y1), color);
    }
}