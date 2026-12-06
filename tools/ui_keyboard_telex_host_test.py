"""Keyboard Telex (1.7.0): typing through key taps, re-parse after backspace, literal undo, TELEX/ABC toggle, ascii_only."""
from pathlib import Path
import subprocess
import tempfile

ROOT = Path(__file__).resolve().parents[1]
UI = ROOT / "main/ui"

HEADERS = {
    "epdiy.h": """#pragma once
#include <stdint.h>
#include <stdbool.h>
typedef struct {int x,y,width,height;} EpdRect;
enum {EPD_DRAW_ALIGN_LEFT,EPD_DRAW_ALIGN_CENTER,EPD_DRAW_ALIGN_RIGHT};
void epd_draw_line(int a,int b,int c,int d,uint8_t col,uint8_t *fb);
void epd_fill_rect(EpdRect r,uint8_t c,uint8_t *fb);
""",
    "ui_kit.h": """#pragma once
#include "epdiy.h"
#define UI_LONG_PRESS_MS 500
#define UI_GRAY_WHITE 0xff
#define UI_GRAY_BLACK 0x00
void ui_fill_round_rect(uint8_t *fb,EpdRect r,int radius,uint8_t c);
void ui_draw_round_rect(uint8_t *fb,EpdRect r,int radius,uint8_t c);
void ui_text_fixed_vc(uint8_t *fb,int x,int y,int px,const char *t,int align,bool dark);
EpdRect ui_rect_union(EpdRect a,EpdRect b);
bool ui_rect_hit(EpdRect r,uint16_t x,uint16_t y);
void ui_clear_rect_fast(uint8_t *fb,EpdRect r);
""",
    "read_pico_search.h": "#pragma once\n",
    "metalio_hw.h": "#pragma once\nint metalio_haptic_click(void);\n",
    "settings.h": "#pragma once\n#include <stdbool.h>\nbool app_settings_keyboard_abc(void);\nbool app_settings_set_keyboard_abc(bool abc);\n",
}

