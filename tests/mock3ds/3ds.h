#ifndef MOCK_3DS_H
#define MOCK_3DS_H
#include <stdint.h>
static inline uint64_t svcGetSystemTick(void) { static uint64_t tick; return ++tick; }
#endif
