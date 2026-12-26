/* the parts of Geolith that read CDs are left out */
#include <stdint.h>
#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>
#define Z(t, n) t n() { return 0; }
Z(int, geo_cd_vbl_enabled) Z(int, geo_cd_init) Z(int, geo_cd_reset) Z(int, geo_cd_tick) Z(int, geo_cd_frame_end) Z(int, geo_cd_state_load) Z(int, geo_cd_state_save) Z(int, geo_cd_set_vbl_pending) Z(void *, geo_cd_bram_ptr)
Z(int, geo_cd_m68k_read_8) Z(int, geo_cd_m68k_read_16) Z(int, geo_cd_m68k_write_8) Z(int, geo_cd_m68k_write_16) Z(int, geo_cd_int_ack) Z(int, geo_cd_irq_ack) Z(int, geo_cd_set_nmi_enabled)
#define GEO_VFS_WRITE 1
void *geo_vfs_open(const char *f, unsigned m) { return fopen(f, m == GEO_VFS_WRITE ? "wb" : "rb"); } int geo_vfs_close(void *f) { return fclose(f); } int64_t geo_vfs_read(void *f, void *d, int64_t n) { return fread(d, 1, n, f); } int64_t geo_vfs_write(void *f, const void *d, int64_t n) { return fwrite(d, 1, n, f); }
int64_t geo_vfs_size(void *f) { long a = ftell(f); fseek(f, 0, SEEK_END); long n = ftell(f); fseek(f, a, SEEK_SET); return n; } void *geo_vfs_read_file(const char *n, size_t *z) { return 0; }
Z(int, geo_mixer_set_callback) Z(int, geo_mixer_output)
Z(int, geo_cd_irq_pending)
Z(int, geo_cd_irq_clear)
