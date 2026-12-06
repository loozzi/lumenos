/* SPDX-License-Identifier: Apache-2.0
 * 中文：Telex 组字。aa/ee/oo→â/ê/ô，aw/ow/uw→ă/ơ/ư，uow→ươ，dd→đ，s/f/r/x/j 声调，z 去调，重复按键撤销。
 * English: Telex composition: aa/ee/oo, aw/ow/uw, uow, dd, s/f/r/x/j tones, z clears, a repeated key undoes.
 */
#include "ui_telex.h"
#include <string.h>

enum { MOD_NONE, MOD_HAT, MOD_BREVE, MOD_HORN, MOD_STROKE };

typedef struct {
    char base;      // 小写 ASCII / Lower-case ASCII
    unsigned char mod;
    bool upper;
} letter_t;

typedef struct {
    letter_t l[UI_TELEX_RAW_MAX + 1];
    int n;
    int tone;       // 0 无，1 sắc，2 huyền，3 hỏi，4 ngã，5 nặng / 0 none … 5 nặng
} word_t;

static const char *const lower_vowels[][6] = {
    {"a","á","à","ả","ã","ạ"}, {"ă","ắ","ằ","ẳ","ẵ","ặ"}, {"â","ấ","ầ","ẩ","ẫ","ậ"},
    {"e","é","è","ẻ","ẽ","ẹ"}, {"ê","ế","ề","ể","ễ","ệ"}, {"i","í","ì","ỉ","ĩ","ị"},
    {"o","ó","ò","ỏ","õ","ọ"}, {"ô","ố","ồ","ổ","ỗ","ộ"}, {"ơ","ớ","ờ","ở","ỡ","ợ"},
    {"u","ú","ù","ủ","ũ","ụ"}, {"ư","ứ","ừ","ử","ữ","ự"}, {"y","ý","ỳ","ỷ","ỹ","ỵ"},
};
static const char *const upper_vowels[][6] = {
    {"A","Á","À","Ả","Ã","Ạ"}, {"Ă","Ắ","Ằ","Ẳ","Ẵ","Ặ"}, {"Â","Ấ","Ầ","Ẩ","Ẫ","Ậ"},
    {"E","É","È","Ẻ","Ẽ","Ẹ"}, {"Ê","Ế","Ề","Ể","Ễ","Ệ"}, {"I","Í","Ì","Ỉ","Ĩ","Ị"},
    {"O","Ó","Ò","Ỏ","Õ","Ọ"}, {"Ô","Ố","Ồ","Ổ","Ỗ","Ộ"}, {"Ơ","Ớ","Ờ","Ở","Ỡ","Ợ"},
    {"U","Ú","Ù","Ủ","Ũ","Ụ"}, {"Ư","Ứ","Ừ","Ử","Ữ","Ự"}, {"Y","Ý","Ỳ","Ỷ","Ỹ","Ỵ"},
};

