// The emulated Teensy's side of host.h, and everything the host core headers declare: time, pins,
// interrupts, Serial, usbMIDI, I2C, the SD card, the OLED, the encoder, and the audio outputs.
#include "host.h"

#include <dirent.h>
#include <fcntl.h>
#include <sys/stat.h>
#include <time.h>
#include <unistd.h>

#include <chrono>
#include <cmath>
#include <deque>
#include <mutex>
#include <thread>
#include <vector>

#include <Adafruit_SSD1306.h>
#include <Adafruit_seesaw.h>
#include <Audio.h>
#include <SD.h>
#include <Wire.h>
#include <seesaw_neopixel.h>

#include "../../../src/defaults.h"
#include "../../../src/params.h"
#include "../../../src/pins.h"

void setup();
void loop();
void software_isr(); // AudioStream.cpp: one pass of the audio graph

// --- Interrupts ---
//
// One lock stands for "the audio interrupt can't run": the audio thread holds it while the graph
// updates, and __disable_irq() / AudioNoInterrupts() take it on the firmware's side. Teensy's
// __enable_irq() doesn't nest, but it's always paired here, so a per-thread depth is enough.

// Made on first use, since the audio library's global AudioConnections take it while they're
// constructed, and never destroyed, since they take it again as they disconnect at exit.
static std::mutex &irqLock()
{
  static std::mutex *lock = new std::mutex;
  return *lock;
}
static thread_local int irqDepth = 0;

void host_irq_disable()
{
  if (irqDepth++ == 0)
  {
    irqLock().lock();
  }
}

void host_irq_enable()
{
  if (irqDepth > 0 && --irqDepth == 0)
  {
    irqLock().unlock();
  }
}

uint32_t host_cycle_count()
{
  return static_cast<uint32_t>(clock_gettime_nsec_np(CLOCK_UPTIME_RAW) * 6 / 10);
}

// --- Time ---

static const auto startTime = std::chrono::steady_clock::now();

uint32_t millis()
{
  return static_cast<uint32_t>(
      std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::steady_clock::now() - startTime).count());
}

uint32_t micros()
{
  return static_cast<uint32_t>(
      std::chrono::duration_cast<std::chrono::microseconds>(std::chrono::steady_clock::now() - startTime).count());
}

void delay(uint32_t ms)
{
  std::this_thread::sleep_for(std::chrono::milliseconds(ms));
}

void delayMicroseconds(uint32_t us)
{
  std::this_thread::sleep_for(std::chrono::microseconds(us));
}

// --- Pins ---
//
// Every input pin floats high (the keys use pull-ups) until the panel holds it low. Analog pins
// read the panel's knob positions.

constexpr int NUM_PINS = 64;
static std::atomic<bool> pinHeldLow[NUM_PINS];
static std::atomic<float> analogLevel[NUM_PINS];
static unsigned int analogBits = 10;

void pinMode(uint8_t, uint8_t) {}
void digitalWrite(uint8_t, uint8_t) {}

int digitalRead(uint8_t pin)
{
  return (pin < NUM_PINS && pinHeldLow[pin]) ? LOW : HIGH;
}

int analogRead(uint8_t pin)
{
  const float level = pin < NUM_PINS ? analogLevel[pin].load() : 0.0f;
  return static_cast<int>(lroundf(level * ((1u << analogBits) - 1)));
}

void analogReadResolution(unsigned int bits)
{
  analogBits = constrain(bits, 1u, 16u);
}

// --- Misc ---

int32_t random(int32_t howbig)
{
  return howbig > 0 ? static_cast<int32_t>(arc4random_uniform(howbig)) : 0;
}

int32_t random(int32_t howsmall, int32_t howbig)
{
  return howsmall >= howbig ? howsmall : howsmall + random(howbig - howsmall);
}

void randomSeed(uint32_t) {}

