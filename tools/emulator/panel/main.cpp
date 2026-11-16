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
constexpr int WIDTH = 980;
constexpr int HEIGHT = 650;

// --- Colors ---

struct Color
{
  uint8_t r, g, b;
};
constexpr Color PANEL = {28, 30, 34};
constexpr Color SECTION = {38, 41, 46};
constexpr Color EDGE = {58, 62, 69};
constexpr Color LABEL = {150, 156, 166};
constexpr Color BRIGHT = {225, 228, 232};
constexpr Color KNOB = {52, 55, 61};
constexpr Color KNOB_TOP = {70, 74, 82};
constexpr Color POINTER = {235, 238, 242};
constexpr Color OLED_OFF = {6, 8, 12};
constexpr Color OLED_ON = {170, 215, 255};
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

void fillCircle(int cx, int cy, int radius, Color c)
{
  setColor(c);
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

constexpr int OLED_X = 44, OLED_Y = 52, OLED_SCALE = 3;
constexpr int ENCODER_X = 548, ENCODER_Y = 140, ENCODER_R = 46;
constexpr int POT_R = 34;
const SDL_Point potCenters[4] = {{714, 92}, {870, 92}, {714, 206}, {870, 206}}; // P1-P4
constexpr int SLIDER_TOP = 336, SLIDER_HEIGHT = 112;
const int sliderX[4] = {84, 184, 284, 384}; // S1-S4
constexpr int KEYS_X = 40, KEYS_Y = 506, KEY_W = 100, KEY_H = 124;
constexpr int BLACK_W = 60, BLACK_H = 78;

// The keyboard's semitones from its lowest key, and where each sits.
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
  if (isBlack[key])
  {
    return {KEYS_X + whitesBefore * KEY_W - BLACK_W / 2, KEYS_Y, BLACK_W, BLACK_H};
  }
  return {KEYS_X + whitesBefore * KEY_W, KEYS_Y, KEY_W, KEY_H};
}

int keyAt(int x, int y)
{
  for (int pass = 0; pass < 2; pass++) // black keys sit on top
  {
    for (int k = 0; k < host::NUM_KEYS; k++)
    {
      if (isBlack[k] == (pass == 0))
      {
        const SDL_Rect r = keyRect(k);
        if (x >= r.x && x < r.x + r.w && y >= r.y && y < r.y + r.h)
        {
          return k;
        }
      }
    }
  }
  return -1;
}

