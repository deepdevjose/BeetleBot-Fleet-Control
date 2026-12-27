#line 1 "/home/deepdevjose/Downloads/BeetleBot_IoT_Fleet/tests/fakes/esp_system.h"
#pragma once
#include <cstddef>
#include <cstdint>
inline void esp_fill_random(void* ptr,size_t n){static uint32_t counter=12345;auto* out=static_cast<uint8_t*>(ptr);for(size_t i=0;i<n;++i){counter=counter*1664525+1013904223;out[i]=counter>>24;}}
