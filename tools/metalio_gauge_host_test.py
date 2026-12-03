#!/usr/bin/env python3
"""BQ27220 read-only snapshot host test (1.6.6).

中文：抽取 metalio_power_adapter.c 中真实的 gauge_word/gauge_sample/metalio_gauge_get，
用模拟 I2C 验证寄存器地址、单位换算、10分钟健康度节奏、失败处理与只读。
English: extract the real gauge_word/gauge_sample/metalio_gauge_get from
metalio_power_adapter.c and check register addresses, unit conversion, the 10-minute
health cadence, failure handling and that nothing is written.
"""
from pathlib import Path
import subprocess
import tempfile

ROOT = Path(__file__).resolve().parents[1]
SRC = 'components/read_pico_pmu/metalio_power_adapter.c'

UNIT = r'''
#include <assert.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include "metalio_gauge.h"
typedef int esp_err_t;
#define ESP_OK 0
#define ESP_FAIL -1
static uint16_t regs[256]; static int reads[256]; static int fail_reg=-1;
static esp_err_t metalio_read(unsigned a,unsigned r,void *out,size_t n){
    assert(a==0x55&&n==2); ++reads[r]; if((int)r==fail_reg)return ESP_FAIL;
    uint8_t *p=out; p[0]=regs[r]&255; p[1]=regs[r]>>8; return ESP_OK;
}
static int notes; static int last_avg; static unsigned last_rem; static bool last_dsg;
static void metalio_power_note_gauge(int64_t now,int avg,unsigned rem,bool dsg){(void)now;++notes;last_avg=avg;last_rem=rem;last_dsg=dsg;}
'''


def build_unit():
    src = (ROOT / SRC).read_text()
    start = src.index('static metalio_gauge_t s_gauge;')
    end = src.index('static void battery(void) {')
    return UNIT + src[start:end] + r'''
int main(void){
    metalio_gauge_t g;
    assert(!metalio_gauge_get(&g));
    regs[0x0a]=0x0001; regs[0x06]=2982; regs[0x10]=1200; regs[0x12]=1480; regs[0x14]=(uint16_t)-35;
    regs[0x16]=2057; regs[0x18]=65535; regs[0x2e]=98; regs[0x2a]=17; regs[0x3c]=1500;
    gauge_sample(1,false);
    assert(metalio_gauge_get(&g)&&g.seq==1&&g.average_ma==-35&&g.time_to_empty==2057&&g.time_to_full==METALIO_GAUGE_TIME_NONE);
    assert(g.remaining_mah==1200&&g.full_mah==1480&&g.temp_decic==250&&!g.full&&!g.plugged);
    assert(g.health_valid&&g.health_percent==98&&g.cycles==17&&g.design_mah==1500);
    assert(notes==1&&last_avg==-35&&last_rem==1200&&last_dsg);
    // Health registers only every 10 minutes.
    gauge_sample(1+599999999,false); assert(reads[0x2e]==1);
    gauge_sample(1+600000000,false); assert(reads[0x2e]==2);
    // Plugged and FC: full, not discharging.
    regs[0x0a]=0x0200; regs[0x14]=12; gauge_sample(700000000,true);
    assert(metalio_gauge_get(&g)&&g.full&&g.plugged&&!last_dsg);
    // A failed core read invalidates the sample, keeps health, reports nothing.
    fail_reg=0x14; int before=notes; gauge_sample(800000000,false);
    assert(!metalio_gauge_get(&g)&&notes==before&&!g.full&&g.health_valid); fail_reg=-1;
    // Invalid health (SOH > 100) is rejected and retried on the next sample.
    regs[0x2e]=250; gauge_sample(2000000000,false); assert(metalio_gauge_get(&g)&&!g.health_valid);
    regs[0x2e]=97; gauge_sample(2000000001,false); assert(metalio_gauge_get(&g)&&g.health_valid&&g.health_percent==97);
    assert(!metalio_gauge_get(NULL));
    puts("PASS BQ27220 snapshot: addresses/units, 10-min health cadence, plugged+FC full, failed reads invalidate, SOH bound, read-only");
    return 0;
}
'''


def main():
    with tempfile.TemporaryDirectory() as d:
        p = Path(d)
        (p / 'test.c').write_text(build_unit())
        subprocess.run(['cc', '-std=gnu11', '-Wall', '-Wextra', '-Werror', '-fsanitize=undefined,address',
                        '-fno-sanitize-recover=all', f'-I{ROOT / "components/read_pico_pmu/include"}',
                        str(p / 'test.c'), '-o', str(p / 'test')], check=True)
        subprocess.run([str(p / 'test')], check=True)


if __name__ == '__main__':
    main()
