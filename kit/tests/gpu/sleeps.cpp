// What surfaces.cpp asks of the clock (rate.cpp has the real one, which even_rate.cpp brings along)
#include "rt.h"
#include <windows.h>
namespace tmx::rt { void sleep_micros(u64 us) { Sleep((DWORD)(us / 1000)); } }