MAIN = r"""
#include "ui_keyboard.h"
#include <stdio.h>
#include <string.h>
#include <assert.h>
void epd_draw_line(int a,int b,int c,int d,uint8_t col,uint8_t *fb){(void)a;(void)b;(void)c;(void)d;(void)col;(void)fb;}
void epd_fill_rect(EpdRect r,uint8_t c,uint8_t *fb){(void)r;(void)c;(void)fb;}
void ui_fill_round_rect(uint8_t *fb,EpdRect r,int radius,uint8_t c){(void)fb;(void)r;(void)radius;(void)c;}
void ui_draw_round_rect(uint8_t *fb,EpdRect r,int radius,uint8_t c){(void)fb;(void)r;(void)radius;(void)c;}
static char s_labels[2048];
void ui_text_fixed_vc(uint8_t *fb,int x,int y,int px,const char *t,int align,bool dark){(void)fb;(void)x;(void)y;(void)px;(void)align;(void)dark;
    strncat(s_labels,t,sizeof s_labels-strlen(s_labels)-2);strcat(s_labels,"|");}
EpdRect ui_rect_union(EpdRect a,EpdRect b){(void)b;return a;}
bool ui_rect_hit(EpdRect r,uint16_t x,uint16_t y){return x>=r.x&&x<r.x+r.width&&y>=r.y&&y<r.y+r.height;}
void ui_clear_rect_fast(uint8_t *fb,EpdRect r){(void)fb;(void)r;}
void ui_text_input_draw(uint8_t *fb,const ui_text_edit_t *e,EpdRect f,int px,bool m,const char *s){(void)fb;(void)e;(void)f;(void)px;(void)m;(void)s;}
int metalio_haptic_click(void){return 0;}
static bool s_abc; static int s_saves;
bool app_settings_keyboard_abc(void){return s_abc;}
bool app_settings_set_keyboard_abc(bool abc){s_abc=abc;s_saves++;return true;}

static const char *rows[]={"qwertyuiop","asdfghjkl","zxcvbnm"};
static void key(char c){
    for(int r=0;r<3;r++){const char *p=strchr(rows[r],c);if(!p)continue;
        int left=!r?24:r==1?55:117;ui_keyboard_tap(left+(int)(p-rows[r])*64+28,180+r*78+34,0,0);return;}
    assert(!"key");
}
static void type(const char *s){for(;*s;s++){if(*s==' ')ui_keyboard_tap(300,460,0,0);else key(*s);}}
static void bs(void){ui_keyboard_tap(600,370,0,0);}
static void toggle(void){ui_keyboard_tap(60,20,0,0);}
static void shift(void){ui_keyboard_tap(50,370,0,0);}
#define EXPECT(want) do{if(strcmp(buf,want)){printf("FAIL %d: got '%s' want '%s'\n",__LINE__,buf,want);return 1;}}while(0)
int main(void){
    char buf[64]; ui_text_edit_t e;
    ui_text_edit_init(&e,buf,sizeof buf); buf[0]=0; e.cursor=0;
    ui_keyboard_begin(&e,false);
    type("vieetj nam"); EXPECT("việt nam");
    s_labels[0]=0; ui_keyboard_draw(NULL,0); assert(strstr(s_labels,"TELEX|"));
    buf[0]=0;e.cursor=0; type("tieengs"); EXPECT("tiếng");
    bs(); EXPECT("tiến"); type("g"); EXPECT("tiếng");
    bs(); bs(); EXPECT("tiế"); type("n"); EXPECT("tiến");
    buf[0]=0;e.cursor=0; type("tess"); EXPECT("tes"); type("t"); EXPECT("test");
    buf[0]=0;e.cursor=0; type("hoaf binhf"); EXPECT("hoà bình");
    buf[0]=0;e.cursor=0; shift(); type("d"); shift(); type("daij hojc"); EXPECT("Đại học");
    /* Sửa giữa câu: dời con trỏ về sau "tieng" rồi gõ dấu. / Edit mid-text: move caret after a word and add a tone. */
    strcpy(buf,"tieng viet"); e.cursor=5; type("s"); EXPECT("tiéng viet");
    e.cursor=strlen(buf); type("ej"); EXPECT("tiéng việt");
    /* Tràn bộ đệm giữ nguyên chữ. / Overflow keeps the text. */
    char small[6]; ui_text_edit_t se; ui_text_edit_init(&se,small,sizeof small); small[0]=0; se.cursor=0;
    ui_keyboard_begin(&se,false); for(const char *p="vieet";*p;p++) key(*p);
    if(strcmp(small,"viê")&&strcmp(small,"viêt")){printf("FAIL small '%s'\n",small);return 1;}
    assert(strlen(small)<sizeof small);
    /* ABC: lưu lựa chọn, không biến đổi. / ABC persists and leaves letters alone. */
    ui_keyboard_begin(&e,false); toggle(); assert(s_abc&&s_saves==1);
    buf[0]=0;e.cursor=0; type("aas"); EXPECT("aas");
    s_labels[0]=0; ui_keyboard_draw(NULL,0); assert(strstr(s_labels,"ABC|"));
    ui_keyboard_end(); ui_keyboard_begin(&e,false); buf[0]=0;e.cursor=0; type("aa"); EXPECT("aa");
    toggle(); assert(!s_abc&&s_saves==2); type(" aa"); EXPECT("aa â");
    /* Mật khẩu: luôn ABC, phím chuyển không làm gì. / Passwords stay ABC; the toggle does nothing. */
    ui_keyboard_begin(&e,true); buf[0]=0;e.cursor=0; type("ddaas"); EXPECT("ddaas");
    toggle(); assert(!s_abc&&s_saves==2); type("aa"); EXPECT("ddaasaa");
    puts("ui_keyboard_telex_host_test: OK");
    return 0;
}
"""


def main() -> None:
    with tempfile.TemporaryDirectory() as tmp:
        tmp = Path(tmp)
        for name, text in HEADERS.items():
            (tmp / name).write_text(text)
        (tmp / "t.c").write_text(MAIN)
        exe = tmp / "t"
        subprocess.run(["cc", "-std=c11", "-Wall", "-Wextra", "-Wno-unused-function", "-DDPREADER_BOARD_METALIO47=0",
                        "-I", str(tmp), "-I", str(UI), str(tmp / "t.c"), str(UI / "ui_keyboard.c"),
                        str(UI / "ui_telex.c"), str(UI / "ui_text_edit.c"), "-o", str(exe)], check=True)
        out = subprocess.run([str(exe)], capture_output=True, text=True)
        assert out.returncode == 0, out.stdout + out.stderr
        print(out.stdout.strip())


if __name__ == "__main__":
    main()
