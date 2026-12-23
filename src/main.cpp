// main.cpp
//
// lineq-arduino
// Copyright (c) 2026 by David R. Van Wagner
// MIT License

#include "config.h"
#include "linefns.h"
#include "plot_line.h"
#include "stdin_tab5.h"

static void test();

void setup() {
#ifdef M5STACK
  auto cfg = M5.config();
  M5.begin(cfg);
#ifdef M5TAB5
  M5.Display.setRotation(3);
#endif //M5TAB5
#endif //M5STACK
  //Initialize serial (but don't wait for it to be connected, until there is an exception
  SerialDef.begin(9600);
  SerialDef.setTimeout(0); // so we don't wait for reads

  M5.Display.fillScreen(TFT_BLACK);
  M5.Display.setBaseColor(TFT_BLACK);      // Fill color used to clear newly scrolled lines
  M5.Display.setTextColor(TFT_WHITE, TFT_BLACK);
  M5.Display.setTextSize(3);
  constexpr int32_t output_top = 601;
  const int32_t input_height = M5.Display.fontHeight();
  M5.Display.setScrollRect(0, output_top, M5.Display.width(),
                           M5.Display.height() - output_top - input_height);
  M5.Display.setTextScroll(true);          // Enable automatic vertical scrolling
  M5.Display.setCursor(0, output_top);

  test();
}

void loop() {
}

static void handle(const char* input, struct line& l) {
  if (l.type == LINE_TYPE_NONE) {
    M5.Display.println("Failed to parse line.");
  } else if (l.type == LINE_TYPE_POINT) {
    M5.Display.printf("Point: (%s,%s) from: %s\n",
      frac_to_string(l.point.x), frac_to_string(l.point.y), input);
    plot_line(l);
  } else {
    M5.Display.printf("y-intercept: (0,%s), slope: %s from: %s\n", 
      frac_to_string(l.y_intercept), frac_to_string(l.slope), input);
    plot_line(l);
  }
}

static void test() {
  const char* sample = "2x + 3y = 10";
  struct line l = parse_line(sample);
  handle(sample, l);

  while (1) {
    std::string input = read_tab5_stdin();
    const char* inputs = input.c_str();
    if (inputs[0] == '\0')
      continue;
    if (input == "clear" or input == "cls") {
      M5.Display.clear(TFT_BLACK);
      init_plot();
      continue;
    }
    l = parse_line(inputs);
    handle(inputs, l);
  }
}