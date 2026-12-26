/* Atari's boot ROMs are not here, and the emulator is not to need them: it starts a cartridge by itself. These are zeros in their places */
#ifndef STUB_BIOS
#define STUB_BIOS
#include <stdint.h>
#ifdef __cplusplus
extern "C" {
#endif
extern const uint8_t jaguarBootROM[0x20000], jaguarBootROM_M[0x20000], jaguarCDBootROM[0x40000], jaguarDevCDBootROM[0x40000];
#ifdef __cplusplus
}
#endif
#endif
