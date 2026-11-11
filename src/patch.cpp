#include "patch.h"

#include <SD.h>

constexpr const char *PATCH_DIR = "/patches";
// Values are stored in real units (see ParamDef::toUnits). Version 1 stored normalized 0-1
// values and is no longer read.
constexpr int PATCH_FORMAT_VERSION = 2;

bool sdReady = false;

bool patchesBegin()
{
  sdReady = SD.begin(BUILTIN_SDCARD);
  if (!sdReady)
  {
    Serial.println("No SD card; patches are disabled");
    return false;
  }

  if (!SD.exists(PATCH_DIR))
  {
    SD.mkdir(PATCH_DIR);
  }
  Serial.println("SD card ready");
  return true;
}

bool patchesReady()
{
  return sdReady;
}

void patchDefaults(Patch &patch)
{
  for (int i = 0; i < NUM_PARAMS; ++i)
  {
    patch.paramValues[i] = paramDefs[i].defaultValue;
  }
  for (int i = 0; i < NUM_CONTROLS; ++i)
  {
    patch.controlParam[i] = defaultControlParam[i];
  }
  patch.wave[0] = '\0';
  for (int i = 0; i < NUM_LFO_TARGETS; ++i)
  {
    patch.lfoTargets[i] = defaultLfoTargets[i];
  }
}

void patchSlotName(char *buf, size_t len, int slot)
{
  snprintf(buf, len, "%02d", slot);
}

void patchPath(char *buf, size_t len, const char *name, const char *extension)
{
  snprintf(buf, len, "%s/%s.%s", PATCH_DIR, name, extension);
}

int paramFromKey(const char *key)
{
  for (int i = 0; i < NUM_PARAMS; ++i)
  {
    if (strcmp(paramDefs[i].key, key) == 0)
    {
      return i;
    }
  }
  return -1;
}

int controlFromName(const char *name)
{
  for (int i = 0; i < NUM_CONTROLS; ++i)
  {
    if (strcmp(controlNames[i], name) == 0)
    {
      return i;
    }
  }
  return -1;
}

bool savePatch(const char *name, const Patch &patch)
{
  if (!sdReady)
  {
    return false;
  }

  char path[40];
  char tempPath[40];
  patchPath(path, sizeof(path), name, "txt");
  patchPath(tempPath, sizeof(tempPath), name, "tmp");

  SD.remove(tempPath);
  File file = SD.open(tempPath, FILE_WRITE);
  if (!file)
  {
    return false;
  }

  file.println("# synth-101 patch");
  file.printf("version=%d\n", PATCH_FORMAT_VERSION);
  if (patch.wave[0] != '\0')
  {
    file.printf("wave=%s\n", patch.wave);
  }
  for (int i = 0; i < NUM_PARAMS; ++i)
  {
    if (!paramDefs[i].inPatches)
    {
      continue;
    }
    file.print(paramDefs[i].key);
    file.print('=');
    file.println(paramDefs[i].toUnits(patch.paramValues[i]), 4);
  }
  for (int i = 0; i < NUM_CONTROLS; ++i)
  {
    file.printf("knob.%s=%s\n", controlNames[i], paramDefs[patch.controlParam[i]].key);
  }
  for (int i = 0; i < NUM_LFO_TARGETS; ++i)
  {
    file.printf("lfo.target%d=%s\n", i + 1, lfoDestDefs[patch.lfoTargets[i]].key);
  }
  file.close();

  // FAT can't rename over an existing file.
  SD.remove(path);
  return SD.rename(tempPath, path);
}

bool layoutIsValid(const int layout[NUM_CONTROLS])
{
  for (int i = 0; i < NUM_CONTROLS; ++i)
  {
    if (layout[i] < 0 || layout[i] >= NUM_PARAMS)
    {
      return false;
    }
    for (int j = i + 1; j < NUM_CONTROLS; ++j)
    {
      if (layout[i] == layout[j])
      {
        return false;
      }
    }
  }
  return true;
}