char *dtostrf(double value, int width, unsigned int precision, char *buf)
{
  snprintf(buf, 64, "%*.*f", width, precision, value); // Arduino's takes no size either
  return buf;
}

// --- Serial: the terminal ---

HostSerial Serial;

static int stdinPeeked = -1;

static int readStdin()
{
  static bool nonBlocking = false;
  if (!nonBlocking)
  {
    fcntl(STDIN_FILENO, F_SETFL, fcntl(STDIN_FILENO, F_GETFL) | O_NONBLOCK);
    nonBlocking = true;
  }
  unsigned char c;
  return ::read(STDIN_FILENO, &c, 1) == 1 ? c : -1;
}

int HostSerial::available()
{
  if (stdinPeeked < 0)
  {
    stdinPeeked = readStdin();
  }
  return stdinPeeked >= 0 ? 1 : 0;
}

int HostSerial::read()
{
  const int c = peek();
  stdinPeeked = -1;
  return c;
}

int HostSerial::peek()
{
  available();
  return stdinPeeked;
}

size_t HostSerial::write(uint8_t b)
{
  return write(&b, 1);
}

size_t HostSerial::write(const uint8_t *buffer, size_t size)
{
  // The firmware ends lines with \r\n; a terminal only wants the \n.
  for (size_t i = 0; i < size; i++)
  {
    if (buffer[i] != '\r')
    {
      fputc(buffer[i], stdout);
    }
  }
  fflush(stdout);
  return size;
}

void HostSerial::flush()
{
  fflush(stdout);
}

// --- usbMIDI ---

HostMidi usbMIDI;
std::atomic<bool> host::followMidiControls{true};

static std::mutex midiInLock;
static std::deque<std::vector<uint8_t>> midiInQueue;
static void (*midiOut)(const uint8_t *, int) = nullptr;

// The synth sends its knobs as these CCs, S1-S4 then P1-P4 (controlMidiCCs in controls.cpp).
static const uint8_t controlMidiCCs[host::NUM_CONTROLS] = {5, 6, 7, 8, 1, 2, 3, 4};

void host::midiIn(const uint8_t *message, int length)
{
  if (length >= 3 && (message[0] & 0xF0) == 0xB0 && followMidiControls)
  {
    for (int i = 0; i < NUM_CONTROLS; i++)
    {
      if (message[1] == controlMidiCCs[i])
      {
        setControl(i, message[2] / 127.0f);
      }
    }
  }
  std::lock_guard<std::mutex> lock(midiInLock);
  midiInQueue.emplace_back(message, message + length);
}

void host::setMidiOut(void (*send)(const uint8_t *, int))
{
  midiOut = send;
}

bool HostMidi::read(uint8_t)
{
  std::vector<uint8_t> message;
  {
    std::lock_guard<std::mutex> lock(midiInLock);
    if (midiInQueue.empty())
    {
      return false;
    }
    message = std::move(midiInQueue.front());
    midiInQueue.pop_front();
  }
  if (message.empty() || message[0] < 0x80)
  {
    return true;
  }
  const uint8_t status = message[0];
  type_ = status < 0xF0 ? (status & 0xF0) : status;
  channel_ = status < 0xF0 ? (status & 0x0F) + 1 : 0;
  data1_ = message.size() > 1 ? message[1] : 0;
  data2_ = message.size() > 2 ? message[2] : 0;
  if (type_ == NoteOn && data2_ > 0 && noteOn_)
  {
    noteOn_(channel_, data1_, data2_);
  }
  else if ((type_ == NoteOff || (type_ == NoteOn && data2_ == 0)) && noteOff_)
  {
    noteOff_(channel_, data1_, data2_);
  }
  else if (type_ == ControlChange && controlChange_)
  {
    controlChange_(channel_, data1_, data2_);
  }
  return true;
}

