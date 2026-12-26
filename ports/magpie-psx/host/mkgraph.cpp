// mkgraph WORDS.txt LEAVES.LVS OUT.GR OUT.LV: the word graph and the leaves as the PlayStation has them, little endian.
//   OUT.GR: u32 bytes in all, u32 the first list, then the arcs: words of 32 bits. Bits 0-4 the letter (a shift by the arc needs no mask), 5: a word ends here, 8-27: the number of the child's list, counted in arcs from the
//   file's start, 0 none; 31: the list ends (the sign). Forward only, words read from their first letter. Lists overlap: one whose arcs all stand in another may be that one's end.
//   In a list the letters that are asked for most stand first, as far as the overlaps let them.
#include <cstdio>
#include <cstdlib>
#include <cstdint>
#include <cstring>
#include <vector>
#include <string>
#include <map>
#include <algorithm>
using namespace std; typedef uint32_t u32;
static map<vector<u32>, int> ids; static vector<vector<u32>> L; static vector<string> W; static vector<u32> out(2, 0);
static int build(size_t a, size_t b, size_t k) { vector<u32> v; while (a < b) { if (W[a].size() == k) { a++; continue; } char ch = W[a][k]; size_t e = a; while (e < b && W[e][k] == ch) e++; u32 acc = W[a].size() == k + 1; v.push_back((u32)(build(a, e, k + 1) + 1) << 6 | acc << 5 | (ch - 64)); a = e; } if (v.empty()) return -1; sort(v.begin(), v.end()); auto it = ids.find(v); if (it != ids.end()) return it->second; int id = L.size(); ids[v] = id; L.push_back(v); return id; }
static void spell(u32 at, string s, vector<string> &S) { for (;; at++) { u32 a = out[at], k = a >> 8 & 0xFFFFF; string t = s + char(64 + (a & 31)); if (a & 32) S.push_back(t); if (k) spell(k, t, S); if (a >> 31) return; } }
int main(int c, char **v) { FILE *f = fopen(v[1], "r"); char b[64]; while (fscanf(f, "%63s", b) == 1) { string s = b; if (s.size() <= 15 && s.size() >= 2) W.push_back(s); } fclose(f); sort(W.begin(), W.end()); W.erase(unique(W.begin(), W.end()), W.end());
  int root = build(0, W.size(), 0), N = L.size(); size_t raw = 0; for (auto &l : L) raw += l.size();
  map<u32, vector<int>> with; for (int i = 0; i < N; i++) for (u32 a : L[i]) with[a].push_back(i); vector<int> ord(N), guest(N, -1), host(N, -1); for (int i = 0; i < N; i++) ord[i] = i; stable_sort(ord.begin(), ord.end(), [&](int a, int b) { return L[a].size() > L[b].size(); });
  for (auto &p : with) stable_sort(p.second.begin(), p.second.end(), [&](int a, int b) { return L[a].size() < L[b].size(); });
  for (int i : ord) { const vector<int> *r = 0; for (u32 a : L[i]) { auto &x = with[a]; if (!r || x.size() < r->size()) r = &x; } for (int h : *r) if (guest[h] < 0 && L[h].size() > L[i].size() && includes(L[h].begin(), L[h].end(), L[i].begin(), L[i].end())) { guest[h] = i; host[i] = h; break; } }
  vector<u32> at(N); u32 p = out.size(), first = p; for (int i = 0; i < N; i++) if (host[i] < 0) { u32 n = L[i].size(); for (int j = i; j >= 0; j = guest[j]) at[j] = p + n - L[j].size(); p += n; } out.resize(p);
  static const char *often = "EAISRTONLDUCGMPHBYKFWVZXJQ"; auto rank = [&](u32 a) { char l = 64 + (a & 31); return (int)(strchr(often, l) - often); };
  for (int i = 0; i < N; i++) if (host[i] < 0) for (int j = i; j >= 0; j = guest[j]) { vector<u32> own = L[j]; int g = guest[j]; if (g >= 0) { vector<u32> d; set_difference(own.begin(), own.end(), L[g].begin(), L[g].end(), back_inserter(d)); own = d; } sort(own.begin(), own.end(), [&](u32 a, u32 b) { return rank(a) != rank(b) ? rank(a) < rank(b) : a < b; });
      for (size_t m = 0; m < own.size(); m++) { u32 a = own[m], t = a >> 6, o = a & 63; if (t) o |= at[t - 1] << 8; if (g < 0 && m + 1 == own.size()) o |= 1u << 31; out[at[j] + m] = o; } }
  vector<string> S; spell(at[root], "", S); sort(S.begin(), S.end()); printf("%zu words, %d lists, %zu arcs, %u with overlaps, %u bytes. %s\n", W.size(), N, raw, p - first, p * 4, S == W ? "All words check" : "WRONG"); if (S != W) return 1; out[0] = p * 4; out[1] = at[root];
  f = fopen(v[3], "wb"); fwrite(out.data(), 4, out.size(), f); fclose(f);
  f = fopen(v[2], "rb"); FILE *g = fopen(v[4], "wb"); int x, y; while ((x = getc(f)) != EOF && (y = getc(f)) != EOF) { fputc(y, g); fputc(x, g); } fclose(f); fclose(g); return 0; }