// Opens the patch, or the temp file a save was interrupted after writing.
File openPatchFile(const char *name)
{
  char path[40];
  patchPath(path, sizeof(path), name, "txt");
  if (SD.exists(path))
  {
    return SD.open(path, FILE_READ);
  }
  patchPath(path, sizeof(path), name, "tmp");
  return SD.open(path, FILE_READ);
}

bool loadPatch(const char *name, Patch &patch)
{
  patchDefaults(patch);
  if (!sdReady)
  {
    return false;
  }

  File file = openPatchFile(name);
  if (!file)
  {
    return false;
  }

  char line[64];
  while (file.available())
  {
    const size_t length = file.readBytesUntil('\n', line, sizeof(line) - 1);
    line[length] = '\0';
    char *end = strchr(line, '\r');
    if (end)
    {
      *end = '\0';
    }

    char *equals = strchr(line, '=');
    if (line[0] == '#' || equals == nullptr)
    {
      continue;
    }
    *equals = '\0';
    const char *key = line;
    const char *value = equals + 1;

    if (strcmp(key, "version") == 0)
    {
      // Written before any params, so an old file is turned away before it sets anything.
      if (atoi(value) < PATCH_FORMAT_VERSION)
      {
        Serial.printf("%s is an old patch format; not loading it\n", name);
        file.close();
        patchDefaults(patch);
        return false;
      }
    }
    else if (strcmp(key, "wave") == 0)
    {
      strlcpy(patch.wave, value, sizeof(patch.wave));
    }
    else if (strncmp(key, "lfo.target", 10) == 0)
    {
      // "lfo.target1=cutoff"; anything unknown means none.
      const int slot = atoi(key + 10) - 1;
      if (slot >= 0 && slot < NUM_LFO_TARGETS)
      {
        patch.lfoTargets[slot] = lfoDestFromKey(value);
      }
    }
    else if (strncmp(key, "knob.", 5) == 0)
    {
      const int control = controlFromName(key + 5);
      if (control >= 0)
      {
        patch.controlParam[control] = paramFromKey(value);
      }
    }
    else
    {
      const int param = paramFromKey(key);
      if (param >= 0 && paramDefs[param].inPatches)
      {
        patch.paramValues[param] = constrain(paramDefs[param].fromUnits(strtof(value, nullptr)), 0.0f, 1.0f);
      }
    }
  }
  file.close();

  if (!layoutIsValid(patch.controlParam))
  {
    for (int i = 0; i < NUM_CONTROLS; ++i)
    {
      patch.controlParam[i] = defaultControlParam[i];
    }
  }
  return true;
}

bool dumpPatch(const char *name, Print &out)
{
  if (!sdReady)
  {
    return false;
  }

  File file = openPatchFile(name);
  if (!file)
  {
    return false;
  }
  while (file.available())
  {
    out.write(file.read());
  }
  file.close();
  return true;
}

void listSavedSlots(bool saved[NUM_PATCH_SLOTS + 1])
{
  for (int i = 0; i <= NUM_PATCH_SLOTS; ++i)
  {
    saved[i] = false;
  }
  if (!sdReady)
  {
    return;
  }

  // Slot files are "NN.txt", or "NN.tmp" if a save was cut short.
  File dir = SD.open(PATCH_DIR);
  while (File entry = dir.openNextFile())
  {
    const char *name = entry.name();
    if (isdigit(name[0]) && isdigit(name[1]) && name[2] == '.')
    {
      const int slot = (name[0] - '0') * 10 + (name[1] - '0');
      if (slot >= 1 && slot <= NUM_PATCH_SLOTS)
      {
        saved[slot] = true;
      }
    }
    entry.close();
  }
  dir.close();
}

void listPatches(Print &out)
{
  if (!sdReady)
  {
    out.println("No SD card");
    return;
  }

  File dir = SD.open(PATCH_DIR);
  while (File entry = dir.openNextFile())
  {
    out.println(entry.name());
    entry.close();
  }
  dir.close();
}
