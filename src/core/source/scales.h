#ifndef _SCALES_H_
#define _SCALES_H_

#include <inttypes.h>

const uint8_t MIN_SCALE = 0;
const uint8_t MAX_SCALE = 38;

uint8_t isInScale(uint8_t note, uint8_t root, uint8_t scale);

const uint16_t scaleDef[] = {
    0xFFF, // 0
    0x5AD, // 1 minor
    0xAB5, // 2 major
    0x6AD, // 3
    0xAD5, // 4
    0x5D5, // 5
    0x56B, // 6
    0x5AB, // 7
    0x5B3, // 8
    0x6B5, // 9
    0xAAD, // 10
    0x9AD, // 11
    0xBB5, // 12
    0x6BD, // 13
    0xEB5, // 14
    0x4E9, // 15
    0x29D, // 16
    0x4A9, // 17
    0x295, // 18
    0x9CD, // 19
    0x6CD, // 20
    0xAD3, // 21
    0x5AB, // 22
    0x555, // 23
    0xB6D, // 24
    0x55B, // 25
    0x18D, // 26
    0x4A3, // 27
    0x2A5, // 28
    0x463, // 29
    0xB6D, // 30
    0x28D, // 31
    0x6D5, // 32
    0x9B3, // 33
    0x5B1, // 34
    0x9CD, // 35
    0xAAB, // 36
    0x9AB, // 37
    0xD53, // 38
};

const char* const scaleNames[MAX_SCALE + 1] = {
    "Chromatic", "Minor",     "Major",     "Dorian",    "Lyd Maj",   "Lyd Min",   "Locrian",
    "Phrygian ", "PhrygDom",  "Mixlydian", "Melo Min",  "Harm Min",  "BeBopMaj",  "BeBopDor",
    "BeBopMix",  "Blues Min", "Blues Maj", "Penta Min", "Penta Maj", "Hung Min",  "Ukrainian",
    "Marva",     "Todi",      "Wholetone", "Dim",       "SLocrian",  "Hirajoshi", "In Sen",
    "Yo",        "Iwato",     "WholeHalf", "Kumoi",     "Overtone",  "DoubHarm",  "Indian",
    "GypsyMin",  "NeapoMaj",  "NeapoMin",  "Enigmatic",
};

const char* const allNotes[128] = {
    "C0",  "C#0", "D0",  "D#0", "E0",   "F0",  "F#0",  "G0",  "G#0", "A0",   "A#0", "B0",  "C1",
    "C#1", "D1",  "D#1", "E1",  "F1",   "F#1", "G1",   "G#1", "A1",  "A#1",  "B1",  "C2",  "C#2",
    "D2",  "D#2", "E2",  "F2",  "F#2",  "G2",  "G#2",  "A2",  "A#2", "B2",   "C3",  "C#3", "D3",
    "D#3", "E3",  "F3",  "F#3", "G3",   "G#3", "A3",   "A#3", "B3",  "C4",   "C#4", "D4",  "D#4",
    "E4",  "F4",  "F#4", "G4",  "G#4",  "A4",  "A#4",  "B4",  "C5",  "C#5",  "D5",  "D#5", "E5",
    "F5",  "F#5", "G5",  "G#5", "A5",   "A#5", "B5",   "C6",  "C#6", "D6",   "D#6", "E6",  "F6",
    "F#6", "G6",  "G#6", "A6",  "A#6",  "B6",  "C7",   "C#7", "D7",  "D#7",  "E7",  "F7",  "F#7",
    "G7",  "G#7", "A7",  "A#7", "B7",   "C8",  "C#8",  "D8",  "D#8", "E8",   "F8",  "F#8", "G8",
    "G#8", "A8",  "A#8", "B8",  "C9",   "C#9", "D9",   "D#9", "E9",  "F9",   "F#9", "G9",  "G#9",
    "A9",  "A#9", "B9",  "C10", "C#10", "D10", "D#10", "E10", "F10", "F#10", "G10"
};

#endif
