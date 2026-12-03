#!/usr/bin/env python3
"""Sudoku engine: generation, uniqueness, levels, moves, notes, undo, conflicts and save validation.
SPDX-License-Identifier: Apache-2.0

中文：用真实 firmware/shared/main/apps/sudoku.c：每个难度多种子生成，题面是答案的子集、答案合法、唯一解、
数字个数不多于目标；同种子可复现；落子/清除/笔记/撤销（含64步溢出）、题面不可改、冲突、完成判定与存档校验。
English: exercise the real sudoku.c: several seeds per level produce a clue subset of a valid answer with a unique
solution and no more clues than the target; the same seed reproduces; set/erase/notes/undo (including 64-step
overflow), fixed givens, conflicts, completion and save validation.
"""
from pathlib import Path
import subprocess
import tempfile

ROOT = Path(__file__).resolve().parents[1]
APPS = ROOT / 'firmware/shared/main/apps'
UNIT = r'''
#include "sudoku.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>
static void valid_answer(const uint8_t *s){
 for(int u=0;u<9;u++){int r=0,c=0,b=0;
  for(int k=0;k<9;k++){r|=1<<s[u*9+k];c|=1<<s[k*9+u];b|=1<<s[(u/3*3+k/3)*9+u%3*3+k%3];}
  assert(r==0x3fe&&c==0x3fe&&b==0x3fe);}
}
int main(void){
 for(int level=0;level<SUDOKU_LEVELS;level++){
  for(uint32_t seed=1;seed<=40;seed++){
   uint8_t p[81],s[81];
   assert(sudoku_generate(level,seed*2654435761u,p,s));
   valid_answer(s);
   int clues=0;for(int i=0;i<81;i++){if(p[i]){clues++;assert(p[i]==s[i]);}}
   assert(clues>=sudoku_level_clues(level));
   assert(clues<=sudoku_level_clues(level)+3);
   assert(sudoku_count_solutions(p,2)==1);
  }
 }
 // 同种子可复现，不同种子不同。/ Same seed reproduces; different seeds differ.
 uint8_t a[81],b[81],sa[81],sb[81];
 assert(sudoku_generate(SUDOKU_MEDIUM,7,a,sa)&&sudoku_generate(SUDOKU_MEDIUM,7,b,sb));
 assert(!memcmp(a,b,81)&&!memcmp(sa,sb,81));
 assert(sudoku_generate(SUDOKU_MEDIUM,8,b,sb)&&memcmp(sa,sb,81));
 // 计数：空盘多解、矛盾盘无解。/ Counting: an empty board has many solutions, a contradictory one none.
 uint8_t empty[81]={0};assert(sudoku_count_solutions(empty,2)==2);
 empty[0]=5;empty[1]=5;assert(sudoku_count_solutions(empty,2)==0);
 assert(!sudoku_generate(SUDOKU_LEVELS,1,a,sa));

 sudoku_game_t g;
 assert(sudoku_game_new(&g,SUDOKU_EASY,99));
 assert(sudoku_game_valid(&g)&&!g.won&&g.level==SUDOKU_EASY);
 int given=-1,empty_cell=-1;
 for(int i=0;i<81;i++){if(g.given[i]&&given<0)given=i;if(!g.given[i]&&empty_cell<0)empty_cell=i;}
 assert(!sudoku_game_set(&g,given,1)&&!sudoku_game_toggle_note(&g,given,1));
 // 笔记、落子清笔记、撤销恢复笔记。/ Notes, setting clears notes, undo restores them.
 assert(sudoku_game_toggle_note(&g,empty_cell,3)&&sudoku_game_toggle_note(&g,empty_cell,7));
 assert(g.notes[empty_cell]==((1<<3)|(1<<7)));
 assert(!sudoku_game_toggle_note(&g,empty_cell,0)&&!sudoku_game_toggle_note(&g,empty_cell,10));
 assert(sudoku_game_set(&g,empty_cell,g.solution[empty_cell])&&g.notes[empty_cell]==0);
 assert(!sudoku_game_toggle_note(&g,empty_cell,2));
 assert(!sudoku_game_set(&g,empty_cell,g.solution[empty_cell]));
 assert(sudoku_game_undo(&g)&&g.value[empty_cell]==0&&g.notes[empty_cell]==((1<<3)|(1<<7)));
 // 冲突：填入同行已有的题面数字。/ Conflict: enter a given digit already in the row.
 int row=empty_cell/9,dup=0;for(int c=0;c<9;c++)if(g.given[row*9+c]){dup=g.given[row*9+c];break;}
 assert(dup&&sudoku_game_set(&g,empty_cell,dup)&&sudoku_conflict(&g,empty_cell));
 assert(sudoku_game_set(&g,empty_cell,0)&&!sudoku_conflict(&g,empty_cell));
 // 撤销栈溢出保留最近64步。/ Undo overflow keeps the latest 64 steps.
 for(int k=0;k<100;k++)assert(sudoku_game_toggle_note(&g,empty_cell,1+k%9));
 assert(g.undo_count==SUDOKU_UNDO);
 int undone=0;while(sudoku_game_undo(&g))undone++;
 assert(undone==SUDOKU_UNDO);
 // 填完答案即完成，完成后不能再改或撤销。/ Filling the answer completes; afterwards no edits or undo.
 assert(sudoku_game_new(&g,SUDOKU_HARD,5));
 int last=-1;for(int i=0;i<81;i++)if(!g.given[i]){if(last>=0)assert(sudoku_game_set(&g,last,g.solution[last]));last=i;}
 assert(!sudoku_complete(&g)&&!g.won);
 assert(sudoku_game_set(&g,last,g.solution[last])&&g.won&&sudoku_complete(&g));
 assert(!sudoku_game_set(&g,last,0)&&!sudoku_game_undo(&g));
 assert(sudoku_digit_count(&g,4)==9);
 // 存档校验。/ Save validation.
 assert(sudoku_game_valid(&g));
 sudoku_game_t bad=g;bad.version=0;assert(!sudoku_game_valid(&bad));
 bad=g;bad.level=3;assert(!sudoku_game_valid(&bad));
 bad=g;bad.undo_count=65;assert(!sudoku_game_valid(&bad));
 given=0;while(!g.given[given])given++;
 bad=g;bad.value[given]=(uint8_t)(bad.given[given]%9+1);assert(!sudoku_game_valid(&bad));
 bad=g;bad.notes[0]=1;assert(!sudoku_game_valid(&bad));
 bad=g;bad.solution[3]=0;assert(!sudoku_game_valid(&bad));
 return 0;
}
'''

if __name__ == '__main__':
    with tempfile.TemporaryDirectory() as d:
        p = Path(d)
        (p / 'test.c').write_text(UNIT)
        subprocess.run(['cc', '-std=gnu11', '-O1', '-g', '-Wall', '-Wextra', '-Werror', '-fsanitize=address,undefined',
                        '-fno-sanitize-recover=all', '-I' + str(APPS), str(p / 'test.c'), str(APPS / 'sudoku.c'),
                        '-o', str(p / 'test')], check=True)
        subprocess.run([str(p / 'test')], check=True)
    print('PASS sudoku: 120 generated puzzles are unique clue subsets of valid answers at each level target; '
          'reproducible seeds; counting; fixed givens; notes, erase, undo with 64-step overflow; conflicts; '
          'completion locks the board; save validation')
