/* Made by tools/mkdx.py: do not edit. */
#ifndef DXDATA_H
#define DXDATA_H
typedef struct { unsigned short at; signed char x, y; unsigned char w, h; } DxShape;
extern const DxShape dx_shape[615][2];
extern const unsigned short dx_kind[2][14];
extern const unsigned char dx_ramp[2][338][16], dx_dac[2][480], dx_face[2][18008], dx_rows[], dx_bits[];
#define BANDS 10
/* kinds of ramp, outside to inside; INK to DISCMARK have BANDS of them for each face of a raised tile */
enum { R_GSQ, R_GFACE, R_GACC, R_GMUTED, R_LABEL, R_SQACC, R_ACCSQ, R_ACCFACE, R_INK, R_VALUE, R_MARK, R_DISC, R_DISCMARK, R_SHADE };
#endif
