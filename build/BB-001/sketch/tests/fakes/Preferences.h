#line 1 "/home/deepdevjose/Downloads/BeetleBot_IoT_Fleet/tests/fakes/Preferences.h"
#pragma once
#include <cstdint>
#include <cstring>
#include <cstddef>
inline unsigned fakeNvsWrites = 0;
inline uint8_t fakeStoredSymbol = 255;
inline uint8_t fakeStoredIdentity = 0;
inline uint8_t fakeServoCalibration[20] = {};
inline size_t fakeServoCalibrationSize = 0;
inline bool fakeServoSaveFails = false;
struct Preferences {
    bool identity = false;
    bool servo = false;
    bool begin(const char *name, bool) { identity = !strcmp(name,"bfcs-id"); servo = !strcmp(name,"bfcs-servo"); return true; }
    size_t getBytesLength(const char *) { return servo ? fakeServoCalibrationSize : 0; }
    size_t getBytes(const char *, void* out, size_t size) {
        if (!servo || size != fakeServoCalibrationSize) return 0;
        memcpy(out, fakeServoCalibration, size);return size;
    }
    size_t putBytes(const char *, const void* value, size_t size) {
        if (!servo || size > sizeof(fakeServoCalibration) || fakeServoSaveFails) return 0;
        memcpy(fakeServoCalibration,value,size);fakeServoCalibrationSize=size;return size;
    }
    uint8_t getUChar(const char *, uint8_t fallback) {
        if (identity) return fakeStoredIdentity ? fakeStoredIdentity : fallback;
        return fakeStoredSymbol == 255 ? fallback : fakeStoredSymbol;
    }
    size_t putUChar(const char *, uint8_t value) { if (identity) fakeStoredIdentity=value; else {fakeStoredSymbol = value; ++fakeNvsWrites;} return 1; }
    void end() {}
};