static void sendMidi(uint8_t status, uint8_t channel, uint8_t data1, uint8_t data2)
{
  const uint8_t message[3] = {static_cast<uint8_t>(status | ((channel - 1) & 0x0F)), static_cast<uint8_t>(data1 & 0x7F),
                              static_cast<uint8_t>(data2 & 0x7F)};
  if (midiOut)
  {
    midiOut(message, 3);
  }
}

void HostMidi::sendNoteOn(uint8_t note, uint8_t velocity, uint8_t channel)
{
  sendMidi(NoteOn, channel, note, velocity);
}

void HostMidi::sendNoteOff(uint8_t note, uint8_t velocity, uint8_t channel)
{
  sendMidi(NoteOff, channel, note, velocity);
}

void HostMidi::sendControlChange(uint8_t control, uint8_t value, uint8_t channel)
{
  sendMidi(ControlChange, channel, control, value);
}

// --- I2C ---

TwoWire Wire, Wire1, Wire2;

uint8_t TwoWire::endTransmission(bool)
{
  constexpr uint8_t OLED = 0x3D, ENCODER = 0x36;
  return (address_ == OLED || address_ == ENCODER) ? 0 : 2; // 2: no acknowledgement
}

// --- SD card ---

SDClass SD;
static std::string sdRoot = ".";

void host::setSdRoot(const std::string &path)
{
  sdRoot = path;
}

static std::string sdPath(const char *path)
{
  return sdRoot + (path[0] == '/' ? "" : "/") + path;
}

struct File::Impl
{
  FILE *fp = nullptr;
  DIR *dir = nullptr;
  std::string path;
  std::string name;

  ~Impl()
  {
    if (fp)
    {
      fclose(fp);
    }
    if (dir)
    {
      closedir(dir);
    }
  }
};

bool SDClass::begin(uint8_t)
{
  ::mkdir(sdRoot.c_str(), 0755);
  struct stat st;
  return stat(sdRoot.c_str(), &st) == 0 && S_ISDIR(st.st_mode);
}

File SDClass::open(const char *path, uint8_t mode)
{
  auto impl = std::make_shared<File::Impl>();
  impl->path = sdPath(path);
  const char *slash = strrchr(path, '/');
  impl->name = slash ? slash + 1 : path;
  struct stat st;
  if (stat(impl->path.c_str(), &st) == 0 && S_ISDIR(st.st_mode))
  {
    impl->dir = opendir(impl->path.c_str());
    return impl->dir ? File(impl) : File();
  }
  // FILE_WRITE appends, creating the file if needed, as on the Teensy.
  impl->fp = fopen(impl->path.c_str(), mode == FILE_READ ? "rb" : (mode == FILE_WRITE ? "a+b" : "w+b"));
  return impl->fp ? File(impl) : File();
}

bool SDClass::exists(const char *path)
{
  struct stat st;
  return stat(sdPath(path).c_str(), &st) == 0;
}

bool SDClass::mkdir(const char *path)
{
  return ::mkdir(sdPath(path).c_str(), 0755) == 0;
}

bool SDClass::remove(const char *path)
{
  return ::unlink(sdPath(path).c_str()) == 0;
}

bool SDClass::rename(const char *from, const char *to)
{
  return ::rename(sdPath(from).c_str(), sdPath(to).c_str()) == 0;
}

bool SDClass::rmdir(const char *path)
{
  return ::rmdir(sdPath(path).c_str()) == 0;
}

int File::available()
{
  if (!impl_ || !impl_->fp)
  {
    return 0;
  }
  const long here = ftell(impl_->fp);
  fseek(impl_->fp, 0, SEEK_END);
  const long end = ftell(impl_->fp);
  fseek(impl_->fp, here, SEEK_SET);
  return static_cast<int>(end - here);
}

int File::read()
{
  return (impl_ && impl_->fp) ? fgetc(impl_->fp) : -1;
}

int File::peek()
{
  if (!impl_ || !impl_->fp)
  {
    return -1;
  }
  const int c = fgetc(impl_->fp);
  if (c != EOF)
  {
    ungetc(c, impl_->fp);
  }
  return c;
}

