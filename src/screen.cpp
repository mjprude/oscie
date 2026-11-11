#include "screen.h"

#include "params.h"

#include <Audio.h>
#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>

#define SCREEN_WIDTH 128
#define SCREEN_HEIGHT 64
#define OLED_RESET -1
#define OLED_ADDR 0x3D

// Tapped from the final output in onboard_synth.cpp.
extern AudioRecordQueue scopeQueue;

Adafruit_SSD1306 display(SCREEN_WIDTH, SCREEN_HEIGHT, &Wire1, OLED_RESET);
bool screenReady = false;

enum class ScreenMode
{
  Controls,
  Scope,
};

ScreenMode screenMode = ScreenMode::Scope;

// Full-screen readout shown over the scope while a control is moving.
constexpr uint32_t OVERLAY_HOLD_MS = 1000;
int overlayControl = SCREEN_CONTROL_NONE;
uint32_t overlayChangedMs = 0;

// Scope draws every SCOPE_DECIMATE-th sample so a full screen spans ~11.6ms,
// enough for at least one cycle of the lowest notes.
constexpr int SCOPE_DECIMATE = 4;
constexpr int SCOPE_WINDOW = SCREEN_WIDTH * SCOPE_DECIMATE;
constexpr int SCOPE_BUFFER = SCOPE_WINDOW * 2;
constexpr float SCOPE_GAIN = 2.0f;
constexpr int SCOPE_CENTER_Y = 44; // below center, so the trace sits under the eyes like a mouth
constexpr int16_t SCOPE_TRIGGER_LEVEL = 500;
constexpr uint32_t SCOPE_FRAME_MS = 33;
int16_t scopeSamples[SCOPE_BUFFER] = {};
uint32_t lastScopeFrameMs = 0;

// Eyes: two cycles of each oscillator's shape.
constexpr int EYE_WIDTH = 32;
constexpr int EYE_HALF_HEIGHT = 7;
constexpr int EYE_CENTER_Y = 14;
constexpr int LEFT_EYE_CENTER_X = 32;
constexpr int RIGHT_EYE_CENTER_X = 96;
constexpr float EYE_CYCLES = 2.0f;

// Value text for whatever param a control is driving.
void formatControl(char *buf, size_t len, int control)
{
  const int param = controlParam[control];
  paramDefs[param].format(buf, len, paramValues[param]);
}

void renderControlScreen(const WaveReadout &wave)
{
  display.clearDisplay();
  display.setTextSize(1);
  display.setTextColor(SSD1306_WHITE);
  display.setCursor(0, 0);
  display.print("Wave: ");
  display.print(wave.primaryName);
  display.print(" + ");
  display.print(wave.detuneName);

  // Left column: sliders. Right column: pots.
  char value[16];
  for (int control = 0; control < NUM_CONTROLS; ++control)
  {
    const int column = control / 4;
    const int row = control % 4;
    formatControl(value, sizeof(value), control);
    display.setCursor(column * 64, 12 + row * 10);
    display.print(paramDefs[controlParam[control]].label);
    display.print(":");
    display.print(value);
  }

  display.display();
}

void printCentered(const char *text, int y, uint8_t size)
{
  int16_t x1, y1;
  uint16_t w, h;
  display.setTextSize(size);
  display.getTextBounds(text, 0, y, &x1, &y1, &w, &h);
  display.setCursor(w < SCREEN_WIDTH ? (SCREEN_WIDTH - w) / 2 : 0, y);
  display.print(text);
}

// Arrow pointing up (direction 1) or down (-1), centered on (x, y).
void drawArrow(int x, int y, int direction)
{
  const int tip = y - direction * 8;
  const int base = y + direction * 8;
  display.fillTriangle(x - 8, base, x + 8, base, x, tip, SSD1306_WHITE);
}

