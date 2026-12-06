/* SPDX-License-Identifier: Apache-2.0
 * 中文：真实边缘手势的阈值、取消和释放归属检查。/ English: Real edge-gesture thresholds, cancellation and release ownership.
 */
#include "ui_quick_menu.h"
#include "ui_quick_presets.h"
#include <string.h>
#include <assert.h>
#include <stdio.h>
int ui_key_hit_test(uint16_t x,uint16_t y){(void)x;return y>1216?0:-1;}
int epd_rotated_display_width(void){return 684;}
int epd_rotated_display_height(void){return 1216;}
static ui_quick_menu_t menu;
static int64_t time_ms;
static ui_quick_action_t feed(int x,int y,int count,bool pressed,bool released,bool allowed,bool owned){
 cst836u_touch_t touch={.x=x,.y=y,.count=count,.touched=count!=0};
 app_ctx_t ctx={.touch=&touch,.now_ms=time_ms,.pressed=pressed,.released=released};
 ui_quick_action_t action;
 assert(ui_quick_menu_feed(&menu,&ctx,allowed,&action)==owned);return action;
}
static void open(void){ui_quick_menu_reset(&menu);time_ms=0;
 assert(feed(300,32,1,true,false,true,true)==UI_QUICK_NONE);
 time_ms=1499;assert(feed(300,91,1,false,false,true,true)==UI_QUICK_NONE&&!menu.open);
 time_ms=1500;assert(feed(300,92,1,false,false,true,true)==UI_QUICK_OPEN&&menu.open);
 assert(feed(300,92,1,false,false,true,true)==UI_QUICK_NONE);
 assert(feed(300,92,0,false,true,true,true)==UI_QUICK_NONE);
}
int main(void){
 ui_quick_menu_reset(&menu);assert(feed(300,33,1,true,false,true,false)==UI_QUICK_NONE);
 open();assert(feed(300,700,1,true,false,true,true)==UI_QUICK_NONE);
 assert(feed(300,700,0,false,true,true,true)==UI_QUICK_CLOSE&&!menu.open);
 assert(feed(300,700,0,false,false,true,false)==UI_QUICK_NONE);
 ui_quick_menu_reset(&menu);time_ms=0;feed(300,20,1,true,false,true,true);time_ms=1501;
 assert(feed(300,92,1,false,false,true,true)==UI_QUICK_NONE&&!menu.open);feed(300,92,0,false,true,true,true);
 ui_quick_menu_reset(&menu);time_ms=0;feed(300,20,1,true,false,true,true);
 assert(feed(350,92,1,false,false,true,true)==UI_QUICK_NONE&&!menu.open);feed(350,92,0,false,true,true,true);
 open();feed(100,152,1,true,false,true,true);assert(feed(100,152,2,false,false,true,true)==UI_QUICK_NONE);
 assert(feed(100,152,0,false,true,true,true)==UI_QUICK_NONE&&menu.open);
 feed(100,152,1,true,false,true,true);ui_quick_menu_cancel_input(&menu);
 assert(feed(100,152,0,false,true,true,true)==UI_QUICK_NONE&&menu.open);
 feed(100,152,1,true,false,true,true);assert(feed(165,152,1,false,false,true,true)==UI_QUICK_NONE);
 assert(feed(165,152,0,false,true,true,true)==UI_QUICK_NONE);
 feed(100,152,1,true,false,true,true);assert(feed(100,152,0,false,true,true,true)==UI_QUICK_WIFI);
 feed(300,220,1,true,false,true,true);assert(feed(300,160,1,false,false,true,true)==UI_QUICK_CLOSE);
 assert(feed(300,160,0,false,true,true,true)==UI_QUICK_NONE);
 open();assert(feed(0,1250,1,true,false,true,true)==UI_QUICK_CLOSE);
 feed(0,1250,0,false,true,true,true);
 open();assert(feed(0,0,0,false,false,false,true)==UI_QUICK_CLOSE&&!menu.open);
 open();feed(261,312,1,true,false,true,true);assert(feed(261,312,0,false,true,true,true)==UI_QUICK_FRONTLIGHT);
 assert(feed(112,432,1,true,false,true,true)==UI_QUICK_BRIGHTNESS&&menu.slider_value==0);
 assert(feed(352,432,1,false,false,true,true)==UI_QUICK_BRIGHTNESS&&menu.slider_value==20);
 assert(menu.slider_position==120);
 assert(feed(350,432,1,false,false,true,true)==UI_QUICK_BRIGHTNESS&&menu.slider_position==119&&menu.slider_value==20);
 assert(feed(352,432,1,false,false,true,true)==UI_QUICK_BRIGHTNESS&&menu.slider_position==120);
 assert(feed(352,600,1,false,false,true,true)==UI_QUICK_NONE&&menu.open);
 assert(feed(683,0,1,false,false,true,true)==UI_QUICK_BRIGHTNESS&&menu.slider_value==100&&menu.open);
 assert(feed(0,0,0,false,true,true,true)==UI_QUICK_LIGHT_COMMIT&&menu.open&&!menu.tracking);
 assert(feed(352,496,1,true,false,true,true)==UI_QUICK_WARMTH&&menu.slider_value==50);
 assert(feed(352,496,2,false,false,true,true)==UI_QUICK_NONE);
 assert(feed(352,496,0,false,true,true,true)==UI_QUICK_NONE&&menu.open);
 assert(feed(592,496,1,true,false,true,true)==UI_QUICK_WARMTH&&menu.slider_value==100);
 ui_quick_menu_cancel_input(&menu);assert(feed(592,496,0,false,true,true,true)==UI_QUICK_NONE&&menu.open);
 for(int i=0;i<UI_QUICK_BUTTON_COUNT;i++) {
  static const ui_quick_action_t actions[]={UI_QUICK_WIFI,UI_QUICK_BLUETOOTH,UI_QUICK_KOSYNC,UI_QUICK_FULL,UI_QUICK_LOCK,UI_QUICK_FRONTLIGHT,UI_QUICK_ROTATE,UI_QUICK_INVERT};
  feed(UI_QUICK_CENTER_X(i),UI_QUICK_CENTER_Y(i),1,true,false,true,true);
  assert(feed(UI_QUICK_CENTER_X(i),UI_QUICK_CENTER_Y(i),0,false,true,true,true)==actions[i]);
 }
 /* 滑杆图标：点按切换预设，不捕获滑杆。/ Slider icons: a tap cycles presets without capturing a slider. */
 open();assert(feed(68,432,1,true,false,true,true)==UI_QUICK_NONE);
 assert(feed(68,432,0,false,true,true,true)==UI_QUICK_LIGHT_PRESET&&menu.open);
 assert(feed(60,496,1,true,false,true,true)==UI_QUICK_NONE);
 assert(feed(60,496,0,false,true,true,true)==UI_QUICK_LIGHT_PRESET);
 assert(feed(68,432,1,true,false,true,true)==UI_QUICK_NONE);
 assert(feed(140,432,0,false,true,true,true)==UI_QUICK_NONE);
 assert(!strcmp(ui_quick_preset_next(0,0)->name,"Ấm dịu"));
 assert(!strcmp(ui_quick_preset_next(50,198)->name,"Ban ngày"));
 assert(!strcmp(ui_quick_preset_next(120,60)->name,"Sáng nhất"));
 assert(!strcmp(ui_quick_preset_next(240,120)->name,"Ấm dịu"));
 assert(feed(40,400,1,true,false,true,true)==UI_QUICK_NONE);
 assert(feed(40,400,0,false,true,true,true)==UI_QUICK_NONE);
 puts("PASS: frontlight tap, slider clamp/drag ownership/save-release/multitouch/error cancellation;");
 puts("PASS: 32/33px edge, 60px/1500ms limits, diagonal rejection, upward/outside/back dismissal, multitouch/error/drag cancellation and consumed release");
}
