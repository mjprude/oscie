#include "serial_commands.h"

#include <Audio.h>

#include "menu.h"
#include "midi.h"
#include "patch.h"
#include "screen.h"

// "3" -> "03", "last" -> LAST_USED_PATCH. Returns false for anything else.
bool patchNameFromArg(const char *arg, char *name, size_t len)
{
  if (strcmp(arg, "last") == 0)
  {
    strlcpy(name, LAST_USED_PATCH, len);
    return true;
  }
  const int slot = atoi(arg);
  if (slot < 1 || slot > NUM_PATCH_SLOTS)
  {
    return false;
  }
  patchSlotName(name, len, slot);
  return true;
}

void runSerialCommand(char *line)
{
  char *arg = strchr(line, ' ');
  if (arg)
  {
    *arg++ = '\0';
  }

  if (strcmp(line, "ls") == 0)
  {
    listPatches(Serial);
    return;
  }

  if (strcmp(line, "midi") == 0)
  {
    setMidiLogging(!midiLogging());
    Serial.println(midiLogging() ? "Logging MIDI in" : "Stopped logging MIDI in");
    return;
  }

  if (strcmp(line, "cpu") == 0)
  {
    Serial.printf("Audio CPU %.1f%% (max %.1f%%), blocks %d (max %d)\n", AudioProcessorUsage(),
                  AudioProcessorUsageMax(), AudioMemoryUsage(), AudioMemoryUsageMax());
    return;
  }

  char name[16];
  if (arg == nullptr || !patchNameFromArg(arg, name, sizeof(name)))
  {
    Serial.println("Commands: save N, load N, dump N (N is 1-99 or last), ls, cpu, midi");
    return;
  }

  Patch patch;
  if (strcmp(line, "save") == 0)
  {
    capturePatch(patch);
    Serial.println(savePatch(name, patch) ? "Saved" : "Save failed");
  }
  else if (strcmp(line, "load") == 0)
  {
    if (loadPatch(name, patch))
    {
      closeMenu();
      applyPatch(patch);
      screenShowControlsFor(PATCH_CONTROLS_MS);
      Serial.println("Loaded");
    }
    else
    {
      Serial.println("Load failed");
    }
  }
  else if (strcmp(line, "dump") == 0)
  {
    if (!dumpPatch(name, Serial))
    {
      Serial.println("Dump failed");
    }
  }
  else
  {
    Serial.println("Commands: save N, load N, dump N (N is 1-99 or last), ls, cpu, midi");
  }
}

void pollSerialCommands()
{
  static char line[32];
  static size_t length = 0;
  while (Serial.available() > 0)
  {
    const char c = Serial.read();
    if (c == '\n' || c == '\r')
    {
      if (length > 0)
      {
        line[length] = '\0';
        runSerialCommand(line);
        length = 0;
      }
    }
    else if (length < sizeof(line) - 1)
    {
      line[length++] = c;
    }
  }
}
