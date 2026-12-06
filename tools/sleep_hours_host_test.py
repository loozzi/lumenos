#!/usr/bin/env python3
"""中文：实际睡眠小时设置的边界、NVS失败、提交语义与按固件版本重置。
English: Actual sleep-hour bounds, NVS failures, commit semantics and the per-firmware reset."""
from pathlib import Path
import subprocess,tempfile
from home_cover_cache_host_test import function
root=Path(__file__).resolve().parents[1]
src=root/'main/settings.c'
unit=r'''
#include <assert.h>
#include <stdbool.h>
#include <stdint.h>
#include <string.h>
#include <stdio.h>
#define APP_SLEEP_OFF_HOURS_MIN 0
#define APP_SLEEP_OFF_HOURS_MAX 24
#define APP_SLEEP_OFF_HOURS_DEFAULT 0
#define NVS_NS "settings"
#define NVS_KEY_SLEEP_OFF_HOURS "slp_off_h"
#define NVS_READWRITE 1
#define ESP_OK 0
#define ESP_ERR_INVALID_ARG 1
#define TAG "test"
#define ESP_LOGW(...) ((void)0)
typedef int esp_err_t;
typedef int nvs_handle_t;
typedef struct {const char *version;} esp_app_desc_t;
static esp_app_desc_t app_desc={"1.7.0"};
static const esp_app_desc_t *esp_app_get_description(void){return &app_desc;}
static inline const char *esp_err_to_name(esp_err_t e){(void)e;return "err";}
static uint8_t s_sleep_off_hours=APP_SLEEP_OFF_HOURS_DEFAULT;
static int opens,writes,commits,closes,open_error,write_error,commit_error,read_error;
static uint8_t stored,saved;static char marker[32];
static int backup_nvs_open(const char*n,int mode,int *h){(void)n;assert(mode==1);*h=7;++opens;return open_error;}
static int nvs_get_u8(int h,const char*k,uint8_t *v){assert(h==7&&!strcmp(k,"slp_off_h"));*v=stored;return read_error;}
static int nvs_get_str(int h,const char*k,char *out,size_t *size){assert(h==7&&!strcmp(k,"sleep_fw"));if(!marker[0])return 2;snprintf(out,*size,"%s",marker);return 0;}
static int backup_nvs_set_u8(int h,const char*k,uint8_t v){assert(h==7&&!strcmp(k,"slp_off_h"));++writes;if(!write_error)saved=v;return write_error;}
static int backup_nvs_set_str(int h,const char*k,const char *v){assert(h==7&&!strcmp(k,"sleep_fw"));if(!write_error)snprintf(marker,sizeof marker,"%s",v);return write_error;}
static int settings_backup_commit(int h){assert(h==7);++commits;if(!commit_error)stored=saved;return commit_error;}
static void nvs_close(int h){assert(h==7);++closes;}
'''
for name in ('app_settings_sleep_off_hours','app_settings_set_sleep_off_hours','sleep_policy_load'):
    unit+=function(name,src)+'\n'
unit+=r'''
int main(void){
 assert(app_settings_sleep_off_hours()==0);
 for(unsigned h=0;h<256;++h){
  int old=app_settings_sleep_off_hours(),before=opens;
  int e=app_settings_set_sleep_off_hours((uint8_t)h);
  if(h>24){assert(e==ESP_ERR_INVALID_ARG&&opens==before&&app_settings_sleep_off_hours()==old);}
  else assert(e==ESP_OK&&app_settings_sleep_off_hours()==h&&stored==h&&!strcmp(marker,"1.7.0"));
 }
 int old=app_settings_sleep_off_hours();open_error=2;assert(app_settings_set_sleep_off_hours(1)==2&&app_settings_sleep_off_hours()==old);open_error=0;
 int before=commits;write_error=3;assert(app_settings_set_sleep_off_hours(1)==3&&commits==before&&app_settings_sleep_off_hours()==old);write_error=0;
 commit_error=4;assert(app_settings_set_sleep_off_hours(1)==4&&app_settings_sleep_off_hours()==old);commit_error=0;
 assert(app_settings_set_sleep_off_hours(1)==ESP_OK&&saved==1&&app_settings_sleep_off_hours()==1);
 assert(closes==opens-1&&writes>0);
 // 同一固件：保留 0..24，越界回默认。/ Same firmware: keep 0..24, out-of-range falls back to the default.
 for(unsigned h=0;h<256;++h){s_sleep_off_hours=9;stored=(uint8_t)h;sleep_policy_load();assert(app_settings_sleep_off_hours()==(h<=24?h:0));}
 s_sleep_off_hours=9;read_error=2;stored=24;sleep_policy_load();assert(app_settings_sleep_off_hours()==0);read_error=0;
 // 新固件：重置为默认并写入版本标记；写失败时仍用默认。/ New firmware: reset to the default and store the marker; failures still use the default.
 strcpy(marker,"1.6.8");stored=12;sleep_policy_load();assert(app_settings_sleep_off_hours()==0&&stored==0&&!strcmp(marker,"1.7.0"));
 strcpy(marker,"1.6.8");stored=12;commit_error=5;sleep_policy_load();assert(app_settings_sleep_off_hours()==0);commit_error=0;
 open_error=6;s_sleep_off_hours=9;sleep_policy_load();assert(app_settings_sleep_off_hours()==0);open_error=0;
 assert(closes==opens-2); // 两次打开失败不关闭。/ Two failed opens are never closed.
 puts("PASS: actual sleep-hour setting accepts 0..24, defaults 0, commits before RAM update, keeps the previous value on NVS failures and resets once per firmware version");
}
'''
with tempfile.TemporaryDirectory() as d:
 p=Path(d);(p/'test.c').write_text(unit);subprocess.run(['cc','-std=gnu11','-Wall','-Wextra','-Werror','-fsanitize=address,undefined',str(p/'test.c'),'-o',str(p/'test')],check=True);subprocess.run([str(p/'test')],check=True)