size_t File::write(uint8_t b)
{
  return write(&b, 1);
}

size_t File::write(const uint8_t *buffer, size_t size)
{
  return (impl_ && impl_->fp) ? fwrite(buffer, 1, size, impl_->fp) : 0;
}

void File::flush()
{
  if (impl_ && impl_->fp)
  {
    fflush(impl_->fp);
  }
}

void File::close()
{
  impl_.reset();
}

const char *File::name() const
{
  return impl_ ? impl_->name.c_str() : "";
}

bool File::isDirectory() const
{
  return impl_ && impl_->dir;
}

uint64_t File::size() const
{
  struct stat st;
  return (impl_ && stat(impl_->path.c_str(), &st) == 0) ? st.st_size : 0;
}

File File::openNextFile(uint8_t mode)
{
  if (!impl_ || !impl_->dir)
  {
    return File();
  }
  while (dirent *entry = readdir(impl_->dir))
  {
    // Skips ".", ".." and the Mac's own hidden files (.DS_Store), which a real card wouldn't have.
    if (entry->d_name[0] != '.')
    {
      const std::string relative = impl_->path.substr(sdRoot.size()) + "/" + entry->d_name;
      return SD.open(relative.c_str(), mode);
    }
  }
  return File();
}

void File::rewindDirectory()
{
  if (impl_ && impl_->dir)
  {
    rewinddir(impl_->dir);
  }
}

// --- OLED ---

static std::mutex screenLock;
static std::vector<uint8_t> shownBuffer; // the SSD1306's page-ordered buffer, as last displayed
static bool shownDimmed = false;

Adafruit_SSD1306::Adafruit_SSD1306(uint8_t w, uint8_t h, TwoWire *, int8_t, uint32_t, uint32_t)
    : Adafruit_GFX(w, h)
{
}

Adafruit_SSD1306::~Adafruit_SSD1306()
{
  free(buffer);
}

bool Adafruit_SSD1306::begin(uint8_t, uint8_t, bool, bool)
{
  if (!buffer)
  {
    buffer = static_cast<uint8_t *>(malloc(WIDTH * ((HEIGHT + 7) / 8)));
  }
  clearDisplay();
  return buffer != nullptr;
}

void Adafruit_SSD1306::clearDisplay()
{
  memset(buffer, 0, WIDTH * ((HEIGHT + 7) / 8));
}

// As the real driver does, rotation swaps and flips coordinates into the panel's own.
void Adafruit_SSD1306::drawPixel(int16_t x, int16_t y, uint16_t color)
{
  if (x < 0 || x >= width() || y < 0 || y >= height())
  {
    return;
  }
  switch (getRotation())
  {
  case 1:
    std::swap(x, y);
    x = WIDTH - x - 1;
    break;
  case 2:
    x = WIDTH - x - 1;
    y = HEIGHT - y - 1;
    break;
  case 3:
    std::swap(x, y);
    y = HEIGHT - y - 1;
    break;
  }
  uint8_t &byte = buffer[x + (y / 8) * WIDTH];
  const uint8_t bit = 1 << (y & 7);
  switch (color)
  {
  case SSD1306_WHITE:
    byte |= bit;
    break;
  case SSD1306_BLACK:
    byte &= ~bit;
    break;
  case SSD1306_INVERSE:
    byte ^= bit;
    break;
  }
}

bool Adafruit_SSD1306::getPixel(int16_t x, int16_t y)
{
  return x >= 0 && x < WIDTH && y >= 0 && y < HEIGHT && (buffer[x + (y / 8) * WIDTH] & (1 << (y & 7)));
}

void Adafruit_SSD1306::invertDisplay(bool i)
{
  inverted = i;
}

void Adafruit_SSD1306::dim(bool d)
{
  dimmed = d;
}