// The param's section, name and value. While the knob hasn't picked up the value yet, arrows on
// either side of the value show which way to move it.
void renderOverlay(int control, int pickupHint)
{
  const ParamDef &def = paramDefs[controlParam[control]];
  char value[16];
  formatControl(value, sizeof(value), control);

  display.clearDisplay();
  display.setTextColor(SSD1306_WHITE);
  printCentered(sectionNames[def.section], 0, 1);
  printCentered(def.name, 11, 2);
  if (pickupHint == 0)
  {
    printCentered(value, 35, 3);
  }
  else
  {
    printCentered(value, 38, 2);
    drawArrow(14, 45, pickupHint);
    drawArrow(SCREEN_WIDTH - 14, 45, pickupHint);
  }
  display.display();
}

// Rows are just taller than the size-2 text; headings use the small font and take less. The
// selected row stays centered, which leaves a few pixels at the top and bottom to show the edges
// of the rows beyond, as a hint that the list goes on.
constexpr int MENU_ROW_HEIGHT = 18;
constexpr int MENU_HEADING_HEIGHT = 11;
constexpr int MENU_TITLE_HEIGHT = 11; // small text with a rule under it

int menuRowHeight(const MenuReadout &menu, int item)
{
  return (menu.headings && menu.headings[item]) ? MENU_HEADING_HEIGHT : MENU_ROW_HEIGHT;
}

// A scrolling list with the selected row inverted, or a message.
void renderMenu(const MenuReadout &menu)
{
  display.clearDisplay();
  display.setTextColor(SSD1306_WHITE);

  if (menu.items == nullptr)
  {
    if (menu.title)
    {
      printCentered(menu.title, 12, 2);
    }
    if (menu.line1)
    {
      printCentered(menu.line1, 36, 1);
    }
    if (menu.line2)
    {
      printCentered(menu.line2, 48, 1);
    }
    display.display();
    return;
  }

  // Position the rows so the selected one is centered, then draw any that reach the screen;
  // the display clips the ones that only partly fit.
  int selectedTop = 0;
  for (int item = 0; item < menu.selected; ++item)
  {
    selectedTop += menuRowHeight(menu, item);
  }
  const int listTop = menu.title ? MENU_TITLE_HEIGHT : 0;
  int y = listTop + (SCREEN_HEIGHT - listTop - MENU_ROW_HEIGHT) / 2 - selectedTop;

  for (int item = 0; item < menu.itemCount && y < SCREEN_HEIGHT; ++item)
  {
    const int height = menuRowHeight(menu, item);
    if (y + height <= 0)
    {
      y += height;
      continue;
    }

    const char *text = menu.items[item];
    if (height == MENU_HEADING_HEIGHT)
    {
      // "--- Filter ---": small text centered in the row, with a line either side.
      const int width = static_cast<int>(strlen(text)) * 6;
      const int left = (SCREEN_WIDTH - width) / 2;
      const int lineY = y + 5;
      display.setTextSize(1);
      display.setTextColor(SSD1306_WHITE);
      display.setCursor(left, y + 2);
      display.print(text);
      display.drawFastHLine(0, lineY, left - 4, SSD1306_WHITE);
      display.drawFastHLine(left + width + 3, lineY, SCREEN_WIDTH - (left + width + 3), SSD1306_WHITE);
    }
    else
    {
      if (item == menu.selected)
      {
        display.fillRect(0, y, SCREEN_WIDTH, height, SSD1306_WHITE);
        display.setTextColor(SSD1306_BLACK);
      }
      else
      {
        display.setTextColor(SSD1306_WHITE);
      }
      display.setTextSize(2);
      display.setCursor(4, y + 1);
      display.print(text);
    }
    y += height;
  }

  // Drawn last, over any row that scrolled up behind it.
  if (menu.title)
  {
    display.fillRect(0, 0, SCREEN_WIDTH, MENU_TITLE_HEIGHT, SSD1306_BLACK);
    display.setTextColor(SSD1306_WHITE);
    printCentered(menu.title, 0, 1);
    display.drawFastHLine(0, MENU_TITLE_HEIGHT - 2, SCREEN_WIDTH, SSD1306_WHITE);
  }

  display.setTextColor(SSD1306_WHITE);
  display.display();
}

