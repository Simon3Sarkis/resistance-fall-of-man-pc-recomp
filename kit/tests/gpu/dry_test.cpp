// A driver that gives no picture of the window any more (seen in another project on an Intel Arc): the game has to come back by itself. vkAcquireNextImageKHR is replaced by one that says "not yet"; the card is asked for nothing special. About 9 seconds.
#include "surfaces.cpp"
#include "recording.h"
#include <cstdarg>
namespace tmx::rt { void log(const char* f, ...) { va_list a; va_start(a, f); printf("  "); char t[300]; vsnprintf(t, sizeof t, f, a); printf("%s\n", t); va_end(a); } [[noreturn]] void stop(const char* f, ...) { va_list a; va_start(a, f); printf("STOPPED: "); vprintf(f, a); printf("\n"); fflush(stdout); TerminateProcess(GetCurrentProcess(), 3); for (;;) {} } }
using namespace tmx::rt::gpu; static u32 failed; static RecordedMemory mem;
#define CHECK(x, ...) do { if (!(x)) { failed++; printf("WRONG (%d): ", __LINE__); printf(__VA_ARGS__); printf("\n"); } } while (0)
static PFN_vkAcquireNextImageKHR real; static VkSwapchainKHR deaf; static bool (*silent)(VkSwapchainKHR);
static VkResult VKAPI_CALL acquire(VkDevice d, VkSwapchainKHR c, uint64_t wait, VkSemaphore s, VkFence f, uint32_t* n) { if (!silent || !silent(c)) return real(d, c, wait, s, f, n); if (!wait) return VK_NOT_READY; Sleep((DWORD)(wait / 1'000'000)); return VK_TIMEOUT; }
static double play(double most) {                                      // pictures until one is shown, at most so many seconds: how long it took
    const u64 from = present_time(), before = statistics.presents; while (statistics.presents == before && present_time() - from < most * 1000) { show({ LOCAL, 0x100000, 5120, 1280, 720 }); pictures_out(); Sleep(2); } return (double)(present_time() - from) / 1000;
}
int main() {
    setvbuf(stdout, nullptr, _IONBF, 0); Settings s; s.window_width = 640; s.window_height = 360; s.vsync = true; s.check = true; State st{}; st.memory = &mem; if (!device_start(s)) { printf("no device\n"); return 2; } memory = &mem; real = vkAcquireNextImageKHR; vkAcquireNextImageKHR = acquire;
    for (int i = 0; i < 20; i++) play(1); const u64 chains = statistics.chains; const bool apart = sync_apart && show_queue; CHECK(chains, "no window");
    { static u64 until; until = present_time() + 1200; silent = [](VkSwapchainKHR) { return present_time() < until; }; const double t = play(5); CHECK(t < 1.6 && statistics.chains == chains, "1.2 seconds without a picture: back after %.1f s, %llu new chains", t, statistics.chains - chains); }
    { deaf = chain; silent = [](VkSwapchainKHR c) { return c == deaf; }; const double t = play(5); CHECK(t > 1.7 && t < 2.8, "a chain that is dead: pictures again after %.1f s", t); CHECK(statistics.chains == chains + 1, "%llu new chains instead of one", statistics.chains - chains); CHECK((sync_apart && show_queue) == apart, "after one time already another way"); }
    for (int i = 0; i < 20; i++) play(1);
    if (apart) { silent = [](VkSwapchainKHR) { return sync_apart; }; const double t = play(9); CHECK(t < 5, "a driver that cannot do it from a second queue: pictures again after %.1f s", t); CHECK(!sync_apart, "the other way is still used"); CHECK(statistics.chains == chains + 2, "%llu new chains instead of two", statistics.chains - chains); } else printf("one queue: the other way is left out\n");
    silent = nullptr; for (int i = 0; i < 20; i++) play(1); CHECK(!validation_messages, "%u messages of the validation layer", validation_messages);
    printf("%u wrong\n", failed); fflush(stdout); device_stop(); TerminateProcess(GetCurrentProcess(), failed != 0);
}
