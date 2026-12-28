#!/usr/bin/env python3
# SPDX-License-Identifier: LicenseRef-Kiikoread-Personal-Study-1.0
"""中文：真实S31音量派发独立于底部自定义键，并保留模态/切页保护。
English: Exercise actual S31 volume routing independently of bottom bindings and with modal/navigation guards.
"""
from pathlib import Path
import os
import re, subprocess, tempfile
from home_cover_cache_host_test import function
root = Path(__file__).resolve().parents[1]
book = root / 'main/apps/app_book.c'
settings = (root / 'main/settings.h').read_text()
a = settings.index('typedef enum {\n    APP_READER_KEY_PREV')
b = settings.index('} app_reader_key_action_t;', a) + len('} app_reader_key_action_t;')
unit = r'''
#include <assert.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
typedef enum {APP_REDRAW_NONE,APP_REDRAW_AREA,APP_REDRAW_PAGE,APP_REDRAW_FULL}app_redraw_t;
struct app_desc;
typedef struct {int64_t now_ms;const struct app_desc *request_app;bool request_menu,request_return;int leaf;}app_ctx_t;
typedef struct app_desc {bool owns_keys;app_redraw_t(*on_key)(app_ctx_t*,int);app_redraw_t(*on_volume)(app_ctx_t*,int);}app_desc_t;
enum {SHELF,READING,TOC,FINISHED,READER_PANEL_NONE,READER_PANEL_TOOLS,READER_PANEL_FONT_SETTINGS,READER_PANEL_FONT_RECOVERY,READER_PANEL_ONLINE_FONTS,READER_PANEL_FONT_PICKER,READER_PANEL_BOOKMARKS};
#define BOOK_FONT_PAGE 9
#define UI_KEY_1 0
#define UI_KEY_3 2
static int s_view=READING,s_reader_panel=READER_PANEL_NONE,s_reader_slider,s_pressed_control;
static bool s_scan_pending,s_clear_confirm,root_visible,usb_busy,online_busy;
static const char *s_text="text";
static struct {bool pending;}s_reader_tap;
static int64_t s_stats_activity_ms;
static int lights;
static int turned,turns,home,fullscreen,refresh,bindings_read,held_cancel,prep,root_key,child_key=-1;
static void reader_indent_hold_cancel(void){++held_cancel;}
static void pause_reader_prep(void){++prep;}
static app_redraw_t turn_page(app_ctx_t *ctx,int direction){(void)ctx;turned=direction;++turns;s_reader_panel=READER_PANEL_NONE;return APP_REDRAW_AREA;}
static app_redraw_t reader_return(app_ctx_t *ctx){(void)ctx;++home;return APP_REDRAW_NONE;}
static app_redraw_t reader_manual_refresh(app_ctx_t *ctx){(void)ctx;++refresh;return APP_REDRAW_FULL;}
static bool main_page_ready(app_ctx_t *ctx,const app_desc_t *app){(void)ctx;(void)app;return root_visible;}
static bool usb_storage_active(void){return usb_busy;}
static bool pico_online_busy(void){return online_busy;}
static app_redraw_t main_key_action(app_ctx_t *ctx,const app_desc_t *app,int key,bool held){(void)ctx;(void)app;assert(!held);root_key=key;return APP_REDRAW_PAGE;}
// 1.7.0+ 阅读页列表、书内查找与完成页的边界。/ Boundaries for reader lists, in-book search and the finished page (1.7.0+).
static struct {bool open;}s_reader_choice;
static int choice_pages,notes_pages,find_pages,finished_backs,inverts,action_menus,locks,holds;
static bool notes_open,find_open,s_toc_jump_open,s_bookmark_edit,s_bookmark_delete_confirm;
static int s_font_page,s_bookmark_page,font_families=20,bookmark_count=13;
typedef struct {int count;}reader_bookmarks_t;
static bool ui_choice_page(void *choice,int direction){(void)choice;(void)direction;++choice_pages;return true;}
static bool book_notes_active(void){return notes_open;}
static void book_notes_cancel(void){notes_open=false;}
static bool book_notes_volume_key(int direction,app_redraw_t *redraw){(void)direction;if(!notes_open)return false;++notes_pages;*redraw=APP_REDRAW_PAGE;return true;}
static bool book_find_active(void){return find_open;}
static app_redraw_t book_find_volume(int direction){(void)direction;++find_pages;return APP_REDRAW_PAGE;}
static app_redraw_t finished_back(void){++finished_backs;return APP_REDRAW_PAGE;}
static int leaves(void){return 3;}
static int ttf_font_family_count(void){return font_families;}
static bool bookmark_load(reader_bookmarks_t *marks){marks->count=bookmark_count;return true;}
static int bookmark_pages(int count){return count?(count+5)/6:1;}
static bool display_toggle_inverted(void){++inverts;return true;}
static void app_action_menu_request(void){++action_menus;}
static void app_lock_request(void){++locks;}
static app_redraw_t control_hold_action(app_ctx_t *ctx,const app_desc_t *app,int key){(void)ctx;(void)app;(void)key;++holds;return APP_REDRAW_NONE;}
'''
unit += settings[a:b] + '\n'
unit += '''
static app_reader_key_action_t volume_bindings[2];
static app_reader_key_action_t app_settings_volume_key_action(unsigned key){return volume_bindings[key];}
static app_redraw_t reader_jump_chapter(app_ctx_t *ctx, int dir){(void)ctx;(void)dir;return APP_REDRAW_NONE;}
static void metalio_frontlight_toggle(void){++lights;}
static void app_book_request_kosync(app_ctx_t *ctx){(void)ctx;}
'''
unit += 'static app_reader_key_action_t bindings[3];\nstatic bool s_reader_return_home;\n'
unit += function('reader_key_action',book)+'\n'
unit += function('app_book_volume_key',book)+'\n'
unit += r'''
static app_redraw_t bottom_key(app_ctx_t *ctx,int key){assert(key==0||key==2);++bindings_read;return reader_key_action(ctx,bindings[key]);}
static app_redraw_t child_on_key(app_ctx_t *ctx,int key){(void)ctx;child_key=key;return APP_REDRAW_PAGE;}
static int volume_event;
static app_redraw_t music_on_volume(app_ctx_t *ctx,int event){(void)ctx;volume_event=event;return APP_REDRAW_AREA;}
static const app_desc_t app_book={.owns_keys=true,.on_key=bottom_key},child={.owns_keys=true,.on_key=child_on_key},no_keys={0};
static const app_desc_t music={.owns_keys=true,.on_key=child_on_key,.on_volume=music_on_volume};
'''
unit += function('volume_key_action',root/'main/app/app_loop.c')+'\n'
unit += r'''
static void reset(void){
 s_view=READING;s_reader_panel=READER_PANEL_NONE;s_reader_slider=2;s_pressed_control=9;
 s_text="text";s_reader_tap.pending=true;s_scan_pending=s_clear_confirm=root_visible=usb_busy=online_busy=false;
 lights=0;s_reader_return_home=false;volume_bindings[0]=APP_READER_KEY_PREV;volume_bindings[1]=APP_READER_KEY_NEXT;
 turns=turned=home=fullscreen=refresh=bindings_read=held_cancel=prep=0;root_key=child_key=-1;
 s_reader_choice.open=notes_open=find_open=s_toc_jump_open=s_bookmark_edit=s_bookmark_delete_confirm=false;
 choice_pages=notes_pages=find_pages=finished_backs=inverts=action_menus=locks=holds=0;s_font_page=s_bookmark_page=0;
}
int main(void){
 app_ctx_t ctx={.now_ms=1234};
 for(int left=APP_READER_KEY_PREV;left<=APP_READER_KEY_NONE;++left)
 for(int right=APP_READER_KEY_PREV;right<=APP_READER_KEY_NONE;++right)
 for(int dir=-1;dir<=1;dir+=2){
  reset();bindings[0]=left;bindings[2]=right;
  assert(volume_key_action(&ctx,&app_book,dir)==APP_REDRAW_AREA);
  assert(turns==1&&turned==dir&&!home&&!fullscreen&&!refresh&&!bindings_read);
  assert(!s_reader_tap.pending&&s_pressed_control==-1&&held_cancel==1&&s_stats_activity_ms==ctx.now_ms);
 }
 reset();volume_bindings[0]=APP_READER_KEY_LIGHT;
 assert(volume_key_action(&ctx,&app_book,-1)==APP_REDRAW_NONE&&lights==1&&!turns);
 reset();volume_bindings[1]=APP_READER_KEY_HOME;
 assert(volume_key_action(&ctx,&app_book,1)==APP_REDRAW_NONE&&home==1&&s_reader_return_home&&!turns);
 reset();bindings[0]=APP_READER_KEY_HOME;bindings[2]=APP_READER_KEY_TOOLS;
 assert(bottom_key(&ctx,0)==APP_REDRAW_NONE&&home==1&&!turns);
 assert(bottom_key(&ctx,2)==APP_REDRAW_PAGE&&s_reader_panel==READER_PANEL_TOOLS&&!turns);
 for(int dir=-1;dir<=1;dir+=2){reset();s_reader_panel=READER_PANEL_TOOLS;assert(volume_key_action(&ctx,&app_book,dir)==APP_REDRAW_AREA&&turned==dir&&s_reader_panel==READER_PANEL_NONE);}
 for(int panel=READER_PANEL_FONT_SETTINGS;panel<=READER_PANEL_ONLINE_FONTS;++panel){
  reset();s_reader_panel=panel;assert(volume_key_action(&ctx,&app_book,1)==APP_REDRAW_NONE);
  assert(!turns&&!bindings_read&&s_reader_panel==panel&&s_pressed_control==9);
 }
 for(int guard=0;guard<10;++guard){
  reset();ctx.request_app=NULL;ctx.request_menu=ctx.request_return=false;
  if(guard==0)s_text=NULL;if(guard==1)s_scan_pending=true;if(guard==2)s_clear_confirm=true;
  if(guard==3)usb_busy=true;if(guard==4)online_busy=true;if(guard==5)ctx.request_app=&child;
  if(guard==6)ctx.request_menu=true;if(guard==7)ctx.request_return=true;
  int direction=guard==8?0:guard==9?2:1;
  app_redraw_t r=direction==2?APP_REDRAW_FULL:volume_key_action(&ctx,&app_book,direction);
  if(direction==2)assert(app_book_volume_key(&ctx,direction,&r));
  assert(r==APP_REDRAW_NONE&&!turns&&!bindings_read);
 }
 ctx=(app_ctx_t){.now_ms=2345};
 for(int dir=-1;dir<=1;dir+=2){
  reset();s_view=SHELF;root_visible=true;assert(volume_key_action(&ctx,&app_book,dir)==APP_REDRAW_PAGE&&root_key==(dir<0?0:2)&&!turns&&!bindings_read);
  reset();s_view=TOC;assert(volume_key_action(&ctx,&child,dir)==APP_REDRAW_PAGE&&child_key==(dir<0?0:2)&&!turns);
  reset();assert(volume_key_action(&ctx,&no_keys,dir)==APP_REDRAW_NONE);
 }
 // 列表与覆盖层先消费音量键，不触发翻页快捷方式。/ Lists and overlays consume volume before page shortcuts.
 ctx=(app_ctx_t){.now_ms=3456};
 reset();notes_open=true;assert(volume_key_action(&ctx,&app_book,1)==APP_REDRAW_PAGE&&notes_pages==1&&!turns);
 reset();find_open=true;assert(volume_key_action(&ctx,&app_book,-1)==APP_REDRAW_PAGE&&find_pages==1&&!turns);
 reset();s_reader_choice.open=true;assert(volume_key_action(&ctx,&app_book,1)==APP_REDRAW_PAGE&&choice_pages==1&&!turns);
 reset();s_reader_panel=READER_PANEL_FONT_PICKER;assert(volume_key_action(&ctx,&app_book,1)==APP_REDRAW_PAGE&&s_font_page==1);
 assert(volume_key_action(&ctx,&app_book,1)==APP_REDRAW_PAGE&&s_font_page==2&&volume_key_action(&ctx,&app_book,1)==APP_REDRAW_NONE&&s_font_page==2&&!turns);
 reset();s_reader_panel=READER_PANEL_BOOKMARKS;assert(volume_key_action(&ctx,&app_book,-1)==APP_REDRAW_NONE&&!s_bookmark_page);
 assert(volume_key_action(&ctx,&app_book,1)==APP_REDRAW_PAGE&&s_bookmark_page==1&&!turns);
 reset();s_reader_panel=READER_PANEL_BOOKMARKS;s_bookmark_edit=true;assert(volume_key_action(&ctx,&app_book,1)==APP_REDRAW_NONE&&!s_bookmark_page);
 reset();s_view=TOC;ctx.leaf=0;assert(volume_key_action(&ctx,&app_book,1)==APP_REDRAW_PAGE&&ctx.leaf==1);
 assert(volume_key_action(&ctx,&app_book,-1)==APP_REDRAW_PAGE&&!ctx.leaf&&volume_key_action(&ctx,&app_book,-1)==APP_REDRAW_NONE);
 s_toc_jump_open=true;assert(volume_key_action(&ctx,&app_book,1)==APP_REDRAW_NONE&&!ctx.leaf);
 reset();s_view=FINISHED;assert(volume_key_action(&ctx,&app_book,1)==APP_REDRAW_NONE&&volume_key_action(&ctx,&app_book,-1)==APP_REDRAW_PAGE&&finished_backs==1);
 // 正文的快捷方式：反色、动作菜单、锁屏；按住音量走长按路径。/ Body shortcuts: invert, action menu, lock; held volume uses the hold path.
 reset();volume_bindings[1]=APP_READER_KEY_INVERT;assert(volume_key_action(&ctx,&app_book,1)==APP_REDRAW_FULL&&inverts==1);
 reset();volume_bindings[0]=APP_READER_KEY_ACTION_MENU;assert(volume_key_action(&ctx,&app_book,-1)==APP_REDRAW_NONE&&action_menus==1);
 reset();volume_bindings[0]=APP_READER_KEY_LOCK;assert(volume_key_action(&ctx,&app_book,-1)==APP_REDRAW_NONE&&locks==1&&!turns);
 reset();assert(volume_key_action(&ctx,&app_book,2)==APP_REDRAW_NONE&&holds==1&&!turns);
 reset();
 for(int event=-2;event<=2;++event){
  if(!event)continue;
  assert(volume_key_action(&ctx,&music,event)==APP_REDRAW_AREA&&volume_event==event);
  assert(child_key==-1&&!holds&&!turns);
 }
 usb_busy=true;volume_event=0;
 assert(volume_key_action(&ctx,&music,1)==APP_REDRAW_NONE&&!volume_event);
 puts("PASS: actual S31 volume routing and reader actions: all49 bottom binding pairs, independent volume shortcuts including Home/light, unchanged custom bottom actions, tools closing, modal/missing-book/scan/navigation/USB/OTA guards and root/child delegation");
}
'''
sanitizers=[] if os.environ.get('HOST_TEST_SANITIZERS')=='0' else ['-fsanitize=address,undefined']
with tempfile.TemporaryDirectory() as tmp:
    path=Path(tmp)/'test.c';path.write_text(unit)
    exe=path.with_suffix('')
    subprocess.run(['cc','-std=gnu11','-Wall','-Wextra','-Werror','-Wno-misleading-indentation',*sanitizers,str(path),'-o',str(exe)],check=True)
    subprocess.run([str(exe)],check=True)
