/* what is used of SDCC's z80.lib, called as it was built */
void *memcpy(void *d, const void *s, unsigned n) __sdcccall(0) __z88dk_callee; void *memset(void *d, int c, unsigned n) __sdcccall(0) __z88dk_callee;