// Controls are numbered as the firmware does: S1-S4 are 0-3, P1-P4 are 4-7.
int controlAt(int x, int y)
{
  for (int i = 0; i < 4; i++)
  {
    if (hypotf(x - potCenters[i].x, y - potCenters[i].y) <= POT_R + 4)
    {
      return 4 + i;
    }
    if (abs(x - sliderX[i]) <= 22 && y >= SLIDER_TOP - 10 && y <= SLIDER_TOP + SLIDER_HEIGHT + 10)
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
    if (id == midiOutId || endpointName(source) == "synth-101 emulator")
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
  if (MIDIClientCreate(CFSTR("synth-101 emulator"), nullptr, nullptr, &midiClient) != noErr)
  {
    fprintf(stderr, "No CoreMIDI; MIDI is off\n");
    return;
  }
  MIDIInputPortCreate(midiClient, CFSTR("in"), midiRead, nullptr, &midiInPort);
  MIDISourceCreate(midiClient, CFSTR("synth-101 emulator"), &midiOutSource);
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
  return std::string(home ? home : ".") + "/.synth-101-emulator";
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

void drawScreen()
{
  static uint8_t pixels[host::SCREEN_WIDTH * host::SCREEN_HEIGHT];
  fillRect(OLED_X - 14, OLED_Y - 14, host::SCREEN_WIDTH * OLED_SCALE + 28, host::SCREEN_HEIGHT * OLED_SCALE + 28,
           {12, 13, 15});
  fillRect(OLED_X, OLED_Y, host::SCREEN_WIDTH * OLED_SCALE, host::SCREEN_HEIGHT * OLED_SCALE, OLED_OFF);
  bool dimmed = false;
  if (!host::screen(pixels, dimmed))
  {
    return;
  }
  const Color on = dimmed ? Color{85, 108, 128} : OLED_ON;
  setColor(on);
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

void drawEncoder(int position, bool pressed)
{
  const uint32_t led = host::encoderLed();
  if (led)
  {
    const Color c = ledColor(led);
    fillCircle(ENCODER_X, ENCODER_Y, ENCODER_R + 9, c);
  }
  fillCircle(ENCODER_X, ENCODER_Y, ENCODER_R + 3, EDGE);
  fillCircle(ENCODER_X, ENCODER_Y, ENCODER_R, pressed ? KNOB : KNOB_TOP);
  // Twenty detents a turn.
  const float angle = position * (2.0f * static_cast<float>(M_PI) / 20.0f) - static_cast<float>(M_PI) / 2;
  thickLine(ENCODER_X + cosf(angle) * ENCODER_R * 0.35f, ENCODER_Y + sinf(angle) * ENCODER_R * 0.35f,
            ENCODER_X + cosf(angle) * ENCODER_R * 0.85f, ENCODER_Y + sinf(angle) * ENCODER_R * 0.85f, 3, POINTER);
  drawText(ENCODER_X, ENCODER_Y + ENCODER_R + 18, "ENCODER", 1, LABEL, true);
}

void drawPot(int control, SDL_Point c, bool active)
{
  const float value = host::control(control);
  fillCircle(c.x, c.y, POT_R + 3, active ? ACCENT : EDGE);
  fillCircle(c.x, c.y, POT_R, KNOB_TOP);
  // 300 degrees of travel, from about seven o'clock to five o'clock.
  const float angle = (static_cast<float>(M_PI) * (0.5f + 1.0f / 6.0f)) + value * static_cast<float>(M_PI) * 5.0f / 3.0f;
  thickLine(c.x + cosf(angle) * POT_R * 0.2f, c.y + sinf(angle) * POT_R * 0.2f, c.x + cosf(angle) * POT_R * 0.9f,
            c.y + sinf(angle) * POT_R * 0.9f, 3, POINTER);
  char name[4];
  snprintf(name, sizeof(name), "P%d", control - 3);
  drawText(c.x - POT_R - 16, c.y - POT_R, name, 1, LABEL);
  drawLines(c.x, c.y + POT_R + 10, host::controlLabel(control), 1, BRIGHT);
}

void drawSlider(int control, int x, bool active)
{
  const float value = host::control(control);
  fillRect(x - 3, SLIDER_TOP, 6, SLIDER_HEIGHT, {14, 15, 17});
  const int thumbY = SLIDER_TOP + static_cast<int>((1.0f - value) * SLIDER_HEIGHT);
  fillRect(x - 18, thumbY - 7, 36, 14, active ? ACCENT : KNOB_TOP);
  fillRect(x - 18, thumbY - 1, 36, 2, POINTER);
  char name[4];
  snprintf(name, sizeof(name), "S%d", control + 1);
  drawText(x, SLIDER_TOP - 22, name, 1, LABEL, true);
  drawText(x, SLIDER_TOP + SLIDER_HEIGHT + 14, host::controlLabel(control), 1, BRIGHT, true);
}

void drawKeys(const bool held[host::NUM_KEYS])
{
  static const char *noteNames[12] = {"C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B"};
  for (int pass = 0; pass < 2; pass++)
  {
    for (int k = 0; k < host::NUM_KEYS; k++)
    {
      if (isBlack[k] != (pass == 1))
      {
        continue;
      }
      const SDL_Rect r = keyRect(k);
      const Color face = held[k] ? ACCENT : (isBlack[k] ? Color{20, 21, 24} : Color{236, 236, 230});
      fillRect(r.x, r.y, r.w, r.h, face);
      outlineRect(r.x, r.y, r.w, r.h, {10, 10, 12});
      const Color ink = isBlack[k] ? LABEL : Color{90, 92, 98};
      drawText(r.x + r.w / 2, r.y + r.h - 22, std::string(1, computerKeys[k]), 2, ink, true);
      const int note = host::keyNote(k);
      if (note % 12 == 0)
      {
        drawText(r.x + r.w / 2, r.y + r.h - 42, std::string(noteNames[note % 12]) + std::to_string(note / 12 - 1),
                 1, ink, true);
      }
    }
  }
}

void drawInfo(float meterPeak, bool clipping)
{
  const int x = 500, y = 320;
  fillRect(x - 16, y - 22, 456, 192, SECTION);
  drawText(x, y, "OUTPUT", 1, LABEL);
  const int meterW = 300;
  fillRect(x + 60, y - 1, meterW, 9, {14, 15, 17});
  const float db = 20.0f * log10f(std::max(meterPeak, 1e-5f));
  const float fill = std::clamp((db + 60.0f) / 60.0f, 0.0f, 1.0f);
  fillRect(x + 60, y - 1, static_cast<int>(fill * meterW), 9, clipping ? CLIP : ACCENT);
  drawText(x + 60 + meterW + 12, y, clipping ? "CLIP" : "", 1, CLIP);

  std::string inputs = "MIDI IN  ";
  if (sourceNames.empty())
  {
    inputs += "none";
  }
  for (size_t i = 0; i < sourceNames.size(); i++)
  {
    inputs += (i ? ", " : "") + sourceNames[i];
  }
  if (inputs.size() > 70)
  {
    inputs = inputs.substr(0, 67) + "...";
  }
  drawText(x, y + 22, inputs, 1, LABEL);
  drawText(x, y + 36, "MIDI OUT synth-101 emulator", 1, LABEL);
  drawText(x, y + 50,
           std::string("M        knobs follow CCs 1-8 from MIDI in: ") + (host::followMidiControls ? "on" : "off"), 1,
           LABEL);
  drawText(x, y + 72, "KEYS     A W S E D F T G Y H U J K O L", 1, LABEL);
  drawText(x, y + 86, "ENCODER  scroll over it or the screen, or <- ->", 1, LABEL);
  drawText(x, y + 100, "         click it, or hold Return, to press", 1, LABEL);
  drawText(x, y + 114, "KNOBS    drag or scroll; shift for fine", 1, LABEL);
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
              "  --sd          the folder that stands in for the SD card (default ~/.synth-101-emulator/sd)\n"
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
  printf("synth-101 emulator. SD card: %s\n"
         "Serial commands (params, cpu, ...) go to the firmware from here.\n\n",
         sdRoot.c_str());

  if (SDL_Init(SDL_INIT_VIDEO | SDL_INIT_AUDIO) != 0)
  {
    fprintf(stderr, "SDL: %s\n", SDL_GetError());
    return 1;
  }
  SDL_Window *window = SDL_CreateWindow("synth-101", SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED, WIDTH, HEIGHT,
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
      host::setKeyDown(k, keyHeldByKeyboard[k] || keyHeldByMouse == k);
    }
  };
  for (char c : heldAtStart)
  {
    const int k = keyIndex(SDLK_a + (toupper(c) - 'A'));
    if (k >= 0)
    {
      keyHeldByKeyboard[k] = true;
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

    fillRect(0, 0, WIDTH, HEIGHT, PANEL);
    fillRect(20, 20, WIDTH - 40, 264, SECTION);
    fillRect(20, 298, 444, 192, SECTION);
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
      held[k] = keyHeldByKeyboard[k] || keyHeldByMouse == k;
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