// Must run every loop while the queue is recording, or it runs out of audio memory.
void drainScopeQueue()
{
  while (scopeQueue.available() > 0)
  {
    memmove(scopeSamples, scopeSamples + AUDIO_BLOCK_SAMPLES,
            (SCOPE_BUFFER - AUDIO_BLOCK_SAMPLES) * sizeof(int16_t));
    memcpy(scopeSamples + SCOPE_BUFFER - AUDIO_BLOCK_SAMPLES, scopeQueue.readBuffer(),
           AUDIO_BLOCK_SAMPLES * sizeof(int16_t));
    scopeQueue.freeBuffer();
  }
}

// One cycle of a waveform shape, phase 0-1 -> -1..1.
float waveShapeValue(short type, float phase)
{
  switch (type)
  {
  case WAVEFORM_SINE:
    return sinf(phase * 2.0f * PI);
  case WAVEFORM_SAWTOOTH:
    return phase * 2.0f - 1.0f;
  case WAVEFORM_TRIANGLE:
    if (phase < 0.25f)
      return phase * 4.0f;
    if (phase < 0.75f)
      return 2.0f - phase * 4.0f;
    return phase * 4.0f - 4.0f;
  case WAVEFORM_SQUARE:
  default:
    return phase < 0.5f ? 1.0f : -1.0f;
  }
}

void drawEye(int centerX, short type)
{
  const int left = centerX - EYE_WIDTH / 2;
  int prevY = 0;
  for (int i = 0; i <= EYE_WIDTH; ++i)
  {
    const float cycles = (static_cast<float>(i) / EYE_WIDTH) * EYE_CYCLES;
    const float phase = cycles - floorf(cycles);
    const int y = EYE_CENTER_Y - static_cast<int>(roundf(waveShapeValue(type, phase) * EYE_HALF_HEIGHT));
    if (i > 0)
    {
      display.drawLine(left + i - 1, prevY, left + i, y, SSD1306_WHITE);
    }
    prevY = y;
  }
}

void renderFace(const WaveReadout &wave)
{
  // Start on a rising zero crossing (after dipping below the trigger level) so the trace holds still.
  int start = SCOPE_BUFFER - SCOPE_WINDOW;
  bool armed = false;
  for (int i = 0; i < SCOPE_BUFFER - SCOPE_WINDOW; ++i)
  {
    if (scopeSamples[i] < -SCOPE_TRIGGER_LEVEL)
    {
      armed = true;
    }
    else if (armed && scopeSamples[i] >= 0)
    {
      start = i;
      break;
    }
  }

  display.clearDisplay();

  drawEye(LEFT_EYE_CENTER_X, wave.primaryType);
  drawEye(RIGHT_EYE_CENTER_X, wave.detuneType);

  int prevY = 0;
  for (int x = 0; x < SCREEN_WIDTH; ++x)
  {
    const float sample = scopeSamples[start + x * SCOPE_DECIMATE] * SCOPE_GAIN / 32768.0f;
    const int y = constrain(static_cast<int>(SCOPE_CENTER_Y - sample * (SCREEN_HEIGHT / 2)), 0, SCREEN_HEIGHT - 1);
    if (x == 0)
    {
      display.drawPixel(x, y, SSD1306_WHITE);
    }
    else
    {
      display.drawLine(x - 1, prevY, x, y, SSD1306_WHITE);
    }
    prevY = y;
  }
  display.display();
}

// While set, the controls list is temporary and returns to the face at controlsUntilMs.
bool controlsTimed = false;
uint32_t controlsUntilMs = 0;
bool forceRedraw = false;

