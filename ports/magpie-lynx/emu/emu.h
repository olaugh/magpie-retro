/* a Lynx without a window: Gearlynx (GPL 3) or Handy (zlib), each in a program of its own */
#include <cstdint>
void emu_open(const char *rom); uint8_t *emu_ram(); uint64_t emu_ticks(); void emu_step(int instructions); /* 16 MHz ticks */
void emu_picture(uint8_t *rgb); /* 160 x 102 */ void emu_keys(int k); /* bits: A 1, B 2, option2 4, option1 8, right 16, left 32, down 64, up 128, pause 256 */
uint8_t *emu_eeprom(int *n); extern const char *emu_name;
int emu_pc();
