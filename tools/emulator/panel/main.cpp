// The emulator's front panel: a window with the OLED, the encoder, the four pots and four
// sliders, and the fifteen keys, played with the mouse, the computer keyboard or MIDI. The
// firmware runs unchanged on its own thread (host::runFirmware), the audio graph on the audio
// thread, and this thread draws the panel and feeds it input.
#include <CoreMIDI/CoreMIDI.h>
#include <SDL.h>

#include <algorithm>
#include <atomic>
#include <cmath>
#include <cstdio>
#include <cctype>
#include <cstdlib>
#include <string>
#include <sys/stat.h>
#include <thread>
#include <vector>

#include "host.h"

#include "glcdfont.c" // Adafruit GFX's 5x7 font, for the panel's labels

namespace
{
constexpr int WIDTH = 1000;
constexpr int HEIGHT = 720;

// --- Colors ---

struct Color
{
  uint8_t r, g, b;
};
constexpr Color CASE_GREY = {118, 124, 130};
constexpr Color CASE_EDGE = {70, 74, 78};
constexpr Color PCB_GREEN = {40, 116, 64};
constexpr Color SILK = {232, 240, 233};
constexpr Color SILK_DIM = {168, 206, 178};
constexpr Color METAL = {168, 172, 176};
constexpr Color SLOT = {22, 22, 22};
constexpr Color KNOB_BLACK = {22, 22, 24};
constexpr Color KNOB_WHITE = {238, 238, 234};
constexpr Color CAP_BLACK = {18, 19, 22};
constexpr Color CAP_BLACK_TOP = {36, 37, 41};
constexpr Color CAP_CLEAR = {196, 204, 207};
constexpr Color CAP_CLEAR_TOP = {222, 228, 230};
constexpr Color STEM_RED = {218, 72, 66};
constexpr Color MODULE_BLUE = {32, 62, 140};
constexpr Color ENCODER_BLUE = {70, 122, 232};
constexpr Color ENCODER_SHADE = {44, 86, 186};
constexpr Color ENCODER_TOP = {96, 146, 244};
constexpr Color OLED_GLASS = {4, 6, 10};
constexpr Color OLED_ON = {175, 222, 255};
constexpr Color ACCENT = {90, 170, 255};
constexpr Color CLIP = {240, 70, 60};

SDL_Renderer *renderer = nullptr;

void setColor(Color c, uint8_t a = 255)
{
  SDL_SetRenderDrawColor(renderer, c.r, c.g, c.b, a);
}

void fillRect(int x, int y, int w, int h, Color c)
{
  setColor(c);
  SDL_Rect r = {x, y, w, h};
  SDL_RenderFillRect(renderer, &r);
}

void outlineRect(int x, int y, int w, int h, Color c)
{
  setColor(c);
  SDL_Rect r = {x, y, w, h};
  SDL_RenderDrawRect(renderer, &r);
}

void fillCircle(int cx, int cy, int radius, Color c, uint8_t alpha = 255)
{
  setColor(c, alpha);
  for (int dy = -radius; dy <= radius; dy++)
  {
    const int dx = static_cast<int>(sqrtf(static_cast<float>(radius * radius - dy * dy)));
    SDL_RenderDrawLine(renderer, cx - dx, cy + dy, cx + dx, cy + dy);
  }
}

void thickLine(float x0, float y0, float x1, float y1, float width, Color c)
{
  setColor(c);
  const float len = hypotf(x1 - x0, y1 - y0);
  const float nx = -(y1 - y0) / len, ny = (x1 - x0) / len;
  for (float o = -width / 2; o <= width / 2; o += 0.5f)
  {
    SDL_RenderDrawLineF(renderer, x0 + nx * o, y0 + ny * o, x1 + nx * o, y1 + ny * o);
  }
}

int textWidth(const std::string &s, int scale)
{
  return s.empty() ? 0 : static_cast<int>(s.size()) * 6 * scale - scale;
}

void drawText(int x, int y, const std::string &s, int scale, Color c, bool centered = false)
{
  if (centered)
  {
    x -= textWidth(s, scale) / 2;
  }
  setColor(c);
  for (unsigned char ch : s)
  {
    for (int col = 0; col < 5; col++)
    {
      const uint8_t bits = font[ch * 5 + col];
      for (int row = 0; row < 8; row++)
      {
        if (bits & (1 << row))
        {
          SDL_Rect r = {x + col * scale, y + row * scale, scale, scale};
          SDL_RenderFillRect(renderer, &r);
        }
      }
    }
    x += 6 * scale;
  }
}

// Text with \n line breaks, centered on x.
void drawLines(int x, int y, const std::string &s, int scale, Color c)
{
  size_t start = 0;
  while (start <= s.size())
  {
    size_t end = s.find('\n', start);
    if (end == std::string::npos)
    {
      end = s.size();
    }
    drawText(x, y, s.substr(start, end - start), scale, c, true);
    y += 10 * scale;
    start = end + 1;
  }
}

// --- Layout ---
//
// Placed as on the real panel. Controls are numbered as the firmware does: S1-S4 are 0-3, P1-P4
// are 4-7.

constexpr SDL_Rect CASE = {10, 10, WIDTH - 20, HEIGHT - 20};
constexpr SDL_Rect PCB = {32, 32, WIDTH - 64, HEIGHT - 64};
constexpr int INFO_X = 60, INFO_Y = 54;
constexpr int TEENSY_X = 458, TEENSY_Y = 46, TEENSY_W = 58, TEENSY_H = 212;
constexpr int OLED_X = 576, OLED_Y = 70, OLED_SCALE = 2;
constexpr int ENCODER_X = 894, ENCODER_Y = 124, ENCODER_R = 36;
constexpr int POT_R = 30;
const SDL_Point potCenters[4] = {{766, 312}, {882, 312}, {766, 446}, {882, 446}}; // P1-P4
constexpr int SLIDER_TOP = 268, SLIDER_HEIGHT = 186;
const int sliderX[4] = {112, 198, 284, 370}; // S1-S4
// The keys: clear ones along the bottom, black ones in a row above, between them.
constexpr int WHITE_Y = 604, BLACK_Y = 520, KEY_SIZE = 66, KEY_PITCH = 90, FIRST_KEY_X = 140;

constexpr bool isBlack[host::NUM_KEYS] = {false, true, false, true, false, false, true, false,
                                          true, false, true, false, false, true, false};
constexpr const char *computerKeys = "AWSEDFTGYHUJKOL"; // one per key, lowest first

SDL_Rect keyRect(int key)
{
  int whitesBefore = 0;
  for (int k = 0; k < key; k++)
  {
    whitesBefore += isBlack[k] ? 0 : 1;
  }
  const int cx = FIRST_KEY_X + whitesBefore * KEY_PITCH - (isBlack[key] ? KEY_PITCH / 2 : 0);
  return {cx - KEY_SIZE / 2, isBlack[key] ? BLACK_Y : WHITE_Y, KEY_SIZE, KEY_SIZE};
}

int keyAt(int x, int y)
{
  for (int k = 0; k < host::NUM_KEYS; k++)
  {
    const SDL_Rect r = keyRect(k);
    if (x >= r.x && x < r.x + r.w && y >= r.y && y < r.y + r.h)
    {
      return k;
    }
  }
  return -1;
}

int controlAt(int x, int y)
{
  for (int i = 0; i < 4; i++)
  {
    if (hypotf(x - potCenters[i].x, y - potCenters[i].y) <= POT_R + 4)
    {
      return 4 + i;
    }
    if (abs(x - sliderX[i]) <= 26 && y >= SLIDER_TOP - 20 && y <= SLIDER_TOP + SLIDER_HEIGHT + 20)
    {
      return i;
    }
  }
  return -1;
}

bool onEncoder(int x, int y)
{
  return hypotf(x - ENCODER_X, y - ENCODER_Y) <= ENCODER_R + 6;
}

bool onScreen(int x, int y)
{
  return x >= OLED_X && x < OLED_X + host::SCREEN_WIDTH * OLED_SCALE && y >= OLED_Y &&
         y < OLED_Y + host::SCREEN_HEIGHT * OLED_SCALE;
}


// --- MIDI ---

MIDIClientRef midiClient = 0;
MIDIPortRef midiInPort = 0;
MIDIEndpointRef midiOutSource = 0;
SInt32 midiOutId = 0;
std::vector<SInt32> connectedSources;
std::vector<std::string> sourceNames;

void midiRead(const MIDIPacketList *list, void *, void *)
{
  const MIDIPacket *packet = &list->packet[0];
  for (UInt32 p = 0; p < list->numPackets; p++)
  {
    // Each packet holds whole messages; system ones (sysex, clock) are skipped.
    int i = 0;
    while (i < packet->length)
    {
      const uint8_t status = packet->data[i];
      if (status < 0x80 || status >= 0xF0)
      {
        i++;
        continue;
      }
      const int type = status & 0xF0;
      const int length = (type == 0xC0 || type == 0xD0) ? 2 : 3;
      if (i + length <= packet->length)
      {
        host::midiIn(&packet->data[i], length);
      }
      i += length;
    }
    packet = MIDIPacketNext(packet);
  }
}

void midiSend(const uint8_t *message, int length)
{
  Byte buffer[128];
  MIDIPacketList *list = reinterpret_cast<MIDIPacketList *>(buffer);
  MIDIPacket *packet = MIDIPacketListInit(list);
  MIDIPacketListAdd(list, sizeof(buffer), packet, 0, length, message);
  MIDIReceived(midiOutSource, list);
}

std::string endpointName(MIDIEndpointRef endpoint)
{
  CFStringRef name = nullptr;
  if (MIDIObjectGetStringProperty(endpoint, kMIDIPropertyDisplayName, &name) != noErr || !name)
  {
    return "?";
  }
  char buf[128];
  CFStringGetCString(name, buf, sizeof(buf), kCFStringEncodingUTF8);
  CFRelease(name);
  return buf;
}

// Listens to every MIDI source but our own, picking up any plugged in since the last call.
void connectMidiSources()
{
  sourceNames.clear();
  for (ItemCount i = 0; i < MIDIGetNumberOfSources(); i++)
  {
    const MIDIEndpointRef source = MIDIGetSource(i);
    SInt32 id = 0;
    MIDIObjectGetIntegerProperty(source, kMIDIPropertyUniqueID, &id);
    // Not our own port, nor another emulator's, so two never feed each other.
    if (id == midiOutId || endpointName(source) == "oscie emulator" || endpointName(source) == "synth-101 emulator")
    {
      continue;
    }
    if (std::find(connectedSources.begin(), connectedSources.end(), id) == connectedSources.end())
    {
      MIDIPortConnectSource(midiInPort, source, nullptr);
      connectedSources.push_back(id);
    }
    sourceNames.push_back(endpointName(source));
  }
}

void midiBegin()
{
  if (MIDIClientCreate(CFSTR("oscie emulator"), nullptr, nullptr, &midiClient) != noErr)
  {
    fprintf(stderr, "No CoreMIDI; MIDI is off\n");
    return;
  }
  MIDIInputPortCreate(midiClient, CFSTR("in"), midiRead, nullptr, &midiInPort);
  MIDISourceCreate(midiClient, CFSTR("oscie emulator"), &midiOutSource);
  MIDIObjectGetIntegerProperty(midiOutSource, kMIDIPropertyUniqueID, &midiOutId);
  host::setMidiOut(midiSend);
  connectMidiSources();
}

// --- Recording ---

// A 32-bit float stereo WAV of everything played, written from the audio thread.
FILE *recording = nullptr;
uint32_t recordedFrames = 0;

void writeWavHeader(FILE *f, uint32_t frames)
{
  const uint32_t dataBytes = frames * 2 * sizeof(float);
  const uint32_t byteRate = host::SAMPLE_RATE * 2 * sizeof(float);
  const uint32_t riffBytes = 36 + dataBytes, fmtBytes = 16, rate = host::SAMPLE_RATE;
  const uint16_t format = 3, channels = 2, blockAlign = 2 * sizeof(float), bits = 32;
  fseek(f, 0, SEEK_SET);
  fwrite("RIFF", 1, 4, f);
  fwrite(&riffBytes, 4, 1, f);
  fwrite("WAVEfmt ", 1, 8, f);
  fwrite(&fmtBytes, 4, 1, f);
  fwrite(&format, 2, 1, f);
  fwrite(&channels, 2, 1, f);
  fwrite(&rate, 4, 1, f);
  fwrite(&byteRate, 4, 1, f);
  fwrite(&blockAlign, 2, 1, f);
  fwrite(&bits, 2, 1, f);
  fwrite("data", 1, 4, f);
  fwrite(&dataBytes, 4, 1, f);
}

// --- Saved panel ---

std::string dataDir()
{
  const char *home = getenv("HOME");
  return std::string(home ? home : ".") + "/.oscie-emulator";
}

// The knobs stay where they were left, as real ones would.
void loadKnobs()
{
  FILE *f = fopen((dataDir() + "/knobs.txt").c_str(), "r");
  for (int i = 0; i < host::NUM_CONTROLS; i++)
  {
    float value = 0.5f;
    if (f && fscanf(f, "%f", &value) != 1)
    {
      value = 0.5f;
    }
    host::setControl(i, value);
  }
  if (f)
  {
    fclose(f);
  }
}

void saveKnobs()
{
  if (FILE *f = fopen((dataDir() + "/knobs.txt").c_str(), "w"))
  {
    for (int i = 0; i < host::NUM_CONTROLS; i++)
    {
      fprintf(f, "%.4f\n", host::control(i));
    }
    fclose(f);
  }
}

// --- Drawing ---
//
// The panel as built: a green PCB in a grey case, the sliders on the left, the Teensy and its
// audio shield in the middle, the OLED module and the encoder board along the top right, the pots
// below them, and the keys in two rows along the bottom.

void drawBoard()
{
  fillRect(0, 0, WIDTH, HEIGHT, {22, 23, 25});
  fillRect(CASE.x, CASE.y, CASE.w, CASE.h, CASE_GREY);
  outlineRect(CASE.x, CASE.y, CASE.w, CASE.h, CASE_EDGE);
  fillRect(PCB.x, PCB.y, PCB.w, PCB.h, PCB_GREEN);
  for (const SDL_Point screw : {SDL_Point{CASE.x + 12, CASE.y + 12}, SDL_Point{CASE.x + CASE.w - 12, CASE.y + 12},
                                SDL_Point{CASE.x + 12, CASE.y + CASE.h - 12},
                                SDL_Point{CASE.x + CASE.w - 12, CASE.y + CASE.h - 12}})
  {
    fillCircle(screw.x, screw.y, 6, METAL);
    thickLine(screw.x - 4, screw.y, screw.x + 4, screw.y, 1.5f, CASE_EDGE);
    thickLine(screw.x, screw.y - 4, screw.x, screw.y + 4, 1.5f, CASE_EDGE);
  }
}

// The Teensy 4.1's pins, top to bottom down each side, as the board's silkscreen labels them.
// Negative entries are power: GND, 3.3V, VIN.
constexpr int PIN_GND = -1, PIN_3V3 = -2, PIN_VIN = -3;
constexpr int HEADER_PINS = 24;
constexpr int leftHeader[HEADER_PINS] = {PIN_GND, 0,  1,  2,  3,  4,  5,  6,  7,  8,  9,  10,
                                         11,      12, PIN_3V3, 24, 25, 26, 27, 28, 29, 30, 31, 32};
constexpr int rightHeader[HEADER_PINS] = {PIN_VIN, PIN_GND, PIN_3V3, 23, 22, 21, 20, 19, 18, 17, 16, 15,
                                          14,      13,      PIN_GND, 41, 40, 39, 38, 37, 36, 35, 34, 33};

float headerY(int i)
{
  return TEENSY_Y + 8 + i * (TEENSY_H - 16) / static_cast<float>(HEADER_PINS - 1);
}

// The board's breakout pads, a column each side of the Teensy, where the wires are soldered.
constexpr float LEFT_PADS_X = TEENSY_X - 24, RIGHT_PADS_X = TEENSY_X + TEENSY_W + 24;

// Where a pin's pad sits, and whether it's on the left. The first match, so GND is the top one.
SDL_FPoint pinPoint(int pin, bool &left)
{
  for (int i = 0; i < HEADER_PINS; i++)
  {
    if (leftHeader[i] == pin || rightHeader[i] == pin)
    {
      left = leftHeader[i] == pin;
      return {left ? LEFT_PADS_X : RIGHT_PADS_X, headerY(i)};
    }
  }
  left = true;
  return {static_cast<float>(TEENSY_X), static_cast<float>(TEENSY_Y)};
}

void drawTeensy()
{
  // The audio shield, wider, under the Teensy's top half.
  fillRect(TEENSY_X - 14, TEENSY_Y + 8, TEENSY_W + 28, 118, {36, 128, 70});
  outlineRect(TEENSY_X - 14, TEENSY_Y + 8, TEENSY_W + 28, 118, {24, 92, 50});
  fillRect(TEENSY_X, TEENSY_Y, TEENSY_W, TEENSY_H, {28, 96, 56});
  outlineRect(TEENSY_X, TEENSY_Y, TEENSY_W, TEENSY_H, {18, 64, 36});
  for (int i = 0; i < HEADER_PINS; i++) // the header pins down each side
  {
    fillCircle(TEENSY_X + 5, static_cast<int>(headerY(i)), 2, {196, 170, 90});
    fillCircle(TEENSY_X + TEENSY_W - 6, static_cast<int>(headerY(i)), 2, {196, 170, 90});
  }
  fillRect(TEENSY_X + TEENSY_W / 2 - 10, TEENSY_Y - 8, 20, 12, METAL); // USB
  fillRect(TEENSY_X + 14, TEENSY_Y + 104, 30, 30, {18, 18, 20});      // the processor
  fillRect(TEENSY_X + 16, TEENSY_Y + 166, 26, 32, {226, 226, 222});   // the SD card
  fillRect(TEENSY_X + 16, TEENSY_Y + 166, 26, 9, {200, 50, 50});
}

// --- Wiring ---
//
// The hookup wire on the real board: each key and knob to the pin pins.h gives it, the OLED and
// encoder to the I2C pins, and the power loop under the Teensy. Wires run square, in lanes side by
// side, turning with rounded corners, and are toned toward the board's green so they sit behind
// the controls.

constexpr Color WIRE_WHITE = {236, 238, 236};
constexpr Color WIRE_BLACK = {12, 14, 12};
constexpr Color WIRE_BLUE = {60, 90, 210};
constexpr Color WIRE_TEAL = {30, 150, 140};
constexpr Color WIRE_RED = {214, 50, 44};
constexpr Color WIRE_YELLOW = {236, 200, 40};
constexpr float WIRE_TONE = 0.55f; // how much of the wire's own color shows over the board
constexpr float WIRE_WIDTH = 2.5f;
constexpr float CORNER_RADIUS = 7.0f;

// A wire through these corners, each leg horizontal or vertical.
void drawWire(std::initializer_list<SDL_FPoint> corners, Color c)
{
  const std::vector<SDL_FPoint> p(corners);
  auto toward = [](SDL_FPoint from, SDL_FPoint to, float d) {
    const float len = hypotf(to.x - from.x, to.y - from.y);
    return len > 0 ? SDL_FPoint{from.x + (to.x - from.x) * d / len, from.y + (to.y - from.y) * d / len} : from;
  };
  std::vector<SDL_FPoint> path = {p.front()};
  for (size_t i = 1; i + 1 < p.size(); i++)
  {
    // Round the corner: from a point short of it to a point past it, along a quarter circle.
    const float in = hypotf(p[i].x - p[i - 1].x, p[i].y - p[i - 1].y);
    const float out = hypotf(p[i + 1].x - p[i].x, p[i + 1].y - p[i].y);
    const float r = std::min({CORNER_RADIUS, in / 2, out / 2});
    const SDL_FPoint a = toward(p[i], p[i - 1], r), b = toward(p[i], p[i + 1], r);
    for (int step = 0; step <= 6; step++)
    {
      const float t = step / 6.0f;
      // A quadratic curve through the corner: close enough to an arc at this size.
      path.push_back({(1 - t) * (1 - t) * a.x + 2 * (1 - t) * t * p[i].x + t * t * b.x,
                      (1 - t) * (1 - t) * a.y + 2 * (1 - t) * t * p[i].y + t * t * b.y});
    }
  }
  path.push_back(p.back());

  const Color toned = {static_cast<uint8_t>(PCB_GREEN.r + (c.r - PCB_GREEN.r) * WIRE_TONE),
                       static_cast<uint8_t>(PCB_GREEN.g + (c.g - PCB_GREEN.g) * WIRE_TONE),
                       static_cast<uint8_t>(PCB_GREEN.b + (c.b - PCB_GREEN.b) * WIRE_TONE)};
  for (size_t i = 0; i + 1 < path.size(); i++)
  {
    if (path[i].x != path[i + 1].x || path[i].y != path[i + 1].y)
    {
      thickLine(path[i].x, path[i].y, path[i + 1].x, path[i + 1].y, WIRE_WIDTH, toned);
    }
  }
}

// The breakout pads beside the Teensy that the wires are soldered to.
void drawHeaderPads()
{
  for (int i = 0; i < HEADER_PINS; i++)
  {
    for (const float x : {LEFT_PADS_X, RIGHT_PADS_X})
    {
      fillCircle(static_cast<int>(x), static_cast<int>(headerY(i)), 3, {196, 170, 90});
      fillCircle(static_cast<int>(x), static_cast<int>(headerY(i)), 1, {30, 34, 30});
    }
  }
}

// Where a wire meets a key: the middle of its top edge. On the clear keys that's in the gap
// between two black ones.
SDL_FPoint keyPad(int key)
{
  const SDL_Rect r = keyRect(key);
  return {r.x + r.w / 2.0f, r.y - 2.0f};
}

void drawWiring()
{
  bool left;
  // Keys 0-4, from the top of the left header: out to a lane each, down, and along to the key.
  // The farthest key takes the outermost lane and the highest run, so none cross.
  for (int k = 0; k <= 4; k++)
  {
    const SDL_FPoint pin = pinPoint(host::keyPin(k), left), pad = keyPad(k);
    const float laneX = 398 + k * 4.0f, laneY = 492 + k * 4.0f;
    drawWire({pin, {laneX, pin.y}, {laneX, laneY}, {pad.x, laneY}, pad}, k % 2 ? WIRE_BLACK : WIRE_WHITE);
  }
  // Keys 5-9, from the bottom of the left header: under the Teensy, out below it, and down.
  {
    const float exitX[5] = {446, 455, 466, 478, 490};
    const float laneY[5] = {512, 0, 504, 498, 492};
    for (int k = 5; k <= 9; k++)
    {
      const SDL_FPoint pin = pinPoint(host::keyPin(k), left), pad = keyPad(k);
      const float x = exitX[k - 5];
      if (k == 6) // straight down to the black key below
      {
        drawWire({pin, {pad.x, pin.y}, pad}, WIRE_BLACK);
      }
      else
      {
        drawWire({pin, {x, pin.y}, {x, laneY[k - 5]}, {pad.x, laneY[k - 5]}, pad}, k % 2 ? WIRE_BLACK : WIRE_WHITE);
      }
    }
  }
  // Keys 10-14, from the bottom of the right header: out to a lane each, down, and along.
  for (int k = 10; k <= 14; k++)
  {
    const SDL_FPoint pin = pinPoint(host::keyPin(k), left), pad = keyPad(k);
    const float laneX = 548 + (k - 10) * 4.0f, laneY = 508 - (k - 10) * 4.0f;
    drawWire({pin, {laneX, pin.y}, {laneX, laneY}, {pad.x, laneY}, pad}, k % 2 ? WIRE_BLACK : WIRE_WHITE);
  }
  // Sliders: along from pins 24-27 and down to the wiper lug at the top of each fader.
  for (int i = 0; i < 4; i++)
  {
    const SDL_FPoint pin = pinPoint(host::controlPin(i), left);
    const SDL_FPoint lug = {sliderX[i] + 8.0f, SLIDER_TOP - 20.0f};
    drawWire({pin, {lug.x, pin.y}, lug}, i % 2 ? WIRE_BLUE : WIRE_TEAL);
  }
  // Pots: out from pins 38-41 to a lane each, down, and across to the lugs. The right-hand pots'
  // wires go over the top of the left-hand ones.
  for (int i = 0; i < 4; i++)
  {
    const SDL_FPoint pin = pinPoint(host::controlPin(4 + i), left);
    const SDL_Point c = potCenters[i];
    const SDL_FPoint lug = {c.x - POT_R - 2.0f, static_cast<float>(c.y)};
    const float laneX = 600 + i * 6.0f;
    if (i % 2 == 0)
    {
      drawWire({pin, {laneX, pin.y}, {laneX, lug.y}, lug}, WIRE_BLUE);
    }
    else
    {
      const float over = c.y - POT_R - 14.0f, drop = lug.x - 12.0f;
      drawWire({pin, {laneX, pin.y}, {laneX, over}, {drop, over}, {drop, lug.y}, lug}, WIRE_TEAL);
    }
  }
  // The OLED on Wire1 (pins 16 and 17) with power from the right header, and on to the encoder.
  const std::pair<int, Color> i2c[] = {
      {PIN_3V3, WIRE_RED}, {PIN_GND, WIRE_BLACK}, {16, WIRE_YELLOW}, {17, WIRE_BLUE}};
  for (int j = 0; j < 4; j++)
  {
    SDL_FPoint pin = pinPoint(i2c[j].first, left);
    if (left) // power: take the right-hand header's
    {
      pin = {RIGHT_PADS_X, headerY(i2c[j].first == PIN_3V3 ? 2 : 1)};
    }
    const SDL_FPoint pad = {OLED_X - 12.0f, OLED_Y + 64.0f + j * 10};
    const float laneX = pin.x + 6 + j * 4.0f;
    drawWire({pin, {laneX, pin.y}, {laneX, pad.y}, pad}, i2c[j].second);
    const float y = OLED_Y + 14.0f + j * 10;
    drawWire({{OLED_X + host::SCREEN_WIDTH * OLED_SCALE + 12.0f, y}, {ENCODER_X - 36.0f, y}}, i2c[j].second);
  }
  // 3.3V from the left header round under the Teensy to the right header's ground.
  const SDL_FPoint from = pinPoint(PIN_3V3, left);
  const SDL_FPoint to = {RIGHT_PADS_X, headerY(14)};
  drawWire({from, {from.x - 8, from.y}, {from.x - 8, TEENSY_Y + TEENSY_H + 10.0f},
            {to.x - 6, TEENSY_Y + TEENSY_H + 10.0f}, {to.x - 6, to.y}, to},
           WIRE_RED);
}


void drawScreen()
{
  static uint8_t pixels[host::SCREEN_WIDTH * host::SCREEN_HEIGHT];
  const int glassW = host::SCREEN_WIDTH * OLED_SCALE, glassH = host::SCREEN_HEIGHT * OLED_SCALE;
  fillRect(OLED_X - 12, OLED_Y - 22, glassW + 24, glassH + 36, MODULE_BLUE);
  for (int i = 0; i < 7; i++) // the header along the top
  {
    fillCircle(OLED_X + 40 + i * 30, OLED_Y - 13, 3, {196, 170, 90});
  }
  fillRect(OLED_X - 3, OLED_Y - 3, glassW + 6, glassH + 6, {14, 16, 20});
  fillRect(OLED_X, OLED_Y, glassW, glassH, OLED_GLASS);
  bool dimmed = false;
  if (!host::screen(pixels, dimmed))
  {
    return;
  }
  setColor(dimmed ? Color{100, 120, 140} : OLED_ON);
  for (int y = 0; y < host::SCREEN_HEIGHT; y++)
  {
    for (int x = 0; x < host::SCREEN_WIDTH; x++)
    {
      if (pixels[y * host::SCREEN_WIDTH + x])
      {
        SDL_Rect r = {OLED_X + x * OLED_SCALE, OLED_Y + y * OLED_SCALE, OLED_SCALE, OLED_SCALE};
        SDL_RenderFillRect(renderer, &r);
      }
    }
  }
}

// The firmware's LED colors are very dim (0x000100 is green at its dimmest); lift them so a flash
// shows on screen.
Color ledColor(uint32_t rgb)
{
  auto lift = [](uint32_t v) { return static_cast<uint8_t>(v ? 90 + 165 * sqrtf(v / 255.0f) : 0); };
  return {lift((rgb >> 16) & 0xFF), lift((rgb >> 8) & 0xFF), lift(rgb & 0xFF)};
}

// The LED lights the board around the encoder, as it does through the real one's PCB.
void drawEncoderGlow()
{
  const uint32_t led = host::encoderLed();
  if (!led)
  {
    return;
  }
  const Color c = ledColor(led);
  for (int r = 90; r > ENCODER_R; r -= 3)
  {
    fillCircle(ENCODER_X, ENCODER_Y + 10, r, c, static_cast<uint8_t>(10 + (90 - r) / 2));
  }
}

void drawEncoder(int position, bool pressed)
{
  fillRect(ENCODER_X - 36, ENCODER_Y - 30, 72, 76, MODULE_BLUE); // the encoder's breakout board
  const int r = pressed ? ENCODER_R - 3 : ENCODER_R;
  fillCircle(ENCODER_X, ENCODER_Y, r + 2, {30, 50, 110});
  fillCircle(ENCODER_X, ENCODER_Y, r, ENCODER_BLUE);
  // Knurling, turning with it: twenty detents a turn.
  const float turn = position * (2.0f * static_cast<float>(M_PI) / 20.0f);
  for (int i = 0; i < 20; i++)
  {
    const float a = turn + i * (2.0f * static_cast<float>(M_PI) / 20.0f);
    thickLine(ENCODER_X + cosf(a) * r * 0.62f, ENCODER_Y + sinf(a) * r * 0.62f, ENCODER_X + cosf(a) * r,
              ENCODER_Y + sinf(a) * r, 2, ENCODER_SHADE);
  }
  fillCircle(ENCODER_X, ENCODER_Y, static_cast<int>(r * 0.55f), ENCODER_TOP);
}

void drawPot(int control, SDL_Point c, bool active)
{
  const float value = host::control(control);
  if (active)
  {
    fillCircle(c.x, c.y, POT_R + 4, ACCENT);
  }
  fillCircle(c.x, c.y, POT_R, KNOB_BLACK);
  for (int i = 0; i < 24; i++) // the skirt's ribs
  {
    const float a = i * (2.0f * static_cast<float>(M_PI) / 24.0f);
    thickLine(c.x + cosf(a) * POT_R * 0.8f, c.y + sinf(a) * POT_R * 0.8f, c.x + cosf(a) * POT_R,
              c.y + sinf(a) * POT_R, 1.5f, {48, 49, 52});
  }
  fillCircle(c.x, c.y, POT_R * 6 / 10, KNOB_WHITE);
  // 300 degrees of travel, from about seven o'clock to five o'clock.
  const float angle =
      (static_cast<float>(M_PI) * (0.5f + 1.0f / 6.0f)) + value * static_cast<float>(M_PI) * 5.0f / 3.0f;
  thickLine(c.x, c.y, c.x + cosf(angle) * POT_R * 0.6f, c.y + sinf(angle) * POT_R * 0.6f, 3, KNOB_BLACK);
  char name[4];
  snprintf(name, sizeof(name), "P%d", control - 3);
  drawText(c.x - POT_R - 18, c.y - POT_R, name, 1, SILK_DIM);
  drawLines(c.x, c.y + POT_R + 8, host::controlLabel(control), 1, SILK);
}

void drawSlider(int control, int x, bool active)
{
  const float value = host::control(control);
  fillRect(x - 12, SLIDER_TOP - 18, 24, SLIDER_HEIGHT + 36, METAL);
  outlineRect(x - 12, SLIDER_TOP - 18, 24, SLIDER_HEIGHT + 36, {110, 114, 118});
  fillRect(x - 3, SLIDER_TOP - 8, 6, SLIDER_HEIGHT + 16, SLOT);
  const int thumbY = SLIDER_TOP + static_cast<int>((1.0f - value) * SLIDER_HEIGHT);
  if (active)
  {
    fillRect(x - 27, thumbY - 23, 54, 46, ACCENT);
  }
  fillRect(x - 24, thumbY - 20, 48, 40, KNOB_BLACK);
  for (int y = thumbY - 16; y <= thumbY + 16; y += 6) // the cap's ridges
  {
    fillRect(x - 22, y, 44, 1, {44, 45, 48});
  }
  fillRect(x - 24, thumbY - 1, 48, 3, KNOB_WHITE);
  char name[4];
  snprintf(name, sizeof(name), "S%d", control + 1);
  drawText(x, SLIDER_TOP - 34, name, 1, SILK_DIM, true);
  drawText(x, SLIDER_TOP + SLIDER_HEIGHT + 28, host::controlLabel(control), 1, SILK, true);
}

void drawKeys(const bool held[host::NUM_KEYS])
{
  for (int k = 0; k < host::NUM_KEYS; k++)
  {
    const SDL_Rect r = keyRect(k);
    // A held key sinks into its switch.
    const int inset = held[k] ? 4 : 0;
    const SDL_Rect cap = {r.x + inset, r.y + inset, r.w - 2 * inset, r.h - 2 * inset};
    fillRect(r.x - 3, r.y - 3, r.w + 6, r.h + 6, {28, 84, 46}); // the switch's footprint
    if (isBlack[k])
    {
      fillRect(cap.x, cap.y, cap.w, cap.h, held[k] ? Color{30, 50, 80} : CAP_BLACK);
      fillRect(cap.x + 9, cap.y + 7, cap.w - 18, cap.h - 16, held[k] ? Color{50, 80, 130} : CAP_BLACK_TOP);
    }
    else
    {
      fillRect(cap.x, cap.y, cap.w, cap.h, held[k] ? Color{150, 190, 235} : CAP_CLEAR);
      fillRect(cap.x + 8, cap.y + 6, cap.w - 16, cap.h - 14, held[k] ? Color{175, 210, 245} : CAP_CLEAR_TOP);
      // The red switch stem showing through the clear cap.
      const int cx = cap.x + cap.w / 2, cy = cap.y + cap.h / 2;
      fillCircle(cx, cy, 11, STEM_RED);
      fillRect(cx - 7, cy - 1, 14, 3, {170, 40, 40});
      fillRect(cx - 1, cy - 7, 3, 14, {170, 40, 40});
    }
    const Color ink = isBlack[k] ? Color{150, 152, 158} : Color{90, 96, 100};
    drawText(cap.x + 7, cap.y + 6, std::string(1, computerKeys[k]), 1, ink);
    const int note = host::keyNote(k);
    if (note % 12 == 0)
    {
      drawText(r.x + r.w / 2, r.y + r.h + 7, "C" + std::to_string(note / 12 - 1), 1, SILK_DIM, true);
    }
  }
}

// The instructions and MIDI status, printed on the board's top left as silkscreen.
void drawInfo(float meterPeak, bool clipping)
{
  const int x = INFO_X;
  int y = INFO_Y;
  drawText(x, y, "OSCIE", 2, SILK);
  y += 28;
  drawText(x, y, "OUTPUT", 1, SILK_DIM);
  const int meterW = 240;
  fillRect(x + 60, y - 1, meterW, 9, {20, 60, 34});
  const float db = 20.0f * log10f(std::max(meterPeak, 1e-5f));
  const float fill = std::clamp((db + 60.0f) / 60.0f, 0.0f, 1.0f);
  fillRect(x + 60, y - 1, static_cast<int>(fill * meterW), 9, clipping ? CLIP : SILK);
  if (clipping)
  {
    drawText(x + 60 + meterW + 10, y, "CLIP", 1, CLIP);
  }
  y += 20;

  std::string inputs;
  for (size_t i = 0; i < sourceNames.size(); i++)
  {
    inputs += (i ? ", " : "") + sourceNames[i];
  }
  if (inputs.empty())
  {
    inputs = "none";
  }
  if (inputs.size() > 50)
  {
    inputs = inputs.substr(0, 47) + "...";
  }
  const std::pair<const char *, std::string> lines[] = {
      {"MIDI IN", inputs},
      {"MIDI OUT", "oscie emulator"},
      {"M", std::string("knob CCs from MIDI in move knobs: ") + (host::followMidiControls ? "on" : "off")},
      {"", ""},
      {"KEYS", "A W S E D F T G Y H U J K O L"},
      {"ENCODER", "scroll over it or the screen, or <- ->"},
      {"", "click it, or hold Return, to press"},
      {"KNOBS", "drag or scroll; shift for fine"},
  };
  for (const auto &line : lines)
  {
    drawText(x, y, line.first, 1, SILK_DIM);
    drawText(x + 60, y, line.second, 1, SILK);
    y += line.first[0] || !line.second.empty() ? 13 : 6;
  }
}

} // namespace

