/* See ng.h */
#include "engine.h"
#ifndef OLDGRAPH
#include "ng.h"
const u16 *ng_base; u32 ng_hot, ng_root, ng_loads, ng_hotbytes; u16 *ng_frame, *ng_where, *ng_page, ng_frames; static u16 next_;
const u16 *ng_cold(u32 a) { u32 p = a / NG_PAGE, f = ng_where[p]; if (!f) { u16 o; f = next_; next_ = next_ + 1 == ng_frames ? 0 : next_ + 1; o = ng_page[f]; if (o) ng_where[o] = 0; ng_page[f] = p; ng_fetch(ng_frame + f * NG_PAGE, p * NG_PAGE); ng_loads++; ng_where[p] = ++f; } return ng_frame + (f - 1) * NG_PAGE + (a & (NG_PAGE - 1)); }
u32 ng_addr_cold(const u16 *p) { u32 o = (u32)(p - ng_frame); return (u32)ng_page[o / NG_PAGE] * NG_PAGE + (o & (NG_PAGE - 1)); }
#endif
