#include "screen.h"

#include "defaults.h"
#include "looper.h"
#include "params.h"
#include "pins.h"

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

Adafruit_SSD1306 display(SCREEN_WIDTH, SCREEN_HEIGHT, &PERIPHERAL_WIRE, OLED_RESET);
bool screenReady = false;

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

// The param a control (or the volume knob) is driving.
int paramForControl(int control)
{
  return control == SCREEN_CONTROL_VOLUME ? VOLUME_KNOB_PARAM : controlParam[control];
}

// Value text for whatever param a control is driving.
void formatControl(char *buf, size_t len, int control)
{
  const int param = paramForControl(control);
  paramDefs[param].format(buf, len, paramValues[param]);
}

void renderControlScreen(const WaveReadout &wave)
{
  display.clearDisplay();
  display.setTextSize(1);
  display.setTextColor(SSD1306_WHITE);
  display.setCursor(0, 0);
  // "Wave: Supersaw + Square" is two characters too many for the line, so long pairs lose the spaces.
  const bool roomForSpaces = strlen(wave.primaryName) + strlen(wave.detuneName) <= 12;
  display.print("Wave: ");
  display.print(wave.primaryName);
  display.print(roomForSpaces ? " + " : "+");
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
  const ParamDef &def = paramDefs[paramForControl(control)];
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

// The layout: the sliders down the left, each param's name running up its slider, and the pots in
// their square on the right, two lines apiece, each centered in its quarter of a cross. A gap
// between the sliders and the pots sets the two sides apart. The cross's line across is the
// oscillators' shapes: the primary's on the left, the second's on the right.
constexpr int LAYOUT_SLIDER_PITCH = 9; // a line of text on its side, and a gap
constexpr int LAYOUT_POTS_LEFT = 3 * LAYOUT_SLIDER_PITCH + 11;
constexpr int LAYOUT_POTS_CENTER_X = LAYOUT_POTS_LEFT + (SCREEN_WIDTH - LAYOUT_POTS_LEFT) / 2;
constexpr int LAYOUT_ROW_HEIGHT = 31; // each row of pots, either side of a rule
constexpr int LAYOUT_LINE_HEIGHT = 10;
constexpr float LAYOUT_WAVE_CYCLES = 3.0f;  // each side
constexpr float LAYOUT_SINE_CYCLES = 2.0f;  // fewer, so the curve reads as one
constexpr int LAYOUT_WAVE_HALF_HEIGHT = 4; // clear of the names above and below
constexpr int LAYOUT_WAVE_GAP = 2;         // either side of the line down the middle

void drawWave(int centerX, int centerY, int width, int halfHeight, float cycles, short type);

// In the small font, without the gap after the last character.
int textWidth(int length)
{
  return length * 6 - 1;
}

// The pot's name, split at its newline, centered in its quarter.
void drawLayoutPot(int pot)
{
  const char *name = paramDefs[controlParam[4 + pot]].potName;
  const int left = (pot % 2) ? LAYOUT_POTS_CENTER_X + 1 : LAYOUT_POTS_LEFT;
  const int width = (pot % 2) ? SCREEN_WIDTH - left : LAYOUT_POTS_CENTER_X - left;
  const int top = (pot / 2) * (LAYOUT_ROW_HEIGHT + 2) + (LAYOUT_ROW_HEIGHT - LAYOUT_LINE_HEIGHT - 7) / 2;
  for (int line = 0; line < 2 && *name; ++line)
  {
    const char *end = strchr(name, '\n');
    const int length = end ? end - name : static_cast<int>(strlen(name));
    display.setCursor(left + (width - textWidth(length) + 1) / 2, top + line * LAYOUT_LINE_HEIGHT);
    display.write(reinterpret_cast<const uint8_t *>(name), length);
    name += end ? length + 1 : length;
  }
}

void renderLayout(const WaveReadout &wave)
{
  display.clearDisplay();
  display.setTextColor(SSD1306_WHITE);
  display.setTextSize(1);
  // The longest names on the right end near the screen's edge, which could wrap their last letter.
  display.setTextWrap(false);

  // Turned a quarter, so text runs up the screen, centered top to bottom.
  display.setRotation(3);
  for (int slider = 0; slider < 4; ++slider)
  {
    const char *name = paramDefs[controlParam[slider]].sliderName;
    display.setCursor((SCREEN_HEIGHT - textWidth(strlen(name))) / 2, slider * LAYOUT_SLIDER_PITCH);
    display.print(name);
  }
  display.setRotation(0);

  // Each shape runs from its edge of the pots to just short of the line down the middle.
  constexpr int WAVES_Y = LAYOUT_ROW_HEIGHT + 1;
  constexpr int LEFT_WIDTH = LAYOUT_POTS_CENTER_X - LAYOUT_WAVE_GAP - LAYOUT_POTS_LEFT;
  constexpr int RIGHT_START = LAYOUT_POTS_CENTER_X + 1 + LAYOUT_WAVE_GAP;
  constexpr int RIGHT_WIDTH = SCREEN_WIDTH - 1 - RIGHT_START;
  display.drawFastVLine(LAYOUT_POTS_CENTER_X, 0, SCREEN_HEIGHT, SSD1306_WHITE);
  auto cycles = [](short type) { return type == WAVEFORM_SINE ? LAYOUT_SINE_CYCLES : LAYOUT_WAVE_CYCLES; };
  drawWave(LAYOUT_POTS_LEFT + LEFT_WIDTH / 2, WAVES_Y, LEFT_WIDTH, LAYOUT_WAVE_HALF_HEIGHT, cycles(wave.primaryType),
           wave.primaryType);
  drawWave(RIGHT_START + RIGHT_WIDTH / 2, WAVES_Y, RIGHT_WIDTH, LAYOUT_WAVE_HALF_HEIGHT, cycles(wave.detuneType),
           wave.detuneType);
  for (int pot = 0; pot < 4; ++pot)
  {
    drawLayoutPot(pot);
  }

  display.setTextWrap(true);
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

// Big text, one line or two split at a newline, centered both ways in the box.
void printBoxed(const char *text, int left, int top, int width, int height)
{
  constexpr int LINE_HEIGHT = 16;
  const char *newline = strchr(text, '\n');
  const int lines = newline ? 2 : 1;
  int y = top + (height - (lines * LINE_HEIGHT - 2)) / 2;
  display.setTextSize(2);
  for (int line = 0; line < lines; ++line)
  {
    const int length = (line == 0 && newline) ? newline - text : static_cast<int>(strlen(text));
    display.setCursor(left + (width - (length * 12 - 2)) / 2, y);
    display.write(reinterpret_cast<const uint8_t *>(text), length);
    text += length + 1;
    y += LINE_HEIGHT;
  }
}

// The summary's tiny label sits in a rule between the top and bottom rows.
constexpr int SUMMARY_TOP_HEIGHT = 31;
constexpr int SUMMARY_LABEL_Y = 33;
constexpr int SUMMARY_BOTTOM_Y = 41;

// "---- LFO1 ----": the small text centered, with a rule either side.
void drawRuledLabel(const char *text, int y)
{
  const int width = static_cast<int>(strlen(text)) * 6 - 1;
  const int left = (SCREEN_WIDTH - width) / 2;
  display.setTextSize(1);
  display.setCursor(left, y);
  display.print(text);
  display.drawFastHLine(0, y + 3, left - 3, SSD1306_WHITE);
  display.drawFastHLine(left + width + 3, y + 3, SCREEN_WIDTH - (left + width + 3), SSD1306_WHITE);
}

// A scrolling list with the selected row inverted, a message, or a summary.
void renderMenu(const MenuReadout &menu)
{
  display.clearDisplay();
  display.setTextColor(SSD1306_WHITE);

  if (menu.summaryTop)
  {
    constexpr int HALF_WIDTH = SCREEN_WIDTH / 2;
    constexpr int BOTTOM_HEIGHT = SCREEN_HEIGHT - SUMMARY_BOTTOM_Y;
    display.setTextWrap(false);
    printBoxed(menu.summaryTop, 0, 0, SCREEN_WIDTH, SUMMARY_TOP_HEIGHT);
    drawRuledLabel(menu.summaryLabel, SUMMARY_LABEL_Y);
    display.drawFastVLine(HALF_WIDTH - 1, SUMMARY_BOTTOM_Y, BOTTOM_HEIGHT, SSD1306_WHITE);
    printBoxed(menu.summaryLeft, 0, SUMMARY_BOTTOM_Y, HALF_WIDTH - 1, BOTTOM_HEIGHT);
    printBoxed(menu.summaryRight, HALF_WIDTH, SUMMARY_BOTTOM_Y, HALF_WIDTH, BOTTOM_HEIGHT);
    display.setTextWrap(true);
    display.display();
    return;
  }

  if (menu.lines)
  {
    display.setTextSize(1);
    printCentered(menu.title, 0, 1);
    display.drawFastHLine(0, MENU_TITLE_HEIGHT - 2, SCREEN_WIDTH, SSD1306_WHITE);
    display.setTextWrap(false); // a line too long is cut off rather than running into the next
    for (int line = 0; line < menu.lineCount; ++line)
    {
      display.setCursor(0, MENU_TITLE_HEIGHT + 1 + line * 9);
      display.print(menu.lines[line]);
    }
    display.setTextWrap(true);
    display.display();
    return;
  }

  if (menu.items == nullptr)
  {
    if (menu.title)
    {
      printCentered(menu.title, 12, 2);
    }
    if (menu.line1)
    {
      printCentered(menu.line1, 36, menu.line1Size > 0 ? menu.line1Size : 1);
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

// A few cycles of a waveform shape, centered on (centerX, centerY), starting phase cycles in.
void drawTrace(int centerX, int centerY, int width, int halfHeight, float cycles, short type, float phase)
{
  const int left = centerX - width / 2;
  int prevY = 0;
  for (int i = 0; i <= width; ++i)
  {
    const float position = (static_cast<float>(i) / width) * cycles + phase;
    const float phase = position - floorf(position);
    const int y = centerY - static_cast<int>(roundf(waveShapeValue(type, phase) * halfHeight));
    if (i > 0)
    {
      display.drawLine(left + i - 1, prevY, left + i, y, SSD1306_WHITE);
    }
    prevY = y;
  }
}

// A few cycles of a waveform shape, centered on (centerX, centerY). Supersaw is the saw doubled:
// two of them, one a little above and ahead of the other, in the same height as one.
void drawWave(int centerX, int centerY, int width, int halfHeight, float cycles, short type)
{
  if (type == WAVE_SUPERSAW)
  {
    const int lift = max(1, halfHeight / 3);
    drawTrace(centerX, centerY + lift, width, halfHeight - lift, cycles, WAVEFORM_SAWTOOTH, 0.0f);
    drawTrace(centerX, centerY - lift, width, halfHeight - lift, cycles, WAVEFORM_SAWTOOTH, 0.15f);
    return;
  }
  drawTrace(centerX, centerY, width, halfHeight, cycles, type, 0.0f);
}

void drawEye(int centerX, short type)
{
  drawWave(centerX, EYE_CENTER_Y, EYE_WIDTH, EYE_HALF_HEIGHT, EYE_CYCLES, type);
}

// The loop icon, in the face's bottom right corner while a loop plays: an arrow round a square,
// its head chasing its tail. The head goes round once a bar, setting off up the left side from
// the bottom left corner on the downbeat.
constexpr int LOOP_ICON_SIDE = 10; // in pixels, corner to corner
constexpr int LOOP_ICON_LEFT = SCREEN_WIDTH - LOOP_ICON_SIDE - 3;
constexpr int LOOP_ICON_TOP = SCREEN_HEIGHT - LOOP_ICON_SIDE - 3;
constexpr int LOOP_ICON_GAP = 8; // between the head and the tail, along the square
constexpr int LOOP_ICON_HEAD = 2; // how far the arrowhead reaches ahead and to each side

// The point distance along the square's edge, clockwise from the bottom left corner, and the
// direction the arrow is heading there.
void loopIconPoint(int distance, int &x, int &y, int &dx, int &dy)
{
  constexpr int perimeter = 4 * LOOP_ICON_SIDE;
  distance = (distance % perimeter + perimeter) % perimeter;
  const int along = distance % LOOP_ICON_SIDE;
  switch (distance / LOOP_ICON_SIDE)
  {
  case 0: // up the left side
    x = LOOP_ICON_LEFT, y = LOOP_ICON_TOP + LOOP_ICON_SIDE - along, dx = 0, dy = -1;
    break;
  case 1: // along the top
    x = LOOP_ICON_LEFT + along, y = LOOP_ICON_TOP, dx = 1, dy = 0;
    break;
  case 2: // down the right side
    x = LOOP_ICON_LEFT + LOOP_ICON_SIDE, y = LOOP_ICON_TOP + along, dx = 0, dy = 1;
    break;
  default: // back along the bottom
    x = LOOP_ICON_LEFT + LOOP_ICON_SIDE - along, y = LOOP_ICON_TOP + LOOP_ICON_SIDE, dx = -1, dy = 0;
    break;
  }
}

void drawLoopIcon()
{
  constexpr int perimeter = 4 * LOOP_ICON_SIDE;
  const int head = static_cast<int>(clockBarFraction() * perimeter);

  // Cleared first, so the scope doesn't run through it.
  display.fillRect(LOOP_ICON_LEFT - LOOP_ICON_HEAD - 1, LOOP_ICON_TOP - LOOP_ICON_HEAD - 1,
                   LOOP_ICON_SIDE + 2 * LOOP_ICON_HEAD + 3, LOOP_ICON_SIDE + 2 * LOOP_ICON_HEAD + 3, SSD1306_BLACK);
  int x, y, dx, dy;
  for (int back = 0; back <= perimeter - LOOP_ICON_GAP; ++back)
  {
    loopIconPoint(head - back, x, y, dx, dy);
    display.drawPixel(x, y, SSD1306_WHITE);
  }
  loopIconPoint(head, x, y, dx, dy);
  display.fillTriangle(x + dx * LOOP_ICON_HEAD, y + dy * LOOP_ICON_HEAD, x - dy * LOOP_ICON_HEAD,
                       y + dx * LOOP_ICON_HEAD, x + dy * LOOP_ICON_HEAD, y - dx * LOOP_ICON_HEAD, SSD1306_WHITE);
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
  if (looperPlaying())
  {
    drawLoopIcon();
  }
  display.display();
}

// While set, the screen is temporary and returns to the face at timedUntilMs.
bool screenTimed = false;
uint32_t timedUntilMs = 0;
bool forceRedraw = false;

void setScreenMode(ScreenMode mode)
{
  screenTimed = false;
  overlayControl = SCREEN_CONTROL_NONE;
  if (mode == ScreenMode::Scope && screenMode != ScreenMode::Scope)
  {
    memset(scopeSamples, 0, sizeof(scopeSamples));
    scopeQueue.begin();
  }
  else if (mode != ScreenMode::Scope && screenMode == ScreenMode::Scope)
  {
    scopeQueue.end();
    scopeQueue.clear();
  }
  screenMode = mode;
}

void screenSetMode(ScreenMode mode)
{
  setScreenMode(mode);
  forceRedraw = true;
}

void screenShowFace()
{
  if (!screenTimed)
  {
    screenSetMode(ScreenMode::Scope);
  }
}

void screenShowLayoutFor(uint32_t ms)
{
  setScreenMode(ScreenMode::Layout);
  screenTimed = true;
  timedUntilMs = millis() + ms;
  forceRedraw = true;
}

// Startup: the oscillator shapes fly in from the corners, crash in the middle and explode. Runs
// on elapsed time, so it takes the same time however fast frames go out.
constexpr uint32_t INTRO_FLY_MS = 800;
constexpr uint32_t INTRO_FLASH_MS = 120;
constexpr uint32_t INTRO_EXPLODE_MS = 1000;
constexpr int INTRO_DEBRIS = 28;

// A lumpy ring around (centerX, centerY): the radius wobbles with angle, and the wobble turns a
// little as the ring grows, so successive rings don't sit exactly parallel.
void drawShockwave(int centerX, int centerY, float radius)
{
  constexpr int SEGMENTS = 40;
  const float turn = radius * 0.02f;
  int prevX = 0;
  int prevY = 0;
  for (int i = 0; i <= SEGMENTS; ++i)
  {
    const float angle = 2.0f * PI * i / SEGMENTS;
    const float r = radius * (1.0f + 0.14f * sinf(3.0f * angle + turn) + 0.07f * sinf(7.0f * angle - 2.0f * turn));
    const int x = centerX + static_cast<int>(cosf(angle) * r);
    const int y = centerY + static_cast<int>(sinf(angle) * r * 0.6f);
    if (i > 0)
    {
      display.drawLine(prevX, prevY, x, y, SSD1306_WHITE);
    }
    prevX = x;
    prevY = y;
  }
}

void playIntro()
{
  static const short shapes[] = {WAVEFORM_SQUARE, WAVEFORM_SAWTOOTH, WAVEFORM_TRIANGLE, WAVEFORM_SINE};
  constexpr int WAVE_WIDTH = 24;
  constexpr int WAVE_HALF_HEIGHT = 5;
  const int centerX = SCREEN_WIDTH / 2;
  const int centerY = SCREEN_HEIGHT / 2;
  const int startX[] = {WAVE_WIDTH / 2, SCREEN_WIDTH - WAVE_WIDTH / 2, WAVE_WIDTH / 2, SCREEN_WIDTH - WAVE_WIDTH / 2};
  const int startY[] = {WAVE_HALF_HEIGHT, WAVE_HALF_HEIGHT, SCREEN_HEIGHT - 1 - WAVE_HALF_HEIGHT,
                        SCREEN_HEIGHT - 1 - WAVE_HALF_HEIGHT};

  // Debris directions, speeds and lifetimes, from a fixed pseudo-random sequence so it looks the
  // same every time. Squashed vertically to suit the wide screen.
  float debrisX[INTRO_DEBRIS];
  float debrisY[INTRO_DEBRIS];
  float debrisSpeed[INTRO_DEBRIS];
  float debrisLife[INTRO_DEBRIS];
  uint32_t seed = 101;
  auto random01 = [&seed]()
  {
    seed = seed * 1664525u + 1013904223u;
    return (seed >> 8) / 16777216.0f;
  };
  for (int i = 0; i < INTRO_DEBRIS; ++i)
  {
    const float angle = 2.0f * PI * (i + 0.6f * random01()) / INTRO_DEBRIS;
    debrisX[i] = cosf(angle);
    debrisY[i] = sinf(angle) * 0.6f;
    debrisSpeed[i] = 0.5f + 0.5f * random01();
    debrisLife[i] = 0.55f + 0.45f * random01();
  }

  // Each frame's shockwave stays on screen, so the rings build up as it expands.
  constexpr int MAX_RINGS = 48;
  float ringRadii[MAX_RINGS];
  int ringCount = 0;

  const uint32_t start = millis();
  while (true)
  {
    const uint32_t t = millis() - start;
    display.clearDisplay();

    if (t < INTRO_FLY_MS)
    {
      // Speeding up as they close in.
      const float p = static_cast<float>(t) / INTRO_FLY_MS;
      const float travel = p * p;
      for (int i = 0; i < 4; ++i)
      {
        const int x = startX[i] + static_cast<int>((centerX - startX[i]) * travel);
        const int y = startY[i] + static_cast<int>((centerY - startY[i]) * travel);
        drawWave(x, y, WAVE_WIDTH, WAVE_HALF_HEIGHT, 2.0f, shapes[i]);
      }
    }
    else if (t < INTRO_FLY_MS + INTRO_FLASH_MS)
    {
      const float p = static_cast<float>(t - INTRO_FLY_MS) / INTRO_FLASH_MS;
      display.fillCircle(centerX, centerY, 4 + static_cast<int>(p * 18.0f), SSD1306_WHITE);
    }
    else if (t < INTRO_FLY_MS + INTRO_FLASH_MS + INTRO_EXPLODE_MS)
    {
      // Fast at first, then slowing: a shockwave that leaves its rings behind, and debris that
      // streaks, then dots, then winks out.
      const float p = static_cast<float>(t - INTRO_FLY_MS - INTRO_FLASH_MS) / INTRO_EXPLODE_MS;
      const float out = 1.0f - (1.0f - p) * (1.0f - p);
      const float radius = 6.0f + out * 110.0f;
      if (ringCount < MAX_RINGS && (ringCount == 0 || radius - ringRadii[ringCount - 1] >= 2.0f))
      {
        ringRadii[ringCount++] = radius;
      }
      for (int i = 0; i < ringCount; ++i)
      {
        drawShockwave(centerX, centerY, ringRadii[i]);
      }
      for (int i = 0; i < INTRO_DEBRIS; ++i)
      {
        if (p >= debrisLife[i])
        {
          continue;
        }
        const float distance = out * debrisSpeed[i] * 75.0f;
        const int x = centerX + static_cast<int>(debrisX[i] * distance);
        const int y = centerY + static_cast<int>(debrisY[i] * distance);
        if (p < 0.35f)
        {
          display.drawLine(x, y, x - static_cast<int>(debrisX[i] * 4.0f), y - static_cast<int>(debrisY[i] * 4.0f),
                           SSD1306_WHITE);
        }
        else
        {
          display.drawPixel(x, y, SSD1306_WHITE);
        }
      }
    }
    else
    {
      break;
    }

    display.display();
  }

  display.clearDisplay();
  display.display();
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
  playIntro();

  screenReady = true;
  if (screenMode == ScreenMode::Scope)
  {
    scopeQueue.begin();
  }
  return true;
}

void screenUpdate(int changedControl, int pickupHint, const WaveReadout &wave, const MenuReadout &menu)
{
  if (!screenReady)
  {
    return;
  }

  if (screenTimed && static_cast<int32_t>(millis() - timedUntilMs) >= 0)
  {
    setScreenMode(ScreenMode::Scope);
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

  bool redraw = wasInMenu || forceRedraw;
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

  // On the face or the layout, a moving pot, slider or the volume knob takes over the screen with
  // its value. Wave changes show up in the eyes, so they don't.
  if (changedControl != SCREEN_CONTROL_NONE && changedControl != SCREEN_CONTROL_WAVE)
  {
    overlayControl = changedControl;
    overlayChangedMs = millis();
    renderOverlay(overlayControl, pickupHint);
  }
  else if (overlayControl != SCREEN_CONTROL_NONE && millis() - overlayChangedMs >= OVERLAY_HOLD_MS)
  {
    overlayControl = SCREEN_CONTROL_NONE;
    redraw = true;
  }

  // The layout changes when a knob is assigned, through the menu, which redraws it after, and when
  // the encoder changes the oscillators' shapes.
  if (screenMode == ScreenMode::Layout)
  {
    if (overlayControl == SCREEN_CONTROL_NONE && (redraw || changedControl == SCREEN_CONTROL_WAVE))
    {
      renderLayout(wave);
    }
    return;
  }

  if (overlayControl == SCREEN_CONTROL_NONE && (redraw || millis() - lastScopeFrameMs >= SCOPE_FRAME_MS))
  {
    renderFace(wave);
    lastScopeFrameMs = millis();
  }
}
