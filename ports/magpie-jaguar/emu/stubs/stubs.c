#include "jagbios.h"
#include "jagcd_boot.h"
const uint8_t jaguarBootROM[0x20000] = {0}, jaguarBootROM_M[0x20000] = {0}, jaguarCDBootROM[0x40000] = {0}, jaguarDevCDBootROM[0x40000] = {0};
static bool no_boot(const struct retro_game_info *i) { return false; } static bool no_hook(uint32_t pc) { return false; } static void no_reset(void) { }
const CDBootStrategy cd_boot_strategy_bios = {"none", no_boot, no_hook, no_reset};
size_t JaguarCDBiosStateSize(void) { return 0; } size_t JaguarCDBiosStateSave(uint8_t *b) { return 0; } size_t JaguarCDBiosStateLoad(const uint8_t *b) { return 0; } void JaguarCDBiosStateReset(void) { }
