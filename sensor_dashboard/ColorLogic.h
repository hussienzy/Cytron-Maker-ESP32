#pragma once
#include <stdint.h>
#include <math.h>

enum class NamedColor : uint8_t {
  Calibrate, TooDark, TooBright, Uncertain, Black, Grey, White,
  Red, Orange, Yellow, Green, Cyan, Blue, Purple, Magenta, Pink, Brown
};

inline const char *colorName(NamedColor color) {
  switch (color) {
    case NamedColor::Calibrate: return "Calibrate";
    case NamedColor::TooDark: return "Too dark";
    case NamedColor::TooBright: return "Too bright";
    case NamedColor::Black: return "Black";
    case NamedColor::Grey: return "Grey";
    case NamedColor::White: return "White";
    case NamedColor::Red: return "Red";
    case NamedColor::Orange: return "Orange";
    case NamedColor::Yellow: return "Yellow";
    case NamedColor::Green: return "Green";
    case NamedColor::Cyan: return "Cyan";
    case NamedColor::Blue: return "Blue";
    case NamedColor::Purple: return "Purple";
    case NamedColor::Magenta: return "Magenta";
    case NamedColor::Pink: return "Pink";
    case NamedColor::Brown: return "Brown";
    default: return "Uncertain";
  }
}

struct ColorReference {
  uint16_t r, g, b, c;
  ColorReference(uint16_t red = 0, uint16_t green = 0, uint16_t blue = 0, uint16_t clear = 0)
      : r(red), g(green), b(blue), c(clear) {}
  // 50 ms integration: use a conservative limit below the ADC saturation level.
  static constexpr uint16_t saturationLimit = 17000;
  bool valid() const {
    return r >= 20 && g >= 20 && b >= 20 && c >= 100 &&
           r < saturationLimit && g < saturationLimit && b < saturationLimit && c < saturationLimit;
  }
  NamedColor classify(uint16_t red, uint16_t green, uint16_t blue, uint16_t clear) const {
    if (!valid()) return NamedColor::Calibrate;
    if (red >= saturationLimit || green >= saturationLimit || blue >= saturationLimit || clear >= saturationLimit)
      return NamedColor::TooBright;
    if (clear < 6) return NamedColor::TooDark; // Darkness is not proof of black paint.
    const float brightness = float(clear) / c;
    if (brightness < 0.04f) return NamedColor::Black;
    const float rr = float(red) / r, gg = float(green) / g, bb = float(blue) / b;
    const float maximum = fmaxf(rr, fmaxf(gg, bb));
    const float minimum = fminf(rr, fminf(gg, bb));
    if (maximum <= 0) return NamedColor::TooDark;
    const float delta = maximum - minimum;
    const float saturation = delta / maximum;
    if (saturation < 0.18f) return brightness >= 0.65f ? NamedColor::White : NamedColor::Grey;
    if (saturation < 0.25f) return NamedColor::Uncertain;
    float hue;
    if (maximum == rr) hue = 60 * fmodf((gg - bb) / delta, 6);
    else if (maximum == gg) hue = 60 * ((bb - rr) / delta + 2);
    else hue = 60 * ((rr - gg) / delta + 4);
    if (hue < 0) hue += 360;
    if ((hue < 15 || hue >= 330) && saturation < 0.65f && brightness > 0.4f) return NamedColor::Pink;
    if (hue < 15 || hue >= 345) return NamedColor::Red;
    if (hue < 45) return brightness < 0.45f ? NamedColor::Brown : NamedColor::Orange;
    if (hue < 75) return NamedColor::Yellow;
    if (hue < 165) return NamedColor::Green;
    if (hue < 195) return NamedColor::Cyan;
    if (hue < 255) return NamedColor::Blue;
    if (hue < 285) return NamedColor::Purple;
    return NamedColor::Magenta;
  }
};

struct ColorStabilizer {
  NamedColor candidate = NamedColor::Uncertain, shown = NamedColor::Uncertain;
  uint8_t count = 0;
  void reset() { count = 0; candidate = shown = NamedColor::Uncertain; }
  void add(NamedColor value) {
    // Invalid measurements clear old labels immediately.
    if (value == NamedColor::Calibrate || value == NamedColor::TooDark || value == NamedColor::TooBright || value == NamedColor::Uncertain) {
      shown = candidate = value; count = 0; return;
    }
    if (value != candidate) { candidate = value; count = 1; shown = NamedColor::Uncertain; }
    else if (count < 3) ++count;
    if (count >= 3) shown = candidate;
  }
};
