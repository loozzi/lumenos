"""In-book search mark (1.8.1): a chosen result underlines its match in the reader body.

Source contract: the jump carries the match length, the mark is drawn as an overlay after the
clean page cache (same place as note underlines), and it is cleared on another book, a jump back,
a new search and a chapter change.
"""
from pathlib import Path
import re

ROOT = Path(__file__).resolve().parents[1]
SHARED = ROOT / "firmware/shared/main"


def body(src: str, signature: str) -> str:
    m = re.search(re.escape(signature) + r"[^;{]*\{", src)
    assert m, signature
    depth, i = 0, m.end() - 1
    for j in range(i, len(src)):
        depth += {"{": 1, "}": -1}.get(src[j], 0)
        if depth == 0:
            return src[i:j + 1]
    raise AssertionError(signature)


def main() -> None:
    ui = (SHARED / "book/book_find_ui.c").read_text()
    header = (SHARED / "book/book_find_ui.h").read_text()
    book = (SHARED / "apps/app_book.c").read_text()

    assert "bool book_find_take_jump(uint32_t *chapter, size_t *offset, size_t *length);" in header
    take = body(ui, "bool book_find_take_jump(")
    assert "*length = s->jump_length" in take
    assert "h->length = " in body(ui, "static bool collect(")
    assert "s->jump_length = s->hits[i].length;" in ui

    # The scan and the reader must parse the chapter the same way, or offsets would drift.
    assert "book_chapter_load_blocks_target(chapter, NULL, SIZE_MAX, &anchor, &text)" in ui
    assert "load_chapter_at(ctx, chapter, offset, last_page, NULL, SIZE_MAX)" in book

    result = body(book, "static app_redraw_t reader_find_result(")
    assert "book_find_take_jump(&chapter, &offset, &length)" in result
    load = result.index("load_chapter(ctx, chapter, offset, false)")
    assert result.index("s_find_mark.valid = false;") < load, "stale mark must drop before loading"
    assert result.index("s_find_mark.valid = length > 0") > load, "mark is set only after a successful load"
    assert "s_find_mark.end <= s_text_len" in result

    draw = body(book, "static void reader_find_mark_draw(")
    assert "s_find_mark.chapter != s_chapter" in draw and "book_layout_visit_page" in draw
    glyph = body(book, "static void reader_find_mark_glyph(")
    assert "a >= s_find_mark.end || b <= s_find_mark.start" in glyph

    # Overlay with note underlines at both draw sites, never inside the cached page.
    pairs = re.findall(r"reader_find_mark_draw\((\w+(?:->fb)?),s_page\);\s*book_notes_draw\(\1,", book)
    assert sorted(pairs) == ["ctx->fb", "fb"], pairs
    cache = book.index("reader_page_cache_store(s_page")
    assert book.index("reader_find_mark_draw(ctx->fb,s_page)") > cache

    back = body(book, "static app_redraw_t reader_jump_back(")
    assert back.index("s_find_mark.valid=false;") < back.index("--s_jump_back.depth")
    assert "book_find_reset();\n    s_find_mark.valid = false;" in book
    assert "if (s_find_mark.chapter != chapter) s_find_mark.valid = false;" in body(book, "static bool load_chapter_at(")
    assert book.count("book_find_open(") == book.count("s_find_mark.valid=false;book_find_open(") + \
        book.count("s_find_mark.valid = false;\n                book_find_open(")
    print("reader_find_mark_host_test: OK")


if __name__ == "__main__":
    main()
