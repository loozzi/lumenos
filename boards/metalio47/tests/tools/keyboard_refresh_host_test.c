/* SPDX-License-Identifier: Apache-2.0
 * 中文：实际 QWERTY/Telex 键盘的增量绘制须与完整绘制相同，且推屏范围包住所有变化像素。
 * English: Actual QWERTY/Telex keyboard incremental paint must equal a fresh render and contain every
 * changed pixel.
 */
#include "../main/ui/ui_keyboard.c"
#include <assert.h>
#include <stdint.h>
#define WIDTH 684
#define HEIGHT 1102
#define BYTES (WIDTH * HEIGHT)
int html_test_fail_after = -1;
static unsigned haptic_requests, haptic_pulses;
static bool haptic_enabled=true;
int metalio_haptic_click(void){++haptic_requests;if(haptic_enabled)++haptic_pulses;return 0;}
static unsigned width_calls, text_calls;
static void pixel(uint8_t *fb,int x,int y,uint8_t gray) { assert(x>=0&&x<WIDTH&&y>=0&&y<HEIGHT);fb[y*WIDTH+x]=gray; }
static bool inside(EpdRect r,int radius,int x,int y) {
    if(x<r.x||x>=r.x+r.width||y<r.y||y>=r.y+r.height)return false;
    int cx=x<r.x+radius?r.x+radius-1:x>=r.x+r.width-radius?r.x+r.width-radius:x;
    int cy=y<r.y+radius?r.y+radius-1:y>=r.y+r.height-radius?r.y+r.height-radius:y;
    return (x-cx)*(x-cx)+(y-cy)*(y-cy)<=radius*radius;
}
void epd_fill_rect(EpdRect r,uint8_t gray,uint8_t *fb){for(int y=r.y;y<r.y+r.height;y++)for(int x=r.x;x<r.x+r.width;x++)pixel(fb,x,y,gray);}
void ui_fill_round_rect(uint8_t *fb,EpdRect r,int radius,uint8_t gray){for(int y=r.y;y<r.y+r.height;y++)for(int x=r.x;x<r.x+r.width;x++)if(inside(r,radius,x,y))pixel(fb,x,y,gray);}
void ui_draw_round_rect(uint8_t *fb,EpdRect r,int radius,uint8_t gray){EpdRect inner={r.x+1,r.y+1,r.width-2,r.height-2};for(int y=r.y;y<r.y+r.height;y++)for(int x=r.x;x<r.x+r.width;x++)if(inside(r,radius,x,y)&&!inside(inner,radius>0?radius-1:0,x,y))pixel(fb,x,y,gray);}
void epd_draw_line(int x,int y,int xx,int yy,uint8_t gray,uint8_t *fb){int dx=abs(xx-x),sx=x<xx?1:-1,dy=-abs(yy-y),sy=y<yy?1:-1,e=dx+dy;for(;;){pixel(fb,x,y,gray);if(x==xx&&y==yy)break;int ee=2*e;if(ee>=dy){e+=dy;x+=sx;}if(ee<=dx){e+=dx;y+=sy;}}}
bool ui_rect_hit(EpdRect r,uint16_t x,uint16_t y){return x>=r.x&&x<r.x+r.width&&y>=r.y&&y<r.y+r.height;}
EpdRect ui_rect_union(EpdRect a,EpdRect b){int x=a.x<b.x?a.x:b.x,y=a.y<b.y?a.y:b.y,r=a.x+a.width>b.x+b.width?a.x+a.width:b.x+b.width,d=a.y+a.height>b.y+b.height?a.y+a.height:b.y+b.height;return(EpdRect){x,y,r-x,d-y};}
void ui_clear_rect_fast(uint8_t *fb,EpdRect r){epd_fill_rect(r,UI_GRAY_WHITE,fb);}
int ui_text_effective_px(int px){return px;}
int ui_text_fixed_width_px(int px,const char *text){++width_calls;int width=0;for(const unsigned char *p=(const unsigned char*)text;*p;p++)if((*p&192)!=128)width+=*p>=128?px:px/2;return width;}
int ui_text_fixed_context_width_px(int px,const char *text,const char *sample){(void)sample;return ui_text_fixed_width_px(px,text);}
void ui_text_fixed_vc(uint8_t *fb,int x,int y,int px,const char *text,enum EpdFontFlags align,bool inverse){
 ++text_calls;int width=ui_text_fixed_width_px(px,text);if(align==EPD_DRAW_ALIGN_CENTER)x-=width/2;else if(align==EPD_DRAW_ALIGN_RIGHT)x-=width;
 for(const unsigned char *p=(const unsigned char*)text;*p;p++)if((*p&192)!=128){int advance=*p>=128?px:px/2;for(int j=0;j<px/2;j++)for(int i=1;i<advance-1;i++)if((i+j+*p)%4)pixel(fb,x+i,y-px/4+j,inverse?255:0);x+=advance;}
}
void ui_text_fixed_context_vc(uint8_t *fb,int x,int y,int px,const char *text,const char *sample,enum EpdFontFlags align,bool inverse){(void)sample;ui_text_fixed_vc(fb,x,y,px,text,align,inverse);}
static uint8_t *fb,*reference,*previous;
static char value[121];static ui_text_edit_t edit;static const EpdRect field={36,243,612,82};
static unsigned updates,layouts,settles;
static ui_keyboard_update_t last_update;
static void fresh(uint8_t *pixels){memset(pixels,255,BYTES);ui_text_input_draw(pixels,&edit,field,28,false,NULL);ui_keyboard_draw(pixels,560);}
static void repaint(bool force){
 memcpy(previous,fb,BYTES);ui_keyboard_update_t update=ui_keyboard_update(fb,560,field,28,false,NULL,force);fresh(reference);
 for(int y=0;y<HEIGHT;y++)for(int x=0;x<WIDTH;x++){
  if(fb[y*WIDTH+x]!=reference[y*WIDTH+x]){fprintf(stderr,"stale input pixel at %d,%d: %u vs %u\n",x,y,fb[y*WIDTH+x],reference[y*WIDTH+x]);abort();}
  if(fb[y*WIDTH+x]!=previous[y*WIDTH+x])assert(ui_rect_hit(update.area,x,y));
 }
 if(update.area.width)updates++;
 if(update.layout)layouts++;
 last_update=update;
 if(update.settle){
  assert(!update.field&&!update.layout&&update.area.x==24&&update.area.y==612&&update.area.width==636&&update.area.height==114);
  ++settles;
 }
}
static void key(int x,int y){ui_keyboard_result_t result=ui_keyboard_tap(x,y,560,1000+(int64_t)updates*100);if(result==UI_KEYBOARD_CHANGED)repaint(false);}
static void begin(bool ascii){value[0]=0;ui_text_edit_init(&edit,value,sizeof(value));ui_keyboard_begin(&edit,ascii);fresh(fb);}
/* refresh-only: system_keyboard_bounds_host_test.py reuses everything above. */
static bool abc_setting; static unsigned abc_saves;
bool app_settings_keyboard_abc(void){return abc_setting;}
bool app_settings_set_keyboard_abc(bool abc){abc_setting=abc;++abc_saves;return true;}
static const char *rows[]={"qwertyuiop","asdfghjkl","zxcvbnm"};
static void letter(char c){
 for(int r=0;r<3;r++){const char *p=strchr(rows[r],c);if(!p)continue;int left=!r?24:r==1?55:117;key(left+(int)(p-rows[r])*64+28,740+r*78+34);return;}
 assert(!"letter");
}
static void type(const char *t){for(;*t;t++){if(*t==' ')key(300,1020);else letter(*t);}}
int main(void){
 fb=malloc(BYTES);reference=malloc(BYTES);previous=malloc(BYTES);assert(fb&&reference&&previous);
 begin(true);
 // Shift上箭头顶点真实可见；大写反白且仍输出大写，增量绘制等于完整绘制。
 // The Shift tip is visible, uppercase inverts it and still types capitals with exact incremental paint.
 assert(fb[914*684+64]==0);
 key(64,930);assert(s_upper&&fb[914*684+64]==255);
 key(26,742);assert(!strcmp(value,"Q"));
 key(64,930);assert(!s_upper&&fb[914*684+64]==0);
 begin(true);
 // 按下不输入，反馈范围只含该键；松开复原，滑出取消不误输入。
 // Press commits nothing, paints only its key, and restores on release/cancel.
 assert(ui_keyboard_press(26,742,560,0));unsigned old_layouts=layouts;repaint(false);assert(layouts==old_layouts&&!value[0]);
 assert(haptic_requests==1&&haptic_pulses==1);
 assert(ui_keyboard_release());key(26,742);assert(!strcmp(value,"q"));
 assert(haptic_requests==1); // 松手提交不能再震一次。/ Release commits without another click.
 assert(ui_keyboard_press(26,742,560,100));repaint(false);assert(ui_keyboard_release());repaint(false);assert(!strcmp(value,"q"));
 assert(haptic_requests==2&&haptic_pulses==2);
 assert(!ui_keyboard_press(-1,742,560,200)&&!ui_keyboard_press(5,500,560,200)&&haptic_requests==2);
 haptic_enabled=false;assert(ui_keyboard_press(64,930,560,300));assert(haptic_requests==3&&haptic_pulses==2);
 assert(ui_keyboard_release());repaint(false);haptic_enabled=true;
 ui_keyboard_end();assert(!ui_keyboard_press(26,742,560,400)&&haptic_requests==3);
 begin(true);
 for(int i=0;i<70;i++)key(26+(i%10)*64,742);
 assert(strlen(value)==70);
 for(int i=0;i<65;i++)key(600,930);
 assert(strlen(value)==5);
 unsigned before=text_calls;key(28,742);assert(text_calls-before<120); // 含对照完整绘制。/ Includes the reference full paint.
 // 数字页、符号两页、返回字母，换页不留旧键。/ Digits, both symbol pages and back to letters leave no stale keys.
 key(60,1020);assert(s_panel==1&&last_update.layout);key(26,742);assert(value[strlen(value)-1]=='1');
 key(170,1020);assert(s_panel==2);key(170,1020);assert(s_panel==3);key(26,742);
 key(60,1020);assert(s_panel==0);key(60,1020);assert(s_panel==1);
 // 符号页的“Xóa”清空整段，⌫ 只删一个字。/ The panel “Xóa” clears everything; ⌫ removes one character.
 key(620,930);size_t left=strlen(value);key(560,930);assert(!value[0]&&left);key(60,1020);
 assert(ui_text_input_tap(&edit,field,28,false,NULL,550,285));repaint(true);
 // 密码框固定 ABC：TELEX 键无效且不写设置。/ Password fields stay ABC: the TELEX key is inert and never saves.
 unsigned saves=abc_saves;ui_keyboard_tap(60,580,560,0);assert(abc_saves==saves&&!s_telex);
 type("vieetj");assert(!strcmp(value,"vieetj"));
 // 普通输入默认 Telex：组字替换整个单词，增量绘制仍与完整绘制一致。
 // Normal input defaults to Telex: composing replaces the word and incremental paint still matches.
 abc_setting=false;begin(false);assert(s_telex);
 type("vieetj nam");assert(!strcmp(value,"việt nam"));
 // 中途光标：在第一个词后补声调，再退格到词中继续组字。/ Mid-text caret: add a tone after the first word, then backspace and keep composing.
 strcpy(value,"tieng viet");ui_text_edit_place(&edit,5);fresh(fb);
 type("s");assert(!strcmp(value,"tiéng viet"));
 key(600,930);assert(!strcmp(value,"tién viet"));type("g");assert(!strcmp(value,"tiéng viet"));
 // 切到 ABC 会保存设置并重画布局，之后不再组字。/ Switching to ABC saves, repaints the layout and stops composing.
 saves=abc_saves;key(60,580);assert(!s_telex&&abc_setting&&abc_saves==saves+1&&last_update.layout);
 ui_text_edit_place(&edit,strlen(value));type(" aa");assert(!strcmp(value,"tiéng viet aa"));
 key(60,580);assert(s_telex&&!abc_setting);
 // 按住 ⌫ 连删：每步都有反馈，不切布局。/ Held backspace repeats with feedback and no layout switch.
 begin(true);for(int i=0;i<6;i++)key(26+i*64,742);
 ui_keyboard_hold_start(610,930,560,0);
 unsigned before_hold=haptic_requests;
 for(int i=0;i<6;i++){assert(ui_keyboard_hold_tick(true,610,930,500+i*120)==UI_KEYBOARD_CHANGED);old_layouts=layouts;repaint(false);assert(layouts==old_layouts);}
 assert(haptic_requests==before_hold+6&&!value[0]);
 assert(ui_keyboard_hold_tick(true,610,930,1300)==UI_KEYBOARD_NONE); // 空了就停。/ Stops once empty.
 // 按住连删期间保持反馈，不切布局；最后松开只还原删除键。
 // Held-repeat keeps feedback; releasing restores only backspace without a layout update.
 begin(true);strcpy(value,"abcde");ui_text_edit_place(&edit,5);fresh(fb);
 assert(ui_keyboard_press(610,930,560,0));repaint(false);
 for(int i=0;i<3;i++){assert(ui_keyboard_hold_tick(true,610,930,500+i*120)==UI_KEYBOARD_CHANGED);repaint(false);}
 assert(ui_keyboard_hold_tick(true,700,930,900)==UI_KEYBOARD_NONE); // 滑出取消。/ Sliding off cancels.
 assert(ui_keyboard_release());repaint(false);assert(!strcmp(value,"ab"));
 // 只移动光标不应重画键盘。/ Caret movement leaves the keys alone.
 assert(ui_text_input_tap(&edit,field,28,false,NULL,550,285));
 ui_keyboard_update_t update=ui_keyboard_update(fb,560,field,28,false,NULL,true);
 assert(update.field&&!update.layout&&update.area.y==field.y&&update.area.height==field.height);
 // 已无候选栏：空闲不整理，也不翻页。/ No candidate strip any more: idle never settles and paging is inert.
 assert(ui_keyboard_idle_tick(false,0)==UI_KEYBOARD_NONE&&ui_keyboard_idle_tick(false,100000)==UI_KEYBOARD_NONE);
 assert(!ui_keyboard_page(1)&&!ui_keyboard_page(-1)&&!ui_keyboard_pending()&&settles==0);
 ui_keyboard_end();free(fb);free(reference);free(previous);
 printf("keyboard incremental paint: PASS (%u updates, %u layout switches; pixel-equivalent, no stale keys)\n",updates,layouts);
}
