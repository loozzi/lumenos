"""In-book search matcher (1.7.0): diacritic folding, exact mode, case, whitespace, NFD, limits and snippets."""
from pathlib import Path
import subprocess
import tempfile

ROOT = Path(__file__).resolve().parents[1]
BOOK = ROOT / "main/book"

MAIN = r"""
#include "book_find.h"
#include <stdio.h>
#include <string.h>
typedef struct { size_t off[64], len[64], n, stop; } hits_t;
static bool hit(size_t off, size_t len, void *u) { hits_t *h = u; h->off[h->n] = off; h->len[h->n] = len; return ++h->n != h->stop; }
static int fails;
static void expect_scan(const char *text, const char *query, bool exact, size_t want, size_t first_off, const char *first) {
    book_find_pattern_t p; hits_t h = {0};
    if (!book_find_prepare(query, exact, &p)) { if (want) { printf("FAIL prepare %s\n", query); fails++; } return; }
    size_t n = book_find_scan(text, strlen(text), &p, hit, &h);
    if (n != want || h.n != want) { printf("FAIL count '%s' in '%s': %zu want %zu\n", query, text, n, want); fails++; return; }
    if (want && (h.off[0] != first_off || strncmp(text + h.off[0], first, h.len[0]) || strlen(first) != h.len[0])) {
        printf("FAIL first '%s': off %zu len %zu\n", query, h.off[0], h.len[0]); fails++;
    }
}
int main(void) {
    const char *t = "Người ta nói: \"Nguoi xưa\" và NGƯỜI nay.\nNgười\n\n  đi   đường.";
    expect_scan(t, "nguoi", false, 4, 0, "Người");
    expect_scan(t, "người", false, 4, 0, "Người");
    expect_scan(t, "người", true, 3, 0, "Người");
    expect_scan(t, "NGƯỜI", true, 3, 0, "Người");
    expect_scan(t, "nguoi", true, 1, strstr(t, "Nguoi") - t, "Nguoi");
    expect_scan(t, "di duong", false, 1, strstr(t, "đi") - t, "đi   đường");
    expect_scan(t, "  đi \n đường ", true, 1, strstr(t, "đi") - t, "đi   đường");
    expect_scan(t, "người đi", false, 1, strstr(t, "Người\n") - t, "Người\n\n  đi");
    expect_scan(t, "không có", false, 0, 0, "");
    expect_scan(t, "   ", false, 0, 0, "");
    /* NFD: dấu tổ hợp bị bỏ khi không phân biệt dấu, được tính vào độ dài. / NFD marks are skipped and included in the match. */
    const char *nfd = "Tie\xcc\x82\xcc\x81ng Vie\xcc\xa3\xcc\x82t";
    expect_scan(nfd, "tieng viet", false, 1, 0, nfd);
    expect_scan(nfd, "viet", false, 1, strstr(nfd, "Vie") - nfd, "Vie\xcc\xa3\xcc\x82t");
    /* Không chồng lấn / Non-overlapping */
    expect_scan("aaaa", "aa", false, 2, 0, "aa");
    /* Dừng sớm / Early stop */
    { book_find_pattern_t p; hits_t h = {.stop = 2}; book_find_prepare("a", false, &p);
      size_t n = book_find_scan("a a a a", 7, &p, hit, &h); if (n != 2) { printf("FAIL stop %zu\n", n); fails++; } }
    /* UTF-8 hỏng không làm treo / Broken UTF-8 never hangs */
    expect_scan("ab\xff\xc3 cd \xe1\xbb", "cd", false, 1, 5, "cd");
    /* Giới hạn 64 ký tự / 64-character limit */
    { char q[80]; memset(q, 'x', 65); q[65] = 0; book_find_pattern_t p;
      if (book_find_prepare(q, false, &p)) { puts("FAIL long query"); fails++; }
      q[64] = 0; if (!book_find_prepare(q, false, &p) || p.n != 64) { puts("FAIL 64 query"); fails++; } }
    /* Trích đoạn / Snippets */
    { const char *s = "Một hai ba bốn năm sáu bảy tám chín mười.\nHết.";
      char out[128]; size_t a, b;
      book_find_snippet(s, strlen(s), strstr(s, "năm") - s, strlen("năm"), 8, out, sizeof out, &a, &b);
      if (strcmp(out, "…ba bốn năm sáu bảy…") || strncmp(out + a, "năm", b - a) || b - a != strlen("năm")) { printf("FAIL snippet '%s' %zu %zu\n", out, a, b); fails++; }
      book_find_snippet(s, strlen(s), 0, strlen("Một"), 3, out, sizeof out, &a, &b);
      if (strcmp(out, "Một ha…") || a != 0 || b != strlen("Một")) { printf("FAIL head '%s'\n", out); fails++; }
      book_find_snippet(s, strlen(s), strstr(s, "Hết") - s, strlen("Hết"), 8, out, sizeof out, &a, &b);
      if (strcmp(out, "…n mười. Hết.")) { printf("FAIL tail '%s'\n", out); fails++; }
      char tiny[12]; book_find_snippet(s, strlen(s), strstr(s, "năm") - s, 4, 30, tiny, sizeof tiny, &a, &b);
      if (strlen(tiny) >= sizeof tiny || b > strlen(tiny)) { printf("FAIL tiny '%s'\n", tiny); fails++; } }
    if (!fails) puts("book_find_host_test: OK");
    return fails != 0;
}
"""


def main() -> None:
    with tempfile.TemporaryDirectory() as tmp:
        tmp = Path(tmp)
        (tmp / "t.c").write_text(MAIN)
        exe = tmp / "t"
        subprocess.run(["cc", "-std=c11", "-Wall", "-Wextra", "-Werror", "-fsanitize=address,undefined", "-I", str(BOOK),
                        str(tmp / "t.c"), str(BOOK / "book_find.c"), "-o", str(exe)], check=True)
        out = subprocess.run([str(exe)], capture_output=True, text=True)
        assert out.returncode == 0, out.stdout + out.stderr
        print(out.stdout.strip())


if __name__ == "__main__":
    main()
