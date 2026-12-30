// Faults in MH Rise 16.0.2's own code that show on the port, corrected in memory before the game starts

#include <cmath>
#include <cstdio>
#include <cstring>
#include <iterator>

#include "nnsdk/runtime.h"

namespace {

bool holds(size_t offset, uint32_t instruction) {
    uint32_t code;
    if (nnsdk::host().main_text_size < offset + sizeof code) return false;
    memcpy(&code, nnsdk::host().main_base + offset, sizeof code);
    return code == instruction;
}

constexpr uint32_t bl(size_t from, size_t to) {
    return 0x94000000u | (static_cast<uint32_t>((static_cast<int64_t>(to) - static_cast<int64_t>(from)) / 4) & 0x3FFFFFF);
}

// Fade of an effect's trail: with a NaN or infinite position no point is found where the fade starts, the game takes 0
// and its loop counts down past it (crash at main+0x6d65ddc). 1 is the lowest its search can find
void fix_trail_fade() {
    constexpr size_t kNotFound = 0x6d65d54;
    constexpr uint32_t kMovW24Zero = 0x2a1f03f8, kMovW24One = 0x52800038;
    if (holds(kNotFound, kMovW24Zero) && nnsdk::write_main_code(kNotFound, kMovW24One))
        printf("[game fix] effect trail fade\n");
}

// How much of the way to its target the camera goes in one frame. share: at 30 fps. exponent: 2 / 60 Hz frames passed
float camera_step(float share, float exponent) { return share >= 1 ? 1 : 1 - powf(1 - share, 1 / exponent); }

// snow.camera.CameraDamping.CalcDampingForEachAxis takes share^exponent, right at 30 fps only: at 120 the camera stayed
// behind for seconds after a long sword's slash
void fix_camera_follow() {
    constexpr size_t kPowf = 0x7d428a0, kCalls[] = {0x65438a8, 0x65438b8, 0x65438c8};
    constexpr size_t kPadding = 0x7d46bc0;  // zeros between the end of the code and the end of its page
    const uint64_t function = reinterpret_cast<uint64_t>(&camera_step);
    const uint32_t jump[] = {0x58000051, 0xD61F0220,  // ldr x17, function; br x17
                             static_cast<uint32_t>(function), static_cast<uint32_t>(function >> 32)};
    for (size_t call : kCalls)
        if (!holds(call, bl(call, kPowf))) return;
    for (size_t k = 0; k < std::size(jump); k++)
        if (!holds(kPadding + 4 * k, 0) || !nnsdk::write_main_code(kPadding + 4 * k, jump[k])) return;
    for (size_t call : kCalls)
        if (!nnsdk::write_main_code(call, bl(call, kPadding))) return;
    printf("[game fix] camera follow\n");
}

}  // namespace

void nnsdk::fix_game_code() {
    fix_trail_fade();
    fix_camera_follow();
}
