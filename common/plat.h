#ifndef KAHEET_PLAT_H
#define KAHEET_PLAT_H

#include <stdint.h>

// Return the number of ms elapsed 
// on a monotonic clock
//
// This value is suitable for measuring durations 
// It is not a calendar timestamp 
uint64_t plat_now_ms(void);

// Pause the current thread for the requested number of ms
void plat_sleep_ms(uint32_t duration_ms);

#endif
