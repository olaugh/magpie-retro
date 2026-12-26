#ifdef __cplusplus
extern "C" {
#endif
extern long hw_frames; void hw_frame(void); void hw_save(const char *f); void hw_disk(const char *f); int hw_start(const char *rom, const char *ext, const char *df0, int chip, int slow, int fast, int ntsc); unsigned hw_pc(void);
#ifdef __cplusplus
}
#endif
