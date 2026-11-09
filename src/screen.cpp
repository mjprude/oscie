#include "screen.h"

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

void printReadout(int x, int y, const char *label, float value, int decimals, const char *unit)
{
  display.setCursor(x, y);
  display.print(label);
  display.print(":");
  display.print(value, decimals);
  display.print(unit);
}

void renderControlScreen(const ControlReadouts &r, const WaveReadout &wave)
{
  display.clearDisplay();
  display.setTextSize(1);
  display.setTextColor(SSD1306_WHITE);
  display.setCursor(0, 0);
  display.print("Wave: ");
  display.print(wave.primaryName);
  display.print(" + ");
  display.print(wave.detuneName);

  // Left column: sliders (envelope + octave). Right column: pots (filter, reverb, LFO).
  constexpr int L = 0;
  constexpr int R = 64;
  printReadout(L, 12, "Atk", r.attackMs, 0, "ms");
  printReadout(L, 22, "Dec", r.decayMs, 0, "ms");
  printReadout(L, 32, "Sus", r.sustainLevel, 2, "");
  printReadout(L, 42, "Rel", r.releaseMs, 0, "ms");

  display.setCursor(L, 52);
  display.print("Oct:");
  if (r.octaveShift >= 0.0f)
  {
    display.print("+");
  }
  display.print(r.octaveShift, 2);

  printReadout(R, 12, "Cut", r.cutoffHz, 0, "Hz");
  printReadout(R, 22, "Res", r.resonance, 2, "");
  if (r.reverbMix > 0.0f)
  {
    printReadout(R, 32, "Rvb", r.reverbMix * 100.0f, 0, "%");
  }
  else
  {
    display.setCursor(R, 32);
    display.print("Rvb:off");
  }
  if (r.lfoHz > 0.0f)
  {
    printReadout(R, 42, "LFO", r.lfoHz, 2, "Hz");
  }
  else
  {
    display.setCursor(R, 42);
    display.print("LFO:off");
  }

  display.display();
}

void formatValue(char *buf, size_t len, float value, int decimals, const char *unit, bool showSign = false)
{
  char number[16];
  dtostrf(value, 0, decimals, number);
  snprintf(buf, len, "%s%s%s", (showSign && value >= 0.0f) ? "+" : "", number, unit);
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

void renderOverlay(int control, const ControlReadouts &r)
{
  static const char *const names[] = {
      "Attack", "Decay/Sus", "Release", "Octave",
      "Cutoff", "Resonance", "Reverb", "LFO Rate"};

  char value[24];
  char secondLine[24] = "";

  display.clearDisplay();
  display.setTextColor(SSD1306_WHITE);

  printCentered(names[control], 4, 2);
  switch (control)
  {
  case 0:
    formatValue(value, sizeof(value), r.attackMs, 0, "ms");
    break;
  case 1:
    formatValue(value, sizeof(value), r.decayMs, 0, "ms");
    formatValue(secondLine, sizeof(secondLine), r.sustainLevel, 2, "");
    break;
  case 2:
    formatValue(value, sizeof(value), r.releaseMs, 0, "ms");
    break;
  case 3:
    formatValue(value, sizeof(value), r.octaveShift, 2, "", true);
    break;
  case 4:
    formatValue(value, sizeof(value), r.cutoffHz, 0, "Hz");
    break;
  case 5:
    formatValue(value, sizeof(value), r.resonance, 2, "");
    break;
  case 6:
    if (r.reverbMix > 0.0f)
    {
      formatValue(value, sizeof(value), r.reverbMix * 100.0f, 0, "%");
    }
    else
    {
      snprintf(value, sizeof(value), "off");
    }
    break;
  case 7:
    if (r.lfoHz > 0.0f)
    {
      formatValue(value, sizeof(value), r.lfoHz, 2, "Hz");
    }
    else
    {
      snprintf(value, sizeof(value), "off");
    }
    break;
  }

  if (secondLine[0] != '\0')
  {
    printCentered(value, 26, 2);
    printCentered(secondLine, 46, 2);
  }
  else
  {
    printCentered(value, 32, 3);
  }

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

void toggleScreenMode()
{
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

void screenUpdate(bool toggleMode, int changedControl, const ControlReadouts &readouts, const WaveReadout &wave)
{
  if (!screenReady)
  {
    return;
  }

  if (toggleMode)
  {
    toggleScreenMode();
  }

  if (screenMode == ScreenMode::Controls)
  {
    if (toggleMode || changedControl != SCREEN_CONTROL_NONE)
    {
      renderControlScreen(readouts, wave);
    }
    return;
  }

  drainScopeQueue();

  // Wave changes show up in the eyes, so only the pots and sliders take over the screen.
  if (changedControl != SCREEN_CONTROL_NONE && changedControl != SCREEN_CONTROL_WAVE)
  {
    overlayControl = changedControl;
    overlayChangedMs = millis();
    renderOverlay(overlayControl, readouts);
  }
  else if (overlayControl != SCREEN_CONTROL_NONE && millis() - overlayChangedMs >= OVERLAY_HOLD_MS)
  {
    overlayControl = SCREEN_CONTROL_NONE;
  }

  if (overlayControl == SCREEN_CONTROL_NONE && (toggleMode || millis() - lastScopeFrameMs >= SCOPE_FRAME_MS))
  {
    renderFace(wave);
    lastScopeFrameMs = millis();
  }
}
