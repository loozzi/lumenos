#!/usr/bin/env python3
"""Shared mini-game kit: play clock, fast-refresh counter, time text and per-level records.
SPDX-License-Identifier: Apache-2.0

中文：用真实 firmware/shared/main/apps/game_kit.c：计时只在 running 时累计、每段最多 5 分钟、保留不足一秒的余数、
未开始不计；每 16 次快刷整页一次；时间文字；战绩开局/胜局/最快纪录与存档校验。
English: exercise the real game_kit.c: the clock only counts while running, caps each gap at 5 minutes, keeps
sub-second remainders and ignores an unstarted clock; every 16 fast updates request a page refresh; time text;
records for starts, wins and best times, plus validation.
"""
from pathlib import Path
import subprocess
import tempfile

ROOT = Path(__file__).resolve().parents[1]
APPS = ROOT / 'firmware/shared/main/apps'
UNIT = r'''
#include "game_kit.h"
#include <assert.h>
#include <string.h>
int main(void){
 game_clock_t c={0};uint32_t e=0;
 game_clock_tick(&c,5000,true,&e);assert(e==0&&c.last_input_ms==5000); // 未开始 / not started
 game_clock_start(&c,10000);
 game_clock_tick(&c,10600,true,&e);assert(e==0);
 game_clock_tick(&c,11000,true,&e);assert(e==1&&c.carry_ms==0);
 game_clock_tick(&c,20000,false,&e);assert(e==1&&c.last_input_ms==20000);
 game_clock_tick(&c,20000+3600000,true,&e);assert(e==1+300);
 game_clock_tick(&c,20000+3600000-5,true,&e);assert(e==301);
 game_refresh_t r;game_refresh_reset(&r);
 for(int i=1;i<GAME_FAST_UPDATES_BEFORE_PAGE;i++)assert(!game_refresh_next_is_page(&r));
 assert(game_refresh_next_is_page(&r)&&r.fast_updates==0&&!game_refresh_next_is_page(&r));
 char t[48];
 game_elapsed_text(t,sizeof t,59);assert(!strcmp(t,"0 phút"));
 game_elapsed_text(t,sizeof t,3725);assert(!strcmp(t,"1 giờ 2 phút"));
 game_clock_text(t,sizeof t,83);assert(!strcmp(t,"1:23"));
 game_clock_text(t,sizeof t,3725);assert(!strcmp(t,"1:02:05"));
 game_stats_t s;game_stats_init(&s);assert(game_stats_valid(&s));
 game_stats_text(t,sizeof t,&s.level[0]);assert(!strcmp(t,"Chưa chơi"));
 game_stats_on_start(&s,0);game_stats_on_start(&s,0);game_stats_on_start(&s,7);
 game_stats_text(t,sizeof t,&s.level[0]);assert(!strcmp(t,"Thắng 0/2"));
 assert(game_stats_on_win(&s,0,90));assert(!game_stats_on_win(&s,0,120));assert(game_stats_on_win(&s,0,0));
 assert(s.level[0].won==3&&s.level[0].started==3&&s.level[0].best_s==0&&game_stats_valid(&s));
 assert(!game_stats_on_win(&s,-1,1)&&!game_stats_on_win(&s,GAME_LEVELS,1));
 game_stats_on_win(&s,1,61);game_stats_text(t,sizeof t,&s.level[1]);assert(!strcmp(t,"Thắng 1/1 · nhanh nhất 1:01"));
 game_stats_t b=s;b.version=0;assert(!game_stats_valid(&b));
 b=s;b.level[2].won=1;assert(!game_stats_valid(&b));
 b=s;b.level[2].best_s=5;assert(!game_stats_valid(&b));
 return 0;
}
'''

if __name__ == '__main__':
    with tempfile.TemporaryDirectory() as d:
        p = Path(d)
        (p / 'test.c').write_text(UNIT)
        subprocess.run(['cc', '-std=gnu11', '-O1', '-g', '-Wall', '-Wextra', '-Werror', '-fsanitize=address,undefined',
                        '-fno-sanitize-recover=all', '-I' + str(APPS), str(p / 'test.c'), str(APPS / 'game_kit.c'),
                        '-o', str(p / 'test')], check=True)
        subprocess.run([str(p / 'test')], check=True)
    print('PASS game_kit: clock counts running gaps with a 5-minute cap and remainders; page refresh every 16; '
          'time text; records for starts, wins, best times and validation')
