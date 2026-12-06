#!/usr/bin/env python3
"""Minesweeper engine: safe first open, mine counts, flood opening, flags, chording, win/loss and save validation.
SPDX-License-Identifier: Apache-2.0

中文：用真实 firmware/shared/main/apps/minesweeper.c：每个难度多种子首次翻开时雷数正确、首格及周围无雷、数字正确、
同种子可复现；展开不越过数字与旗；旗子切换与计数；数字快开（旗数相等才开、错旗时踩雷）；胜利自动补旗、
踩雷锁盘；存档校验拒绝各种损坏。
English: exercise the real minesweeper.c: across seeds and levels the first open places the right number of mines,
keeps the first cell and its neighbours clear, writes correct counts and reproduces per seed; flooding stops at
numbers and flags; flag toggling and counting; chording only with matching flags and exploding on a wrong flag;
wins auto-flag mines and losses lock the board; save validation rejects corruption.
"""
from pathlib import Path
import subprocess
import tempfile

ROOT = Path(__file__).resolve().parents[1]
APPS = ROOT / 'firmware/shared/main/apps'
UNIT = r'''
#include "minesweeper.h"
#include <assert.h>
#include <string.h>
static int around(const mines_game_t*g,int i,int*o){int n=0,c=i%g->cols,r=i/g->cols;
 for(int dy=-1;dy<=1;dy++)for(int dx=-1;dx<=1;dx++){if(!dx&&!dy)continue;int x=c+dx,y=r+dy;
  if(x>=0&&y>=0&&x<g->cols&&y<g->rows)o[n++]=y*g->cols+x;}return n;}
static int safe_cells(const mines_game_t*g){return g->cols*g->rows-g->mines;}
// 按答案把所有安全格翻开。/ Open every safe cell using the hidden layout.
static void solve(mines_game_t*g){for(int i=0;i<g->cols*g->rows;i++)if(!(g->cell[i]&MINES_CELL_MINE))mines_open(g,i,0);}
int main(void){
 int o[8];
 for(int level=0;level<MINES_LEVELS;level++){
  mines_level_info_t info;assert(mines_level_info(level,&info));
  for(uint32_t seed=1;seed<=60;seed++){
   mines_game_t g;assert(mines_game_new(&g,level));
   assert(g.state==MINES_READY&&mines_game_valid(&g)&&mines_flags_left(&g)==info.mines);
   const int first=(int)(seed*37u%(unsigned)(info.cols*info.rows));
   assert(mines_open(&g,first,seed*2654435761u));
   assert(g.state==MINES_PLAYING||g.state==MINES_WON);
   int mines=0;for(int i=0;i<info.cols*info.rows;i++){
    mines+=(g.cell[i]&MINES_CELL_MINE)!=0;
    int n=around(&g,i,o),c=0;for(int k=0;k<n;k++)c+=(g.cell[o[k]]&MINES_CELL_MINE)!=0;
    assert((g.cell[i]&MINES_CELL_COUNT)==c);}
   assert(mines==info.mines);
   // 首格及周围无雷，首格是 0 所以至少展开了邻格。/ First cell and neighbours are clear, so it is a zero that floods.
   assert(!(g.cell[first]&MINES_CELL_MINE)&&(g.cell[first]&MINES_CELL_COUNT)==0);
   int n=around(&g,first,o);for(int k=0;k<n;k++)assert(!(g.cell[o[k]]&MINES_CELL_MINE)&&(g.cell[o[k]]&MINES_CELL_OPEN));
   assert(g.opened>=n+1&&mines_game_valid(&g));
   // 展开边界：翻开的 0 格的邻格都已翻开。/ Flood closure: every opened zero has all neighbours open.
   for(int i=0;i<info.cols*info.rows;i++)if((g.cell[i]&MINES_CELL_OPEN)&&!(g.cell[i]&MINES_CELL_COUNT)){
    int m=around(&g,i,o);for(int k=0;k<m;k++)assert(g.cell[o[k]]&MINES_CELL_OPEN);}
   // 同种子可复现。/ Same seed reproduces.
   mines_game_t h;mines_game_new(&h,level);mines_open(&h,first,seed*2654435761u);assert(!memcmp(g.cell,h.cell,sizeof g.cell));
   solve(&g);assert(g.state==MINES_WON&&g.opened==safe_cells(&g)&&g.flags==info.mines&&mines_flags_left(&g)==0);
   for(int i=0;i<info.cols*info.rows;i++)assert(!(g.cell[i]&MINES_CELL_MINE)||(g.cell[i]&MINES_CELL_FLAG));
   assert(mines_game_valid(&g)&&mines_finished(&g));
   assert(!mines_open(&g,first,1)&&!mines_toggle_flag(&g,0));
  }
 }
 assert(!mines_level_info(MINES_LEVELS,&(mines_level_info_t){0}));
 mines_game_t g;assert(!mines_game_new(&g,MINES_LEVELS));

 // 旗子：未翻开格可插/拔，已翻开不行；旗格不能翻开，也挡住展开。/ Flags toggle on closed cells only, block opening and flooding.
 assert(mines_game_new(&g,MINES_EASY));
 assert(mines_toggle_flag(&g,0)&&g.flags==1&&mines_flags_left(&g)==11&&mines_game_valid(&g));
 assert(!mines_open(&g,0,5)&&g.state==MINES_READY);
 assert(mines_toggle_flag(&g,0)&&g.flags==0);
 assert(!mines_open(&g,-1,5)&&!mines_open(&g,90,5)&&!mines_toggle_flag(&g,90));
 int mid=4*9+4;assert(mines_toggle_flag(&g,0));
 assert(mines_open(&g,mid,77));
 if(!(g.cell[0]&MINES_CELL_MINE))assert(!(g.cell[0]&MINES_CELL_OPEN));
 assert(g.cell[0]&MINES_CELL_FLAG);
 assert(!mines_toggle_flag(&g,mid));

 // 快开：找一个已翻开的数字格。/ Chording: find an opened number.
 for(uint32_t seed=1;seed<200;seed++){
  mines_game_t c;mines_game_new(&c,MINES_HARD);mines_open(&c,0,seed);
  int num=-1;for(int i=0;i<c.cols*c.rows&&num<0;i++){if(!(c.cell[i]&MINES_CELL_OPEN)||!(c.cell[i]&MINES_CELL_COUNT))continue;
   int m=around(&c,i,o),closed=0;for(int k=0;k<m;k++)closed+=!(c.cell[o[k]]&MINES_CELL_OPEN)&&!(c.cell[o[k]]&MINES_CELL_MINE);if(closed)num=i;}
  if(num<0)continue;
  int m=around(&c,num,o);
  assert(!mines_open(&c,num,0));// 旗数不足不动 / Too few flags does nothing
  mines_game_t wrong=c,right=c;
  for(int k=0;k<m;k++)if(right.cell[o[k]]&MINES_CELL_MINE)assert(mines_toggle_flag(&right,o[k]));
  const uint16_t before=right.opened;
  assert(mines_open(&right,num,0)&&right.opened>before&&right.state!=MINES_LOST&&mines_game_valid(&right));
  // 错旗：把一颗雷的旗换到安全格，快开会踩雷。/ Wrong flag: move one flag to a safe cell; chording explodes.
  int count=c.cell[num]&MINES_CELL_COUNT,placed=0,mine_left=-1;
  for(int k=0;k<m;k++){int x=o[k];if(wrong.cell[x]&MINES_CELL_OPEN)continue;
   if(wrong.cell[x]&MINES_CELL_MINE){if(mine_left<0){mine_left=x;continue;}}
   if(placed<count){assert(mines_toggle_flag(&wrong,x));placed++;}}
  if(placed!=count||mine_left<0)continue;
  assert(mines_open(&wrong,num,0)&&wrong.state==MINES_LOST&&wrong.exploded>=0);
  assert(wrong.cell[wrong.exploded]&MINES_CELL_MINE&&mines_game_valid(&wrong)&&mines_finished(&wrong));
  assert(!mines_toggle_flag(&wrong,0)&&!mines_open(&wrong,num,0));
  goto chorded;
 }
 assert(!"no chord case");
chorded:;
 // 直接踩雷。/ Direct hit.
 assert(mines_game_new(&g,MINES_MEDIUM)&&mines_open(&g,0,9));
 int mine=0;while(!(g.cell[mine]&MINES_CELL_MINE))mine++;
 assert(mines_open(&g,mine,0)&&g.state==MINES_LOST&&g.exploded==mine&&mines_game_valid(&g));

 // 存档校验。/ Save validation.
 assert(mines_game_new(&g,MINES_HARD)&&mines_open(&g,100,3)&&mines_game_valid(&g));
 mines_game_t bad=g;bad.version=0;assert(!mines_game_valid(&bad));
 bad=g;bad.level=3;assert(!mines_game_valid(&bad));
 bad=g;bad.cols=13;assert(!mines_game_valid(&bad));
 bad=g;bad.state=4;assert(!mines_game_valid(&bad));
 bad=g;bad.opened++;assert(!mines_game_valid(&bad));
 bad=g;bad.flags=1;assert(!mines_game_valid(&bad));
 bad=g;bad.cell[100]^=1;assert(!mines_game_valid(&bad));
 bad=g;{int i=0;while(bad.cell[i]&MINES_CELL_MINE)i++;bad.cell[i]|=MINES_CELL_MINE;}assert(!mines_game_valid(&bad));
 bad=g;bad.exploded=0;assert(!mines_game_valid(&bad));
 bad=g;bad.state=MINES_WON;assert(!mines_game_valid(&bad));
 bad=g;bad.state=MINES_READY;assert(!mines_game_valid(&bad));
 bad=g;{int i=0;while(!(bad.cell[i]&MINES_CELL_OPEN))i++;bad.cell[i]|=MINES_CELL_FLAG;bad.flags++;}assert(!mines_game_valid(&bad));
 mines_game_new(&bad,MINES_EASY);bad.cell[95]=1;assert(!mines_game_valid(&bad));
 return 0;
}
'''

if __name__ == '__main__':
    with tempfile.TemporaryDirectory() as d:
        p = Path(d)
        (p / 'test.c').write_text(UNIT)
        subprocess.run(['cc', '-std=gnu11', '-O1', '-g', '-Wall', '-Wextra', '-Werror', '-fsanitize=address,undefined',
                        '-fno-sanitize-recover=all', '-I' + str(APPS), str(p / 'test.c'), str(APPS / 'minesweeper.c'),
                        '-o', str(p / 'test')], check=True)
        subprocess.run([str(p / 'test')], check=True)
    print('PASS minesweeper: 180 first opens place the exact mines away from the first cell with correct counts, '
          'closed floods and reproducible seeds, then solve to auto-flagged wins; flags block opening; chording with '
          'matching and wrong flags; direct hits lock the board; save validation')
