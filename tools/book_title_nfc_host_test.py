"""Title NFC (1.7.0): titles derived from NFD filenames and imported titles are NFC; ASCII and NFC stay unchanged."""
from pathlib import Path
import subprocess
import tempfile

ROOT = Path(__file__).resolve().parents[1]
BOOK = ROOT / "main/book"

NVS = """#pragma once
#include <stdint.h>
#include <stddef.h>
#include "esp_err.h"
#ifndef ESP_ERR_T_DEFINED
typedef int esp_err_t;
#endif
typedef uint32_t nvs_handle_t;
#define ESP_OK 0
#define ESP_ERR_INVALID_ARG 0x102
#define ESP_ERR_INVALID_STATE 0x103
#define ESP_ERR_NVS_NOT_FOUND 0x1102
enum {NVS_READONLY, NVS_READWRITE};
static inline esp_err_t nvs_open(const char *n,int m,nvs_handle_t *h){(void)n;(void)m;(void)h;return 1;}
static inline void nvs_close(nvs_handle_t h){(void)h;}
static inline esp_err_t nvs_get_blob(nvs_handle_t h,const char *k,void *d,size_t *l){(void)h;(void)k;(void)d;(void)l;return 1;}
static inline esp_err_t nvs_set_blob(nvs_handle_t h,const char *k,const void *d,size_t l){(void)h;(void)k;(void)d;(void)l;return 1;}
static inline esp_err_t nvs_commit(nvs_handle_t h){(void)h;return 1;}
static inline esp_err_t nvs_erase_key(nvs_handle_t h,const char *k){(void)h;(void)k;return 1;}
"""

MAIN = r"""
#include "book_title.h"
#include <stdio.h>
#include <string.h>
static int check(const char *path, const char *want){
    char out[64]; if(!book_title_from_path(path,out,sizeof out)||strcmp(out,want)){printf("FAIL %s -> %s\n",path,out);return 1;}return 0;}
int main(void){
    int bad=0;
    bad|=check("/books/Tie\xcc\x82\xcc\x81ng Vie\xcc\xa3\xcc\x82t.epub","Tiếng Việt");
    bad|=check("/books/Nho\xcc\x9b\xcc\x80 ngu\xcc\x9bo\xcc\x9b\xcc\x80i.txt","Nhờ người");
    bad|=check("/books/Tiếng Việt.epub","Tiếng Việt");
    bad|=check("/books/Plain Title.txt","Plain Title");
    char t[64]="Ha\xcc\x80 No\xcc\xa3\xcc\x82i  ";
    book_title_clean_import(t); if(strcmp(t,"Hà Nội")){printf("FAIL import %s\n",t);bad=1;}
    if(!bad)puts("book_title_nfc_host_test: OK");
    return bad;
}
"""


def main() -> None:
    with tempfile.TemporaryDirectory() as tmp:
        tmp = Path(tmp)
        (tmp / "nvs.h").write_text(NVS)
        (tmp / "esp_err.h").write_text("#pragma once\ntypedef int esp_err_t;\n#define ESP_ERR_T_DEFINED 1\n")
        (tmp / "t.c").write_text(MAIN)
        exe = tmp / "t"
        subprocess.run(["cc", "-std=gnu11", "-Wall", "-Wno-unused-function", "-DDPREADER_BOARD_METALIO47=1",
                        "-I", str(tmp), "-I", str(BOOK), str(tmp / "t.c"), str(BOOK / "book_title.c"), "-o", str(exe)],
                       check=True)
        out = subprocess.run([str(exe)], capture_output=True, text=True)
        assert out.returncode == 0, out.stdout + out.stderr
        print(out.stdout.strip())


if __name__ == "__main__":
    main()
