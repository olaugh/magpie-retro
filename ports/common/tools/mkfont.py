# makes font.h from the bitmap fonts in magpie-retro/src
import re,os
R=os.path.dirname(os.path.abspath(__file__))+'/../../magpie-retro/src/'
def load(f):
    s=re.sub(r'/\*.*?\*/','',open(R+f+'.c').read(),flags=re.S); s=s[s.index('{')+1:]
    return [[int(x,16) for x in re.findall(r'0x[0-9A-Fa-f]+',r)] for r in re.findall(r'\{([^{}]*)\}',s)]
e,b,d=load('font_everex_5x8'),load('font_6x10'),load('font_4x6')
wide=[chr(32+i) for i in range(95) if any(v&7 for v in e[i])]; print('wider than 4:',wide)
def art(t): return [sum(0x80>>i for i,ch in enumerate(r) if ch=='#') for r in t.split()]
e[ord('M')-32]=art('#..# #### #### #..# #..# #..# #..# ....'); e[ord('W')-32]=art('#..# #..# #..# #..# #### #### #..# ....')
# rows 10 to 15 in one character each, at [ \\ ] ^ _ `: a 1 of one pixel and a digit of three (a second 1 is one pixel too)
tall=['### #.# #.# #.# #.# #.# ###','# # # # # # #','### ..# ..# ### #.. #.. ###','### ..# ..# ### ..# ..# ###','#.# #.# #.# ### ..# ..# ..#','### #.. #.. ### ..# ..# ###']
low=['### #.# #.# #.# ###','# # # # #','### ..# ### #.. ###','### ..# ### ..# ###','#.# #.# ### ..# ..#','### #.. ### ..# ###']
for i in range(6): e[59+i]=art(' '.join('#.'+r for r in tall[i].split()))+[0]; d[59+i]=[0]+art(' '.join('#.'+r for r in low[i].split()))+[0]*(len(d[0])-6)
o='/* made by tools/mkfont.py */\n#include "engine.h"\nconst u8 font58[768] = {\n'+''.join(' '+','.join(map(str,g))+',\n' for g in e)+'};\n'
bold=[[0]*7]+[[(v|v>>1)&0xFC for v in b[33+i][:7]] for i in range(26)]
bold[13]=art('##...## ###.### ####### ##.#.## ##...## ##...## ##...##'); bold[23]=art('##...## ##...## ##...## ##.#.## ####### ###.### ##...##'); bold[14]=art('##..## ###.## ###.## ###### ##.### ##.### ##..##')
o+='/* tile letters, 6 x 7, bold */\nconst u8 fontbig[189] = {\n'+''.join(' '+','.join(map(str,g))+',\n' for g in bold)+'};\n'
o+='/* 3 x 5 */\nconst u8 font46[576] = {\n'+''.join(' '+','.join(map(str,g[1:7]))+',\n' for g in d)+'};\n'
five=load('font_five_pixel'); five[ord('M')-32]=[0]+art('#...# ##.## #.#.# #...# #...#')
five[ord('Q')-32]=[0]+art('.###. #...# #.#.# #..#. .##.#')
o+='/* 5 x 5, the board letters on the Game Boy */\nconst u8 font55[135] = {0,0,0,0,0,\n'+''.join(' '+','.join(map(str,five[33+i][1:6]))+',\n' for i in range(26))+'};\n'
o+='/* digits 3 x 5 */\nconst u8 fontnum[50] = {\n'+''.join(' '+','.join(map(str,d[16+i][1:6]))+',\n' for i in range(10))+'};\n'
open(os.path.dirname(os.path.abspath(__file__))+'/../font.c','w').write(o)
for y in range(7): print(' '.join(''.join('#' if g[y]>>(7-x)&1 else '.' for x in range(6)) for g in bold[1:20]))
