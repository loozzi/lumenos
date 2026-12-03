#!/usr/bin/env python3
"""Chapter preload host test (1.6.6).

中文：抽取 app_book.c 中真实的 chapter_preload_drop/chapter_preload_tick，验证静止2秒才预载、
PSRAM 不足/面板打开/未预热不预载、失败不重试同章、换目标释放旧预载。
English: extract the real chapter_preload_drop/chapter_preload_tick from app_book.c and check
the 2 s settle, PSRAM/panel/warm vetoes, no retry after a failure and release on target change.
"""
from pathlib import Path
import subprocess
import tempfile
from home_cover_cache_host_test import function

ROOT = Path(__file__).resolve().parents[1]
SRC = ROOT / 'main/apps/app_book.c'

UNIT = r'''
#include <assert.h>
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
typedef int esp_err_t;
#define ESP_OK 0
#define ESP_FAIL -1
#define SIZE_MAX_ ((size_t)-1)
typedef struct { char *utf8; size_t len; } html_text_t;
typedef struct { bool touched; } touch_t;
typedef struct { int64_t now_ms; touch_t *touch; } app_ctx_t;
enum { READER_PANEL_NONE, READER_PANEL_TOC };
#define MALLOC_CAP_SPIRAM 1
#define MALLOC_CAP_8BIT 2
#define TAG "t"
#define ESP_LOGW(tag,...) do{(void)(tag);if(0)printf(__VA_ARGS__);}while(0)
#define ESP_LOGI(tag,...) do{(void)(tag);if(0)printf(__VA_ARGS__);}while(0)
static int frees, loads; static esp_err_t load_result; static size_t free_psram=16u<<20;
static void html_text_free(html_text_t *t){ if(t->utf8){free(t->utf8);++frees;} t->utf8=NULL; }
static esp_err_t book_chapter_load_blocks_target(size_t i,const char *a,size_t s,size_t *o,html_text_t *out){
    (void)i;(void)a;(void)s;*o=0;++loads;if(load_result!=ESP_OK)return load_result;out->utf8=malloc(4);out->len=3;return ESP_OK;}
static size_t heap_caps_get_free_size(unsigned caps){(void)caps;return free_psram;}
static int64_t esp_timer_get_time(void){return 0;}
static uint32_t ttf_font_family_generation(void){return 7;}
static const char *ttf_font_path(void){return "/f.ttf";}
static void copy_text(char *d,size_t n,const char *s){snprintf(d,n,"%s",s);}
static const char *esp_err_to_name(esp_err_t e){(void)e;return "e";}
static size_t s_page=10, s_chapter=3; static bool s_chapter_warm_done=true, s_open_in_progress, notes;
static int s_reader_panel=READER_PANEL_NONE; static struct { bool open; } s_reader_choice;
static bool book_notes_active(void){return notes;}
#define CHAPTER_PRELOAD_SETTLE_MS 2000
#define CHAPTER_PRELOAD_MIN_PSRAM (8u * 1024u * 1024u)
static struct { html_text_t text; size_t chapter; uint32_t font_generation; char font_path[192]; bool valid; bool failed; }
    s_chapter_preload = {.chapter = SIZE_MAX};
''' + function('chapter_preload_drop', SRC) + '\n' + 'static int64_t s_chapter_preload_settle;\n' \
    'static size_t s_chapter_preload_seen_page = SIZE_MAX, s_chapter_preload_seen_chapter = SIZE_MAX;\n' \
    + function('chapter_preload_tick', SRC) + r'''
int main(void){
    touch_t touch={0}; app_ctx_t c={.now_ms=1000,.touch=&touch};
    chapter_preload_tick(&c,4); assert(loads==0);              // first sight arms the settle timer
    c.now_ms=2999; chapter_preload_tick(&c,4); assert(loads==0);
    touch.touched=true; c.now_ms=3000; chapter_preload_tick(&c,4); assert(loads==0); touch.touched=false;
    c.now_ms=4999; chapter_preload_tick(&c,4); assert(loads==0);
    s_chapter_warm_done=false; c.now_ms=5000; chapter_preload_tick(&c,4); assert(loads==0); s_chapter_warm_done=true;
    s_reader_panel=READER_PANEL_TOC; chapter_preload_tick(&c,4); assert(loads==0); s_reader_panel=READER_PANEL_NONE;
    notes=true; chapter_preload_tick(&c,4); assert(loads==0); notes=false;
    free_psram=(8u<<20)-1; chapter_preload_tick(&c,4); assert(loads==0); free_psram=16u<<20;
    chapter_preload_tick(&c,SIZE_MAX); assert(loads==0);
    chapter_preload_tick(&c,4); assert(loads==1 && s_chapter_preload.valid && s_chapter_preload.chapter==4);
    assert(s_chapter_preload.font_generation==7 && !strcmp(s_chapter_preload.font_path,"/f.ttf"));
    chapter_preload_tick(&c,4); assert(loads==1);                // no reload once held
    load_result=ESP_FAIL; chapter_preload_tick(&c,2);              // target moved: release, then try the new one
    assert(frees==1 && loads==2 && !s_chapter_preload.valid && s_chapter_preload.failed && s_chapter_preload.chapter==2);
    chapter_preload_tick(&c,2); assert(loads==2);                // no retry for the same chapter
    load_result=ESP_OK; chapter_preload_tick(&c,4); assert(loads==3 && s_chapter_preload.valid);
    s_page=11; c.now_ms=6000; chapter_preload_tick(&c,4); assert(loads==3 && s_chapter_preload.valid); // turn re-arms only
    chapter_preload_drop(); assert(frees==2 && s_chapter_preload.chapter==SIZE_MAX);
    puts("PASS chapter preload: 2 s settle, touch/warm/panel/notes/PSRAM vetoes, single load, release on retarget, no retry after failure");
    return 0;
}
'''


def main():
    with tempfile.TemporaryDirectory() as d:
        p = Path(d)
        (p / 'test.c').write_text(UNIT)
        subprocess.run(['cc', '-std=gnu11', '-Wall', '-Wextra', '-Werror', '-Wno-unused-function',
                        '-fsanitize=undefined,address', '-fno-sanitize-recover=all',
                        str(p / 'test.c'), '-o', str(p / 'test')], check=True)
        subprocess.run([str(p / 'test')], check=True)


if __name__ == '__main__':
    main()
