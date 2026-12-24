#!/usr/bin/env python3
# SPDX-FileCopyrightText: 2026 Fernando Azevedo PU2TQF
# SPDX-License-Identifier: BSD-3-Clause
"""Draws the 24 x 24 home icons and writes src/app/icons.h (page format: bit 0 is the top row)."""
import math, sys
N = 24
def blank(): return [[0]*N for _ in range(N)]
def rect(g,x0,y0,x1,y1,v=1):
    for y in range(y0,y1+1):
        for x in range(x0,x1+1): g[y][x]=v
def frame(g,x0,y0,x1,y1,t=2):
    rect(g,x0,y0,x1,y1); rect(g,x0+t,y0+t,x1-t,y1-t,0)
def disc(g,cx,cy,r,v=1):
    for y in range(N):
        for x in range(N):
            if (x-cx)**2+(y-cy)**2<=r*r: g[y][x]=v
def play():
    g=blank(); disc(g,11.5,11.5,11.3); disc(g,11.5,11.5,9.3,0)
    for i in range(10):
        h=min(i,9-i) if False else 5-abs(0)
    for x in range(9,18):
        h=int((17-x)*0.62+0.5)
        rect(g,x,12-h-0,x,11+h)
    return g
def book():
    g=blank(); frame(g,1,4,11,20); frame(g,12,4,22,20)
    for y in (8,11,14): rect(g,4,y,8,y); rect(g,15,y,19,y)
    rect(g,10,20,13,21); return g
def target():
    g=blank()
    for r,v in ((11.3,1),(9.2,0),(7,1),(4.9,0),(2.6,1)): disc(g,11.5,11.5,r,v)
    return g
def antenna():
    g=blank(); rect(g,11,8,12,22); rect(g,7,21,16,22); disc(g,11.5,7,2.6)
    for r in (6,10):
        for a in range(-50,51,2):
            for s in (0,180):
                x=11.5+r*math.cos(math.radians(a+s)); y=7+r*math.sin(math.radians(a+s))
                if 0<=round(y)<N and 0<=round(x)<N:
                    g[round(y)][round(x)]=1
                    if 0<=round(x)+1<N: g[round(y)][round(x)+1]=1
    return g
def key():
    g=blank(); rect(g,1,19,22,22); rect(g,10,13,13,18); rect(g,3,11,20,12); rect(g,2,7,7,8); rect(g,4,8,5,11)
    rect(g,17,13,18,16); rect(g,16,16,19,18); return g
def lens():
    g=blank(); disc(g,9.5,9.5,9); disc(g,9.5,9.5,6.8,0)
    for i in range(7): rect(g,15+i,15+i,min(23,17+i),min(23,17+i))
    rect(g,6,9,7,10); rect(g,9,9,13,10); return g
def gear():
    g=blank()
    for a in range(0,360,45):
        for r in range(7,12):
            x=11.5+r*math.cos(math.radians(a)); y=11.5+r*math.sin(math.radians(a)); 
            rect(g,max(0,int(x-1)),max(0,int(y-1)),min(23,int(x+1.5)),min(23,int(y+1.5)))
    disc(g,11.5,11.5,8.3); disc(g,11.5,11.5,3.6,0); return g
def heart():
    g=blank()
    for y in range(N):
        for x in range(N):
            u=(x-11.5)/9.2; v=(12.5-y)/9.2+0.15
            if (u*u+v*v-1)**3-u*u*v**3<=0: g[y][x]=1
    rect(g,6,6,7,8,0); rect(g,7,5,8,6,0); return g
def trophy():
    g=blank(); rect(g,6,2,17,11); rect(g,7,12,16,13); rect(g,9,14,14,15); rect(g,11,16,12,19); rect(g,7,20,16,22)
    frame(g,2,4,6,10); frame(g,17,4,21,10); rect(g,8,4,8,10,0); return g
icons=[("CONTINUE",play()),("LESSONS",book()),("PRACTICE",target()),("GAMES",heart()),("QSO",antenna()),("FREE",key()),("PROGRESS",trophy()),("REFERENCE",lens()),("SETTINGS",gear())]
out=["/*"," * SPDX-FileCopyrightText: 2026 Fernando Azevedo PU2TQF"," * SPDX-License-Identifier: BSD-3-Clause"," * Made by tools/make_icons.py. Do not edit."," */","#ifndef APP_ICONS_H","#define APP_ICONS_H","","#include <stdint.h>","",'#include "mcu/compiler.h"',"",f"static const uint8_t MEM_CODE icons_data[{len(icons)}][72] = {{"]
for name,g in icons:
    b=[]
    for p in range(3):
        for x in range(N): b.append(sum(g[p*8+k][x]<<k for k in range(8)))
    out.append(f"    /* {name} */"); out.append("    {"+", ".join(f"0x{v:02X}U" for v in b)+"},")
out+=["};","","#endif /* APP_ICONS_H */",""]
open(sys.argv[1],"w").write("\n".join(out))
