#pragma once

#include <Arduino.h>

#include "params.h"

// Everything a patch restores. Saved as a text file of key=value lines on the SD card.
// Params with inPatches false are neither saved nor restored.
struct Patch
{
  float paramValues[NUM_PARAMS];
  int controlParam[NUM_CONTROLS];
  char wave[24]; // "Primary+Osc2" shape names, or empty for the default combo
  int lfoTargets[NUM_LFOS][NUM_LFO_TARGETS]; // LfoDest
  int lfoShapes[NUM_LFOS];                    // LfoShape
  int driveType;                             // DriveType
};

constexpr int NUM_PATCH_SLOTS = 99;
constexpr const char *LAST_USED_PATCH = "last_used";

// Mounts the built-in SD card. Returns false if there's no usable card; the other calls then fail.
bool patchesBegin();

bool patchesReady();

// Default values, default knob layout, default wave combo.
void patchDefaults(Patch &patch);

// name is a slot like "03" or LAST_USED_PATCH. Writes to a temp file first, so a power cut
// mid-save leaves the old patch in place.
bool savePatch(const char *name, const Patch &patch);

// Starts from the defaults and applies what the file has. Unknown keys are skipped. A knob layout
// that names a missing param or puts two knobs on one param falls back to the default layout.
bool loadPatch(const char *name, Patch &patch);

// Prints a patch file as-is.
bool dumpPatch(const char *name, Print &out);

// Sets saved[slot] for each numbered slot that has a patch. saved[0] is unused.
void listSavedSlots(bool saved[NUM_PATCH_SLOTS + 1]);

// Prints the names of the saved patches.
void listPatches(Print &out);

void patchSlotName(char *buf, size_t len, int slot);

// How long the layout shows after a patch loads, and at startup.
constexpr uint32_t PATCH_LAYOUT_MS = 5000;

// The current sound (params, knob layout, wave pair, LFO targets and waves, drive type) as a
// patch, and back, with or without its knob layout. Applying one leaves every knob needing pickup,
// since the knobs stay where they physically are.
void capturePatch(Patch &patch);
void applyPatch(const Patch &patch, bool withLayout = true);

// last_used is the current sound, saved a few seconds after it stops changing and loaded at
// startup. Call restoreLastUsed() once after patchesBegin(), and updateLastUsed() every loop.
void restoreLastUsed();
void updateLastUsed();

// settings.txt holds the instrument's own settings, which no patch changes: the tempo, what the
// LED shows, mono out, velocity and the clock mode. It's saved a few seconds after a change and loaded at
// startup. Call restoreSettings() once after
// patchesBegin(), and updateSettings() every loop.
void restoreSettings();
void updateSettings();
