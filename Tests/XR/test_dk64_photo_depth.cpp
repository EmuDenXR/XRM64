#include "RMGXRDK64PhotoDepth.h"
#include <cstdio>
#include <cstdlib>
#include <initializer_list>

static std::uint8_t header[64], ram[0x800000];
static constexpr unsigned last = sizeof(ram) - 1;
static void put(unsigned address, unsigned value, std::uint8_t* memory = ram)
{
    std::memcpy(memory + address, &value, 4);
}
static void expect(bool on)
{
    if (rmgxr::dk64_photo::Active(header, ram, last) != on)
        std::abort();
}
int main()
{
    using rmgxr::dk64_photo::Active;
    for (bool pal : {false, true}) {
        std::memset(ram, 0, sizeof ram);
        put(0x10, pal ? 0x11936d8c : 0xec58eabf, header);
        put(0x14, pal ? 0x6f2c4b43 : 0xad7c7169, header);
        const unsigned mode = pal ? 0x74fb98 : 0x755318;
        const unsigned cut = pal ? 0x73ec3c : 0x7444ec;
        const unsigned ptr = pal ? 0x7fba6c : 0x7fbb4c;
        const unsigned p = 0x476b00;
        put(ptr, 0x80000000u + p);
        put(mode, 6u << 24);
        put(p + 0x58, 5); // Tiny
        for (unsigned action = 0; action < 256; ++action) {
            put(p + 0x154, (action << 24) | 0x09ffff);
            expect(action == 4 || action == 5 || action == 100 || action == 101);
        }
        // Enter, release shutter, cancel, then load another scene.
        for (unsigned action : {79u, 5u, 101u, 5u, 79u, 3u, 12u, 4u, 100u, 4u, 2u}) {
            put(p + 0x154, action << 24);
            expect(action == 4 || action == 5 || action == 100 || action == 101);
        }
        put(p + 0x154, 4u << 24);
        for (unsigned actor = 1; actor <= 7; ++actor) {
            put(p + 0x58, actor);
            expect(actor >= 2 && actor <= 6);
        }
        put(p + 0x58, 2);
        put(mode, 3u << 24); expect(false); // title demo, stale player
        put(mode, 6u << 24); put(cut, 1u << 24); expect(false);
        put(cut, 0); expect(true);
        if (Active(nullptr, ram, last) || Active(header, nullptr, last) ||
            Active(header, ram, 0x3fffff)) return 1;
        for (unsigned bad : {0u, 0x80000001u, 0x807ffeaCu, 0x80800000u, 0xffffffffu}) {
            put(ptr, bad); expect(false);
        }
        put(ptr, 0x80000000u + p);
        put(0x14, 0, header); expect(false);
    }
    std::puts("PASS DK64 US/PAL photo states, normal first person, title, exit and invalid RAM");
}