void toggleScreenMode()
{
  controlsTimed = false;
  overlayControl = SCREEN_CONTROL_NONE;
  if (screenMode == ScreenMode::Controls)
  {
    screenMode = ScreenMode::Scope;
    memset(scopeSamples, 0, sizeof(scopeSamples));
    scopeQueue.begin();
  }
  else
  {
    screenMode = ScreenMode::Controls;
    scopeQueue.end();
    scopeQueue.clear();
  }
}

void screenShowControlsFor(uint32_t ms)
{
  if (screenMode != ScreenMode::Controls)
  {
    toggleScreenMode();
  }
  controlsTimed = true;
  controlsUntilMs = millis() + ms;
  forceRedraw = true;
}

bool screenBegin()
{
  if (!display.begin(SSD1306_SWITCHCAPVCC, OLED_ADDR, false, false))
  {
    Serial.print("OLED init failed at 0x");
    Serial.println(OLED_ADDR, HEX);
    return false;
  }

  Serial.println("OLED initialized");
  display.clearDisplay();
  display.setTextSize(1);
  display.setTextColor(SSD1306_WHITE);
  display.setCursor(0, 0);
  display.println("Synth-101");
  display.println("OLED OK");
  display.display();

  delay(250);
  display.clearDisplay();
  display.fillScreen(SSD1306_WHITE);
  display.display();
  delay(250);
  display.clearDisplay();
  display.fillRect(16, 16, 96, 32, SSD1306_WHITE);
  display.display();
  delay(250);
  display.clearDisplay();
  display.setTextSize(2);
  display.setTextColor(SSD1306_WHITE);
  display.setCursor(18, 20);
  display.println("OK");
  display.display();

  screenReady = true;
  if (screenMode == ScreenMode::Scope)
  {
    scopeQueue.begin();
  }
  return true;
}

void screenUpdate(bool toggleMode, int changedControl, int pickupHint, const WaveReadout &wave,
                  const MenuReadout &menu)
{
  if (!screenReady)
  {
    return;
  }

  if (toggleMode)
  {
    toggleScreenMode();
  }
  else if (controlsTimed && static_cast<int32_t>(millis() - controlsUntilMs) >= 0)
  {
    toggleScreenMode();
    forceRedraw = true;
  }

  if (screenMode == ScreenMode::Scope)
  {
    drainScopeQueue();
  }

  // Redraw the menu only when it changes; a full frame takes a while over I2C.
  static bool wasInMenu = false;
  static uint32_t lastMenuRevision = 0;
  if (menu.active)
  {
    if (!wasInMenu || menu.revision != lastMenuRevision)
    {
      renderMenu(menu);
    }
    wasInMenu = true;
    lastMenuRevision = menu.revision;
    overlayControl = SCREEN_CONTROL_NONE;
    return;
  }

  const bool redraw = toggleMode || wasInMenu || forceRedraw;
  wasInMenu = false;
  forceRedraw = false;

  if (screenMode == ScreenMode::Controls)
  {
    if (redraw || changedControl != SCREEN_CONTROL_NONE)
    {
      renderControlScreen(wave);
    }
    return;
  }

  // Wave changes show up in the eyes, so only the pots and sliders take over the screen.
  if (changedControl != SCREEN_CONTROL_NONE && changedControl != SCREEN_CONTROL_WAVE)
  {
    overlayControl = changedControl;
    overlayChangedMs = millis();
    renderOverlay(overlayControl, pickupHint);
  }
  else if (overlayControl != SCREEN_CONTROL_NONE && millis() - overlayChangedMs >= OVERLAY_HOLD_MS)
  {
    overlayControl = SCREEN_CONTROL_NONE;
  }

  if (overlayControl == SCREEN_CONTROL_NONE && (redraw || millis() - lastScopeFrameMs >= SCOPE_FRAME_MS))
  {
    renderFace(wave);
    lastScopeFrameMs = millis();
  }
}