void Adafruit_SSD1306::display()
{
  std::lock_guard<std::mutex> lock(screenLock);
  shownBuffer.assign(buffer, buffer + WIDTH * ((HEIGHT + 7) / 8));
  if (inverted)
  {
    for (uint8_t &b : shownBuffer)
    {
      b = ~b;
    }
  }
  shownDimmed = dimmed;
}

bool host::screen(uint8_t pixels[SCREEN_WIDTH * SCREEN_HEIGHT], bool &dimmed)
{
  std::lock_guard<std::mutex> lock(screenLock);
  if (shownBuffer.empty())
  {
    return false;
  }
  for (int y = 0; y < SCREEN_HEIGHT; y++)
  {
    for (int x = 0; x < SCREEN_WIDTH; x++)
    {
      pixels[y * SCREEN_WIDTH + x] = (shownBuffer[x + (y / 8) * SCREEN_WIDTH] >> (y & 7)) & 1;
    }
  }
  dimmed = shownDimmed;
  return true;
}

// --- Encoder ---

static std::atomic<int32_t> encoderPosition{0};
static std::atomic<bool> encoderPressed{false};
static std::atomic<uint32_t> encoderLedColor{0};

bool Adafruit_seesaw::digitalRead(uint8_t pin)
{
  return pin == ENCODER_SWITCH_PIN ? !encoderPressed : true; // the switch pulls low
}

int32_t Adafruit_seesaw::getEncoderPosition(uint8_t)
{
  return encoderPosition;
}

int32_t Adafruit_seesaw::getEncoderDelta(uint8_t)
{
  static int32_t last = 0;
  const int32_t now = encoderPosition;
  const int32_t delta = now - last;
  last = now;
  return delta;
}

void Adafruit_seesaw::setEncoderPosition(int32_t pos, uint8_t)
{
  encoderPosition = pos;
}

void seesaw_NeoPixel::show()
{
  encoderLedColor = color_;
}

void host::turnEncoder(int detents)
{
  encoderPosition += detents;
}

void host::setEncoderPressed(bool pressed)
{
  encoderPressed = pressed;
}

uint32_t host::encoderLed()
{
  return encoderLedColor;
}

// --- Keys and knobs ---

void host::setKeyDown(int key, bool down)
{
  if (key >= 0 && key < NUM_KEYS)
  {
    pinHeldLow[keyPins[key]] = down;
  }
}

void host::setControl(int control, float value)
{
  if (control >= 0 && control < NUM_CONTROLS)
  {
    analogLevel[controlPins[control]] = constrain(value, 0.0f, 1.0f);
  }
}

float host::control(int control)
{
  return (control >= 0 && control < NUM_CONTROLS) ? analogLevel[controlPins[control]].load() : 0.0f;
}

int host::keyNote(int key)
{
  return MIDI_FIRST_NOTE + key;
}

int host::keyPin(int key)
{
  return keyPins[key];
}

int host::controlPin(int control)
{
  return controlPins[control];
}

std::string host::controlLabel(int control)
{
  const int param = controlParam[control];
  if (param < 0 || param >= NUM_PARAMS)
  {
    return "";
  }
  const ParamDef &def = paramDefs[param];
  return control < NUM_CONTROLS / 2 ? def.sliderName : def.potName;
}

// --- Audio ---

static int16_t i2sBlock[2][AUDIO_BLOCK_SAMPLES];

AudioOutputI2S::AudioOutputI2S() : AudioStream(2, inputQueueArray)
{
  update_setup(); // this output drives the audio updates, as the real one does
}

void AudioOutputI2S::update()
{
  for (int ch = 0; ch < 2; ch++)
  {
    audio_block_t *block = receiveReadOnly(ch);
    if (block)
    {
      memcpy(i2sBlock[ch], block->data, sizeof(i2sBlock[ch]));
      release(block);
    }
    else
    {
      memset(i2sBlock[ch], 0, sizeof(i2sBlock[ch]));
    }
  }
}