bool ui_telex_key(char c) { return (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z'); }

static bool vowel(char c) { return c && strchr("aeiouy", c) != NULL; }

// 找最后的元音组；qu 的 u、后接元音的 gi 的 i 算辅音。/ Last vowel group; qu's u and gi's i before a vowel are consonants.
static bool vowel_group(const word_t *w, int *first, int *last) {
    int end = w->n - 1;
    while (end >= 0 && !vowel(w->l[end].base)) --end;
    if (end < 0) return false;
    int start = end;
    while (start > 0 && vowel(w->l[start - 1].base)) --start;
    if (start < end && start > 0 &&
        ((w->l[start].base == 'u' && w->l[start - 1].base == 'q') ||
         (w->l[start].base == 'i' && w->l[start - 1].base == 'g'))) ++start;
    *first = start; *last = end;
    return true;
}

static void append(word_t *w, char key) {
    if (w->n >= UI_TELEX_RAW_MAX) return;
    bool up = key >= 'A' && key <= 'Z';
    w->l[w->n++] = (letter_t){.base = (char)(up ? key + 32 : key), .upper = up};
}

static bool hat(word_t *w, char c, char key, bool *literal) {
    int first, last;
    if (!vowel_group(w, &first, &last)) return false;
    for (int i = last; i >= first; --i) {
        if (w->l[i].base != c) continue;
        if (w->l[i].mod == MOD_HAT) { w->l[i].mod = MOD_NONE; append(w, key); *literal = true; }
        else w->l[i].mod = MOD_HAT;
        return true;
    }
    return false;
}

static bool hook(word_t *w, char key, bool *literal) {
    int first, last;
    if (!vowel_group(w, &first, &last)) {
        // 无元音时 w 单独成 ư。/ A bare w becomes ư when the word has no vowel yet.
        append(w, key == 'W' ? 'U' : 'u');
        w->l[w->n - 1].mod = MOD_HORN;
        return true;
    }
    for (int i = first; i < last; ++i) {
        if (w->l[i].base == 'u' && w->l[i + 1].base == 'o') {
            if (w->l[i].mod == MOD_HORN && w->l[i + 1].mod == MOD_HORN) {
                w->l[i].mod = w->l[i + 1].mod = MOD_NONE; append(w, key); *literal = true;
            } else {
                w->l[i].mod = w->l[i + 1].mod = MOD_HORN;
            }
            return true;
        }
    }
    for (int i = last; i >= first; --i) {
        char b = w->l[i].base;
        if (b != 'a' && b != 'o' && b != 'u') continue;
        unsigned char mod = b == 'a' ? MOD_BREVE : MOD_HORN;
        if (w->l[i].mod == mod) { w->l[i].mod = MOD_NONE; append(w, key); *literal = true; }
        else w->l[i].mod = mod;
        return true;
    }
    return false;
}

static int tone_slot(const word_t *w) {
    int first, last;
    if (!vowel_group(w, &first, &last)) return -1;
    for (int i = last; i >= first; --i) {
        unsigned char m = w->l[i].mod;
        if (m == MOD_HAT || m == MOD_BREVE || m == MOD_HORN) return i;
    }
    int n = last - first + 1;
    if (n == 1) return first;
    if (n >= 3) return first + 1;
    if (last < w->n - 1) return last;
    char a = w->l[first].base, b = w->l[last].base;
    if ((a == 'o' && (b == 'a' || b == 'e')) || (a == 'u' && b == 'y')) return last;
    return first;
}

static int vowel_row(char base, unsigned char mod) {
    switch (base) {
    case 'a': return mod == MOD_BREVE ? 1 : mod == MOD_HAT ? 2 : 0;
    case 'e': return mod == MOD_HAT ? 4 : 3;
    case 'i': return 5;
    case 'o': return mod == MOD_HAT ? 7 : mod == MOD_HORN ? 8 : 6;
    case 'u': return mod == MOD_HORN ? 10 : 9;
    case 'y': return 11;
    default: return -1;
    }
}

size_t ui_telex_compose(const char *raw, char *out, size_t cap) {
    if (!out || !cap) return 0;
    out[0] = 0;
    if (!raw) return 0;
    word_t w = {0};
    bool literal = false;
    for (const char *p = raw; *p && w.n < UI_TELEX_RAW_MAX; ++p) {
        char key = *p;
        if (!ui_telex_key(key)) return 0;
        char c = (char)(key >= 'A' && key <= 'Z' ? key + 32 : key);
        if (literal) { append(&w, key); continue; }
        const char *tones = strchr("sfrxj", c);
        int first, last;
        if (tones && vowel_group(&w, &first, &last)) {
            int tone = (int)(tones - "sfrxj") + 1;
            if (w.tone == tone) { w.tone = 0; append(&w, key); literal = true; }
            else w.tone = tone;
            continue;
        }
        if (c == 'z' && w.tone) { w.tone = 0; continue; }
        if ((c == 'a' || c == 'e' || c == 'o') && hat(&w, c, key, &literal)) continue;
        if (c == 'w' && hook(&w, key, &literal)) continue;
        if (c == 'd' && w.n > 0 && w.l[0].base == 'd') {
            if (w.l[0].mod == MOD_STROKE) { w.l[0].mod = MOD_NONE; append(&w, key); literal = true; }
            else w.l[0].mod = MOD_STROKE;
            continue;
        }
        append(&w, key);
    }
    int slot = w.tone ? tone_slot(&w) : -1;
    size_t used = 0;
    for (int i = 0; i < w.n; ++i) {
        const letter_t *l = &w.l[i];
        const char *piece;
        char ascii[2] = {0};
        int row = vowel_row(l->base, l->mod);
        if (row >= 0) {
            piece = (l->upper ? upper_vowels : lower_vowels)[row][i == slot ? w.tone : 0];
        } else if (l->base == 'd' && l->mod == MOD_STROKE) {
            piece = l->upper ? "Đ" : "đ";
        } else {
            ascii[0] = (char)(l->upper ? l->base - 32 : l->base);
            piece = ascii;
        }
        size_t len = strlen(piece);
        if (used + len + 1 > cap) { out[0] = 0; return 0; }
        memcpy(out + used, piece, len);
        used += len;
    }
    out[used] = 0;
    return used;
}

/* ---- 拆回按键 / Decompose ---- */

static const char row_keys[][3] = {"a","aw","aa","e","ee","i","o","oo","ow","u","uw","y"};

// 识别一个字母，返回字节数；keys 收按键，tone 收声调。/ Match one letter; return its byte length.
static size_t letter_at(const char *p, size_t left, char keys[3], int *tone) {
    if (!left) return 0;
    unsigned char c = (unsigned char)*p;
    if (ui_telex_key((char)c)) { keys[0] = (char)c; keys[1] = 0; *tone = 0; return 1; }
    if (left >= 2 && !memcmp(p, "đ", 2)) { memcpy(keys, "dd", 3); *tone = 0; return 2; }
    if (left >= 2 && !memcmp(p, "Đ", 2)) { memcpy(keys, "DD", 3); *tone = 0; return 2; }
    for (int upper = 0; upper < 2; ++upper) {
        for (int row = 0; row < 12; ++row) {
            for (int t = 0; t < 6; ++t) {
                const char *v = (upper ? upper_vowels : lower_vowels)[row][t];
                size_t n = strlen(v);
                if (n < 2 || n > left || memcmp(p, v, n)) continue;
                strcpy(keys, row_keys[row]);
                if (upper) for (char *k = keys; *k; ++k) *k = (char)(*k - 32);
                *tone = t;
                return n;
            }
        }
    }
    return 0;
}

size_t ui_telex_decompose(const char *word, size_t len, char *raw, size_t cap) {
    if (!word || !raw || !cap) return 0;
    size_t used = 0;
    int tone = 0;
    for (size_t i = 0; i < len;) {
        char keys[3];
        int t;
        size_t n = letter_at(word + i, len - i, keys, &t);
        if (!n) return 0;
        if (t) { if (tone) return 0; tone = t; }
        size_t k = strlen(keys);
        if (used + k + 1 >= cap) return 0;
        memcpy(raw + used, keys, k);
        used += k; i += n;
    }
    if (tone) {
        if (used + 2 > cap) return 0;
        raw[used++] = "sfrxj"[tone - 1];
    }
    raw[used] = 0;
    return used;
}

size_t ui_telex_word_start(const char *text, size_t cursor) {
    if (!text) return 0;
    size_t start = cursor;
    for (int count = 0; start > 0 && count < UI_TELEX_RAW_MAX; ++count) {
        size_t prev = start - 1;
        while (prev > 0 && ((unsigned char)text[prev] & 0xc0) == 0x80) --prev;
        char keys[3];
        int tone;
        if (letter_at(text + prev, start - prev, keys, &tone) != start - prev) break;
        start = prev;
    }
    return start;
}
