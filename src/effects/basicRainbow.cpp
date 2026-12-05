#include "effects/basicRainbow.h"

#include <Arduino.h>
#include <FastLED.h>

#ifdef VIRTUAL_PANE
#include <ESP32-VirtualMatrixPanel-I2S-DMA.h>
extern VirtualMatrixPanel *matrix;
#else
#include <ESP32-HUB75-MatrixPanel-I2S-DMA.h>
extern MatrixPanel_I2S_DMA *dma_display;
#endif

extern uint16_t globalBrightnessScaleFixed;

namespace
{
#ifdef VIRTUAL_PANE
VirtualMatrixPanel *getRainbowDisplay()
{
  return matrix;
}
#else
MatrixPanel_I2S_DMA *getRainbowDisplay()
{
  return dma_display;
}
#endif

const uint16_t *getHueLutForBrightness(decltype(getRainbowDisplay()) display)
{
  static uint16_t hueTo565[256];
  static uint16_t cachedBrightnessScale = 0;

  if (cachedBrightnessScale != globalBrightnessScaleFixed)
  {
    const uint16_t scale = globalBrightnessScaleFixed;
    for (int i = 0; i < 256; ++i)
    {
      CRGB rgb;
      hsv2rgb_rainbow(CHSV(static_cast<uint8_t>(i), 255, 255), rgb);
      rgb.r = static_cast<uint8_t>((static_cast<uint16_t>(rgb.r) * scale + 128) >> 8);
      rgb.g = static_cast<uint8_t>((static_cast<uint16_t>(rgb.g) * scale + 128) >> 8);
      rgb.b = static_cast<uint8_t>((static_cast<uint16_t>(rgb.b) * scale + 128) >> 8);
      hueTo565[i] = display->color565(rgb.r, rgb.g, rgb.b);
    }
    cachedBrightnessScale = scale;
  }

  return hueTo565;
}
} // namespace

void patternRainbowGradient()
{
  auto *display = getRainbowDisplay();
  if (!display)
  {
    return;
  }

  const int displayWidth = display->width();
  const int displayHeight = display->height();
  if (displayWidth <= 0 || displayHeight <= 0)
  {
    return;
  }

  constexpr uint8_t kStartRed = 0x27;
  constexpr uint8_t kStartGreen = 0x27;
  constexpr uint8_t kStartBlue = 0xF5;
  constexpr uint8_t kEndRed = 0x05;
  constexpr uint8_t kEndGreen = 0xB9;
  constexpr uint8_t kEndBlue = 0xF7;
  constexpr uint32_t kScrollPeriodMs = 2800;

  const uint32_t now = millis();
  const int cycleLength = displayWidth > 1 ? 2 * (displayWidth - 1) : 1;
  const int phaseOffset = displayWidth > 1
                              ? static_cast<int>(((now / kScrollPeriodMs) % 2) * (displayWidth - 1) +
                                                 ((now % kScrollPeriodMs) * (displayWidth - 1)) / kScrollPeriodMs)
                              : 0;
  const uint16_t denominator = displayWidth > 1 ? static_cast<uint16_t>(displayWidth - 1) : 1;
  const uint16_t brightnessScale = globalBrightnessScaleFixed;

  const uint8_t startRed = static_cast<uint8_t>((static_cast<uint16_t>(kStartRed) * brightnessScale + 128) >> 8);
  const uint8_t startGreen = static_cast<uint8_t>((static_cast<uint16_t>(kStartGreen) * brightnessScale + 128) >> 8);
  const uint8_t startBlue = static_cast<uint8_t>((static_cast<uint16_t>(kStartBlue) * brightnessScale + 128) >> 8);
  const uint8_t endRed = static_cast<uint8_t>((static_cast<uint16_t>(kEndRed) * brightnessScale + 128) >> 8);
  const uint8_t endGreen = static_cast<uint8_t>((static_cast<uint16_t>(kEndGreen) * brightnessScale + 128) >> 8);
  const uint8_t endBlue = static_cast<uint8_t>((static_cast<uint16_t>(kEndBlue) * brightnessScale + 128) >> 8);

  // Interpolate by column so the two-color gradient scrolls without a per-pixel color map.
  for (int x = 0; x < displayWidth; ++x)
  {
    int gradientPosition = (x + phaseOffset) % cycleLength;
    if (gradientPosition >= displayWidth)
    {
      gradientPosition = cycleLength - gradientPosition;
    }

    const auto interpolate = [gradientPosition, denominator](uint8_t start, uint8_t end) {
      const int difference = static_cast<int>(end) - static_cast<int>(start);
      return static_cast<uint8_t>(static_cast<int>(start) + (difference * gradientPosition) / denominator);
    };

    const uint16_t color = display->color565(
        interpolate(startRed, endRed),
        interpolate(startGreen, endGreen),
        interpolate(startBlue, endBlue));
    display->drawFastVLine(x, 0, displayHeight, color);
  }
}

void patternRainbowLinearBand()
{
  auto *display = getRainbowDisplay();
  if (!display)
  {
    return;
  }

  const int displayWidth = display->width();
  const int displayHeight = display->height();
  if (displayWidth <= 0 || displayHeight <= 0)
  {
    return;
  }

  const uint16_t *hueTo565 = getHueLutForBrightness(display);

  constexpr uint8_t kRainbowCyclesAcross = 2;
  constexpr unsigned long kScrollPeriodMs = 2200UL;
  const uint8_t scrollOffset = static_cast<uint8_t>((millis() * 256UL) / kScrollPeriodMs);
  const uint16_t hueStep = static_cast<uint16_t>(
      ((256UL * kRainbowCyclesAcross) + static_cast<unsigned long>(displayWidth / 2)) / static_cast<unsigned long>(displayWidth));

  uint16_t hueAccumulator = scrollOffset;
  for (int x = 0; x < displayWidth; ++x)
  {
    const uint8_t hue = static_cast<uint8_t>(hueAccumulator);
    display->drawFastVLine(x, 0, displayHeight, hueTo565[hue]);
    hueAccumulator = static_cast<uint16_t>(hueAccumulator + hueStep);
  }
}