void AudioOutputUSB::update()
{
  for (int ch = 0; ch < 2; ch++)
  {
    if (audio_block_t *block = receiveReadOnly(ch))
    {
      release(block);
    }
  }
}

// The codec's gains, as linear multipliers. The DAC's moves toward its target when ramping.
static std::atomic<float> headphoneGain{1.0f};
static std::atomic<float> dacGainTarget{1.0f};
static std::atomic<bool> dacRamp{false};
static std::atomic<float> outputPeak{0.0f};

static float dbToGain(float db)
{
  return powf(10.0f, db / 20.0f);
}

bool AudioControlSGTL5000::volume(float n)
{
  // volumeInteger(n * 129 + 0.499): register 0x80 - that, where 0x18 is 0dB and each step is 0.5dB.
  const unsigned int steps = static_cast<unsigned int>(n * 129 + 0.499f);
  if (steps == 0)
  {
    headphoneGain = 0.0f;
    return true;
  }
  const int reg = steps > 0x80 ? 0 : 0x80 - static_cast<int>(steps);
  headphoneGain = dbToGain((0x18 - reg) * 0.5f);
  return true;
}

unsigned short AudioControlSGTL5000::dacVolume(float n)
{
  // calcVol(n, 0xC0): register 0xFC - that, where 0x3C is 0dB and each step down is 0.5dB; 0 mutes.
  float m = n * 0xC0 + 0.499f;
  if (static_cast<unsigned char>(m) > 0xC0)
  {
    m = 0xC0;
  }
  const int steps = static_cast<unsigned char>(m);
  dacGainTarget = n > 0 ? dbToGain(-(0xC0 - steps) * 0.5f) : 0.0f;
  return 0;
}

bool AudioControlSGTL5000::dacVolumeRamp()
{
  dacRamp = true;
  return true;
}

bool AudioControlSGTL5000::dacVolumeRampDisable()
{
  dacRamp = false;
  return true;
}

bool AudioControlSGTL5000::muteHeadphone()
{
  headphoneGain = 0.0f;
  return true;
}

bool AudioControlSGTL5000::unmuteHeadphone()
{
  return volume(0.8f);
}

void host::renderAudio(float *out, int frames)
{
  static int position = AUDIO_BLOCK_SAMPLES;
  static float dacGain = 1.0f;
  // The SGTL5000's ramp takes about 0.5dB a sample period of steps; a few milliseconds is close.
  const float rampCoeff = 1.0f - expf(-1.0f / (0.005f * SAMPLE_RATE));
  float peak = 0.0f;
  for (int i = 0; i < frames; i++)
  {
    if (position == AUDIO_BLOCK_SAMPLES)
    {
      host_irq_disable();
      software_isr();
      host_irq_enable();
      position = 0;
    }
    const float target = dacGainTarget;
    dacGain = dacRamp ? dacGain + (target - dacGain) * rampCoeff : target;
    const float gain = dacGain * headphoneGain / 32768.0f;
    for (int ch = 0; ch < 2; ch++)
    {
      const float sample = i2sBlock[ch][position] * gain;
      peak = std::max(peak, fabsf(sample));
      out[i * 2 + ch] = constrain(sample, -1.0f, 1.0f);
    }
    position++;
  }
  float previous = outputPeak;
  while (peak > previous && !outputPeak.compare_exchange_weak(previous, peak))
  {
  }
}

float host::takeOutputPeak()
{
  return outputPeak.exchange(0.0f);
}

// --- Firmware ---

void host::runFirmware(const std::atomic<bool> &running)
{
  // The panel has no volume knob, so it rests where the default volume would be.
  analogLevel[VOLUME_KNOB_PIN] = paramDefs[VOLUME_KNOB_PARAM].defaultValue;
  setup();
  while (running)
  {
    loop();
  }
}
