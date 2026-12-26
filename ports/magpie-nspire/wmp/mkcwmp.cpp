// mkcwmp WORDS.txt OUT.cwm [SLOTLOAD% [BLANKLOAD%]]: the compact word map cwmp.h reads, and its sizes. DESIGN.md says why it looks like this.
//
// A multiset of letters has the 32-bit key  sum of R[letter]  (mod 2^32): a rack's key plus the key of the tiles played through is one addition.
// For every length L from 2 to 15, two tables of 32-byte lines (a cache line of the ARM926). A key's line is key * lines >> 32.
//   words:  u32  bit 31: more in the next line; the rest: number of the line's first word.  14 x u16: low half of the key of each word there (1 if that is 0), 0 none.
//           Words of one multiset are side by side. The words themselves, a byte a letter, lie in the order of the slots.
//   blanks: u32  bit 31: more in the next line; bits 0-27: 4 more key bits for each of 7 entries.  7 x u32: bits 0-25 the letters that make a word with
//           the multiset of L-1 letters, bits 26-31 low bits of its key. 0: none
// Different multisets can look alike, so a reader takes every match and checks a word's letters before it believes in it.
// File: "CWM1", 27 x u32 R (0 for the blank), 16 x { u32 offset of the word lines, how many, offset of the words, offset of the blank lines, how many }
#include <algorithm>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <map>
#include <string>
#include <vector>
using namespace std; typedef uint32_t u32; typedef uint64_t u64; typedef uint8_t u8; typedef uint16_t u16;
int main(int c, char **v) { if (c < 3) { puts("mkcwmp WORDS.txt OUT.cwm [load of the word slots, percent [of the blank entries]]"); return 1; }
  int wl = c > 3 ? atoi(v[3]) : 78, bl = c > 4 ? atoi(v[4]) : 80; vector<string> W[16]; { FILE *f = fopen(v[1], "r"); char b[100]; if (!f) { perror(v[1]); return 1; } while (fscanf(f, "%99s", b) == 1) { string s; for (char *p = b; *p; p++) s += (char)((*p & 31)); if (s.size() > 1 && s.size() < 16) W[s.size()].push_back(s); } fclose(f); }
  u32 R[27] = {0}; u64 x = 0x9E3779B97F4A7C15ull; for (int i = 1; i < 27; i++) { x ^= x << 13; x ^= x >> 7; x ^= x << 17; R[i] = (u32)(x >> 20) | 1; }
  auto key = [&](const string &s) { u32 h = 0; for (char q : s) h += R[(int)q]; return h; };
  vector<u8> out(4 + 27 * 4 + 16 * 20); memcpy(&out[0], "CWM1", 4); memcpy(&out[4], R, 108); u32 dir[16][5] = {{0}}; auto align = [&] { while (out.size() & 31) out.push_back(0); };
  u64 tw = 0, tl = 0, tb = 0, tn = 0, tg = 0, te = 0, same = 0, spill = 0, bspill = 0, t5 = 0; printf("len   words  multisets | lines   bytes | words 8-bit   5-bit | one-blank entries   bytes\n");
  for (int L = 2; L < 16; L++) { map<string, vector<string>> g; for (auto &w : W[L]) { string a = w; sort(a.begin(), a.end()); g[a].push_back(w); }
    map<string, u32> b; for (auto &p : g) for (int i = 0; i < L; i++) if (!i || p.first[i] != p.first[i - 1]) { string a = p.first; int l = a[i]; a.erase(i, 1); b[a] |= 1u << (l - 1); }
    { // words
      vector<pair<u32, const vector<string> *>> k; for (auto &p : g) { u32 h = key(p.first); k.push_back({h, &p.second}); } sort(k.begin(), k.end(), [](auto &a, auto &b) { return a.first < b.first; });
      for (size_t i = 1; i < k.size(); i++) same += k[i].first == k[i - 1].first;
      u32 n = (u32)(W[L].size() * 100 / (14 * wl)) + 2; vector<u8> ln((n + 8) * 32); u32 at = 0, used = 0, num = 0, extra = n; vector<u8> txt; auto L32 = [&](u32 i) { return (u32 *)&ln[i * 32]; };
      vector<vector<pair<u32, const vector<string> *>>> home(n + 8); for (auto &p : k) home[(u64)p.first * n >> 32].push_back(p);
      vector<pair<u32, const vector<string> *>> carry; for (at = 0; at < n + 8; at++) { vector<pair<u32, const vector<string> *>> q = carry; carry.clear(); for (auto &p : home[at]) q.push_back(p); *L32(at) = num; used = 0; u16 *s = (u16 *)&ln[at * 32 + 4];
        for (auto &p : q) { if (p.second->size() > 14) { puts("too many anagrams"); return 1; } if (carry.empty() && used + p.second->size() <= 14) { for (auto &w : *p.second) { s[used++] = (u16)p.first ? (u16)p.first : 1; for (char ch : w) txt.push_back(ch); num++; } } else { carry.push_back(p); spill++; } }
        if (!carry.empty()) { *L32(at) |= 1u << 31; if (at + 2 > extra) extra = at + 2; } }
      if (!carry.empty()) { puts("no room at the end"); return 1; } align(); dir[L][0] = out.size(); dir[L][1] = n; out.insert(out.end(), ln.begin(), ln.begin() + extra * 32); dir[L][2] = out.size(); out.insert(out.end(), txt.begin(), txt.end()); u32 five = W[L].size() * ((L * 5 + 7) / 8);
      printf("%3d %7zu %7zu   | %6u %7u | %7zu %7u |", L, W[L].size(), g.size(), extra, extra * 32, txt.size(), five); tw += W[L].size(); tg += g.size(); tl += extra * 32; tb += txt.size(); t5 += five; }
    { // blanks
      vector<pair<u32, u32>> k; for (auto &p : b) k.push_back({key(p.first), p.second}); sort(k.begin(), k.end()); u32 n = (u32)(k.size() * 100 / (7 * bl)) + 2, extra = n; vector<u32> ln((n + 8) * 8); vector<vector<pair<u32, u32>>> home(n + 8); for (auto &p : k) home[(u64)p.first * n >> 32].push_back(p);
      vector<pair<u32, u32>> carry; for (u32 at = 0; at < n + 8; at++) { auto q = carry; carry.clear(); for (auto &p : home[at]) q.push_back(p); int used = 0; for (auto &p : q) if (used < 7) { ln[at * 8] |= (p.first >> 6 & 15) << (4 * used); ln[at * 8 + ++used] = p.second | p.first << 26; } else { carry.push_back(p); bspill++; } if (!carry.empty()) { ln[at * 8] |= 1u << 31; if (at + 2 > extra) extra = at + 2; } }
      if (!carry.empty()) { puts("no room at the end"); return 1; } align(); dir[L][3] = out.size(); dir[L][4] = n; out.insert(out.end(), (u8 *)&ln[0], (u8 *)&ln[0] + extra * 32); printf(" %8zu %8u\n", b.size(), extra * 32); te += b.size(); tn += extra * 32; } }
  printf("all %7llu %7llu   |        %7llu | %7llu %7llu | %8llu %8llu   spilled %llu groups of words, %llu entries; %llu multisets share a key\n", tw, tg, tl, tb, t5, te, tn, spill, bspill, same); memcpy(&out[112], dir, sizeof dir); align();
  FILE *f = fopen(v[2], "wb"); fwrite(&out[0], 1, out.size(), f); fclose(f); printf("%s: %zu bytes\n", v[2], out.size()); }
