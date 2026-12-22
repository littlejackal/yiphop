#ifndef _MTCHORDSDEFS_H_
#define _MTCHORDSDEFS_H_

#include <inttypes.h>
const uint8_t MIN_CHORD = 0;
const uint8_t MAX_CHORD = 67;
const uint8_t CHORD_FOR_MAX = 15; // number of significant bits in chordDef

const uint16_t chordDef[] = {
    0x0001, // 0
    0x0085, // 1
    0x0105, // 2
    0x0049, // 3
    0x0089, // 4
    0x0091, // 5
    0x0111, // 6
    0x00A1, // 7
    0x0421, // 8
    0x1021, // 9
    0x00C1, // 10
    0x1081, // 11
    0x4081, // 12
    0x0285, // 13
    0x0485, // 14
    0x0885, // 15
    0x0249, // 16
    0x0449, // 17
    0x0189, // 18
    0x0289, // 19
    0x0489, // 20
    0x0889, // 21
    0x0291, // 22
    0x0491, // 23
    0x0891, // 24
    0x0311, // 25
    0x0511, // 26
    0x0911, // 27
    0x04A1, // 28
    0x08A1, // 29
    0x0109, // 30 major, 1st inversion
    0x0221, // 31 major, 2nd inversion
    0x0211, // 32 minor, 1st inversion
    0x0121, // 33 minor, 2nd inversion
    0x0231, // 34 maj7, 2nd inversion
    0x0123, // 35 maj7, 3rd inversion
    0x0129, // 36 min7, 2nd inversion
    0x0225, // 37 min7, 3rd inversion
    0x0149, // 38 dom7, 1st inversion
    0x0229, // 39 dom7, 2nd inversion
    0x0245, // 40 dom7, 3rd inversion
    0x0209, // 41 diminished, 1st inversion
    0x0241, // 42 diminished, 2nd inversion
    0x0441, // 43 sus2#5, 1st inversion
    0x0051, // 44 sus2#5, 2nd inversion
    0x0043, // 45 sus#4, 1st inversion
    0x0821, // 46 sus#4, 2nd inversion
    0x0251, // 47 m7b5, 2nd inversion
    0x0125, // 48 m7b5, 3rd inversion
    0x0131, // 49 mMaj7, 2nd inversion
    0x0113, // 50 mMaj7, 3rd inversion
    0x0151, // 51 aug7, 1st inversion
    0x0115, // 52 aug7, 2nd inversion
    0x0445, // 53 aug7, 3rd inversion
    0x0191, // 54 augMaj7, 1st inversion
    0x0119, // 55 augMaj7, 2nd inversion
    0x0223, // 56 augMaj7, 3rd inversion
    0x00A5, // 57 7sus4, 1st inversion
    0x0429, // 58 7sus4, 2nd inversion
    0x0521, // 59 sus2b7, 1st inversion
    0x00A9, // 60 sus2b7, 2nd inversion
    0x0215, // 61 sus2b7, 3rd inversion
    0x0621, // 62 sus2maj7, 1st inversion
    0x00B1, // 63 sus2maj7, 2nd inversion
    0x010B, // 64 sus2maj7, 3rd inversion
    0x00C5, // 65 sus4maj7, 1st inversion
    0x0431, // 66 sus4maj7, 2nd inversion
    0x0143, // 67 sus4maj7, 3rd inversion
};
const char chordDefName[MAX_CHORD + 1][4] = {
    "---", " 27", " 28", " 36", " 37", " 47", " 48", " 57", " 5A", " 5C", " 67", " 7C",
    " 7E", "279", "27A", "27B", "369", "36A", "378", "379", "37A", "37B", "479", "47A",
    "47B", "489", "48A", "48B", "57A", "57B", " 38", " 59", " 49", " 58", "459", "158",
    "358", "259", "368", "359", "269", " 39", " 69", " 6A", " 46", " 16", " 5B", "469",
    "258", "458", "148", "468", "248", "26A", "478", "348", "159", "257", "35A", "58A",
    "357", "249", "59A", "457", "138", "267", "45A", "168",
};

#endif