int main(int argc, char **argv)
{
  std::string sdRoot = dataDir() + "/sd";
  std::string recordPath, screenshotPath, heldAtStart;
  for (int i = 1; i < argc; i++)
  {
    const std::string arg = argv[i];
    if (arg == "--sd" && i + 1 < argc)
    {
      sdRoot = argv[++i];
    }
    else if (arg == "--record" && i + 1 < argc)
    {
      recordPath = argv[++i];
    }
    else if (arg == "--screenshot" && i + 1 < argc)
    {
      screenshotPath = argv[++i];
    }
    else if (arg == "--hold" && i + 1 < argc)
    {
      heldAtStart = argv[++i];
    }
    else
    {
      fprintf(stderr,
              "usage: %s [--sd folder] [--record file.wav] [--screenshot file.bmp] [--hold keys]\n"
              "  --sd          the folder that stands in for the SD card (default ~/.oscie-emulator/sd)\n"
              "  --record      write everything played to a WAV file\n"
              "  --screenshot  save the panel after 3 seconds, then quit\n"
              "  --hold        hold these computer keys from the start (e.g. ADG), for testing\n",
              argv[0]);
      return 1;
    }
  }
  if (!recordPath.empty())
  {
    if (!(recording = fopen(recordPath.c_str(), "wb")))
    {
      fprintf(stderr, "Can't write %s\n", recordPath.c_str());
      return 1;
    }
    writeWavHeader(recording, 0);
  }
  mkdir(dataDir().c_str(), 0755);
  host::setSdRoot(sdRoot);
  printf("oscie emulator. SD card: %s\n"
         "Serial commands (params, cpu, ...) go to the firmware from here.\n\n",
         sdRoot.c_str());

  if (SDL_Init(SDL_INIT_VIDEO | SDL_INIT_AUDIO) != 0)
  {
    fprintf(stderr, "SDL: %s\n", SDL_GetError());
    return 1;
  }
  SDL_Window *window = SDL_CreateWindow("oscie", SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED, WIDTH, HEIGHT,
                                        SDL_WINDOW_ALLOW_HIGHDPI);
  renderer = SDL_CreateRenderer(window, -1, SDL_RENDERER_ACCELERATED | SDL_RENDERER_PRESENTVSYNC);
  SDL_RenderSetLogicalSize(renderer, WIDTH, HEIGHT);
  SDL_SetRenderDrawBlendMode(renderer, SDL_BLENDMODE_BLEND);
  SDL_StopTextInput(); // the panel takes raw keys, not text

  loadKnobs();
  midiBegin();

  std::atomic<bool> running{true};
  std::thread firmware([&] { host::runFirmware(running); });

  SDL_AudioSpec want = {}, have = {};
  want.freq = host::SAMPLE_RATE;
  want.format = AUDIO_F32SYS;
  want.channels = 2;
  want.samples = 256;
  want.callback = [](void *, Uint8 *stream, int len) {
    const int frames = len / static_cast<int>(2 * sizeof(float));
    host::renderAudio(reinterpret_cast<float *>(stream), frames);
    if (recording)
    {
      fwrite(stream, 2 * sizeof(float), frames, recording);
      recordedFrames += frames;
    }
  };
  const SDL_AudioDeviceID audio = SDL_OpenAudioDevice(nullptr, 0, &want, &have, 0);
  if (!audio)
  {
    fprintf(stderr, "No audio output: %s\n", SDL_GetError());
  }
  SDL_PauseAudioDevice(audio, 0);

  bool keyHeldByKeyboard[host::NUM_KEYS] = {};
  bool keyHeldByOption[host::NUM_KEYS] = {}; // --hold: kept down even when the window isn't focused
  int keyHeldByMouse = -1;
  int dragControl = -1;
  float dragStartValue = 0.0f;
  int dragStartY = 0;
  bool encoderHeldByMouse = false, encoderHeldByKeyboard = false;
  int encoderTurns = 0;
  float wheelRemainder = 0.0f;
  float meterPeak = 0.0f;
  uint32_t clipUntil = 0;
  uint32_t lastMidiScan = SDL_GetTicks();

  auto keyIndex = [](SDL_Keycode code) {
    for (int k = 0; k < host::NUM_KEYS; k++)
    {
      if (code == SDLK_a + (computerKeys[k] - 'A'))
      {
        return k;
      }
    }
    return -1;
  };
  auto updateKeys = [&] {
    for (int k = 0; k < host::NUM_KEYS; k++)
    {
      host::setKeyDown(k, keyHeldByKeyboard[k] || keyHeldByOption[k] || keyHeldByMouse == k);
    }
  };
  for (char c : heldAtStart)
  {
    const int k = keyIndex(SDLK_a + (toupper(c) - 'A'));
    if (k >= 0)
    {
      keyHeldByOption[k] = true;
    }
  }
  updateKeys();
  const uint32_t startTicks = SDL_GetTicks();
  auto turn = [&](int detents) {
    host::turnEncoder(detents);
    encoderTurns += detents;
  };

  bool quit = false;
  while (!quit)
  {
    SDL_Event e;
    while (SDL_PollEvent(&e))
    {
      switch (e.type)
      {
      case SDL_QUIT:
        quit = true;
        break;
      case SDL_WINDOWEVENT:
        if (e.window.event == SDL_WINDOWEVENT_FOCUS_LOST)
        {
          // Let go of everything, so no note sticks while the window is in the background.
          std::fill(std::begin(keyHeldByKeyboard), std::end(keyHeldByKeyboard), false);
          keyHeldByMouse = -1;
          encoderHeldByKeyboard = encoderHeldByMouse = false;
          host::setEncoderPressed(false);
          updateKeys();
        }
        break;
      case SDL_KEYDOWN:
      case SDL_KEYUP:
      {
        const bool down = e.type == SDL_KEYDOWN;
        if (e.key.repeat && down)
        {
          if (e.key.keysym.sym == SDLK_LEFT || e.key.keysym.sym == SDLK_RIGHT)
          {
            turn(e.key.keysym.sym == SDLK_RIGHT ? 1 : -1);
          }
          break;
        }
        const int k = keyIndex(e.key.keysym.sym);
        if (k >= 0)
        {
          keyHeldByKeyboard[k] = down;
          updateKeys();
        }
        else if (down && (e.key.keysym.sym == SDLK_LEFT || e.key.keysym.sym == SDLK_RIGHT))
        {
          turn(e.key.keysym.sym == SDLK_RIGHT ? 1 : -1);
        }
        else if (e.key.keysym.sym == SDLK_RETURN)
        {
          encoderHeldByKeyboard = down;
          host::setEncoderPressed(encoderHeldByKeyboard || encoderHeldByMouse);
        }
        else if (down && e.key.keysym.sym == SDLK_m)
        {
          host::followMidiControls = !host::followMidiControls;
        }
        else if (down && e.key.keysym.sym == SDLK_ESCAPE)
        {
          quit = true;
        }
        break;
      }
      case SDL_MOUSEBUTTONDOWN:
        if (e.button.button != SDL_BUTTON_LEFT)
        {
          break;
        }
        if ((keyHeldByMouse = keyAt(e.button.x, e.button.y)) >= 0)
        {
          updateKeys();
        }
        else if ((dragControl = controlAt(e.button.x, e.button.y)) >= 0)
        {
          dragStartValue = host::control(dragControl);
          dragStartY = e.button.y;
          if (dragControl < 4) // a slider jumps to where it's clicked
          {
            host::setControl(dragControl, 1.0f - static_cast<float>(e.button.y - SLIDER_TOP) / SLIDER_HEIGHT);
          }
        }
        else if (onEncoder(e.button.x, e.button.y))
        {
          encoderHeldByMouse = true;
          host::setEncoderPressed(true);
        }
        break;
      case SDL_MOUSEBUTTONUP:
        if (e.button.button != SDL_BUTTON_LEFT)
        {
          break;
        }
        if (keyHeldByMouse >= 0)
        {
          keyHeldByMouse = -1;
          updateKeys();
        }
        dragControl = -1;
        if (encoderHeldByMouse)
        {
          encoderHeldByMouse = false;
          host::setEncoderPressed(encoderHeldByKeyboard);
        }
        break;
      case SDL_MOUSEMOTION:
        if (keyHeldByMouse >= 0)
        {
          const int k = keyAt(e.motion.x, e.motion.y);
          if (k >= 0 && k != keyHeldByMouse)
          {
            keyHeldByMouse = k;
            updateKeys();
          }
        }
        else if (dragControl >= 4)
        {
          const float scale = (SDL_GetModState() & KMOD_SHIFT) ? 1000.0f : 200.0f;
          host::setControl(dragControl, dragStartValue + (dragStartY - e.motion.y) / scale);
        }
        else if (dragControl >= 0)
        {
          if (SDL_GetModState() & KMOD_SHIFT)
          {
            host::setControl(dragControl, dragStartValue + (dragStartY - e.motion.y) / 1000.0f);
          }
          else
          {
            host::setControl(dragControl, 1.0f - static_cast<float>(e.motion.y - SLIDER_TOP) / SLIDER_HEIGHT);
          }
        }
        break;
      case SDL_MOUSEWHEEL:
      {
        int mx, my;
        SDL_GetMouseState(&mx, &my);
        float lx, ly;
        SDL_RenderWindowToLogical(renderer, mx, my, &lx, &ly);
        const float amount = e.wheel.preciseY * (e.wheel.direction == SDL_MOUSEWHEEL_FLIPPED ? -1.0f : 1.0f);
        const int control = controlAt(static_cast<int>(lx), static_cast<int>(ly));
        if (control >= 0)
        {
          const float step = (SDL_GetModState() & KMOD_SHIFT) ? 0.002f : 0.01f;
          host::setControl(control, host::control(control) + amount * step);
        }
        else if (onEncoder(static_cast<int>(lx), static_cast<int>(ly)) || onScreen(static_cast<int>(lx), static_cast<int>(ly)))
        {
          wheelRemainder += amount;
          const int detents = static_cast<int>(wheelRemainder);
          if (detents != 0)
          {
            turn(detents);
            wheelRemainder -= detents;
          }
        }
        break;
      }
      }
    }

    if (SDL_GetTicks() - lastMidiScan > 2000)
    {
      connectMidiSources();
      lastMidiScan = SDL_GetTicks();
    }

    const float peak = host::takeOutputPeak();
    meterPeak = std::max(peak, meterPeak * 0.9f);
    if (peak > 1.0f)
    {
      clipUntil = SDL_GetTicks() + 1000;
    }

    drawBoard();
    drawHeaderPads();
    drawWiring();
    drawTeensy();
    drawEncoderGlow();
    drawScreen();
    drawEncoder(encoderTurns, encoderHeldByMouse || encoderHeldByKeyboard);
    for (int i = 0; i < 4; i++)
    {
      drawPot(4 + i, potCenters[i], dragControl == 4 + i);
      drawSlider(i, sliderX[i], dragControl == i);
    }
    bool held[host::NUM_KEYS];
    for (int k = 0; k < host::NUM_KEYS; k++)
    {
      held[k] = keyHeldByKeyboard[k] || keyHeldByOption[k] || keyHeldByMouse == k;
    }
    drawKeys(held);
    drawInfo(meterPeak, SDL_GetTicks() < clipUntil);
    if (!screenshotPath.empty() && SDL_GetTicks() - startTicks > 3000)
    {
      int w, h;
      SDL_GetRendererOutputSize(renderer, &w, &h);
      SDL_Surface *shot = SDL_CreateRGBSurfaceWithFormat(0, w, h, 32, SDL_PIXELFORMAT_ARGB8888);
      SDL_RenderReadPixels(renderer, nullptr, SDL_PIXELFORMAT_ARGB8888, shot->pixels, shot->pitch);
      SDL_SaveBMP(shot, screenshotPath.c_str());
      SDL_FreeSurface(shot);
      quit = true;
    }
    SDL_RenderPresent(renderer);
  }

  saveKnobs();
  running = false;
  firmware.join();
  SDL_CloseAudioDevice(audio);
  if (recording)
  {
    writeWavHeader(recording, recordedFrames);
    fclose(recording);
    printf("Recorded %.1f seconds to %s\n", recordedFrames / static_cast<float>(host::SAMPLE_RATE), recordPath.c_str());
  }
  SDL_Quit();
  return 0;
}
