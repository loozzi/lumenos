"""Telex composition (1.7.0): marks, tones, modern tone placement, undo, gi/qu, case and overflow."""
from pathlib import Path
import json
import subprocess
import tempfile

ROOT = Path(__file__).resolve().parents[1]
UI = ROOT / "main/ui"

CASES = {
    # Dấu mũ, móc, trăng, đ / Hats, horns, breve, stroke
    "aa": "â", "ee": "ê", "oo": "ô", "aw": "ă", "ow": "ơ", "uw": "ư", "w": "ư", "W": "Ư",
    "dd": "đ", "DD": "Đ", "Dd": "Đ", "did": "đi", "nhw": "như", "tw": "tư",
    "uow": "ươ", "nguoiwf": "người", "duowcj": "dược", "dduowcj": "được", "thuowng": "thương",
    "truwowcs": "trước", "muwa": "mưa", "cuwux": "cữu", "huwu": "hưu", "luw": "lư",
    # Thanh / Tones
    "as": "á", "af": "à", "ar": "ả", "ax": "ã", "aj": "ạ", "asz": "a", "ma": "ma", "mas": "má",
    "tieengs": "tiếng", "tieesng": "tiếng", "vieetj": "việt", "Vieetj": "Việt", "VIEETJ": "VIỆT",
    "nam": "nam", "hocj": "học", "sachs": "sách", "chuwa": "chưa", "cuar": "của", "ddaauf": "đầu",
    "khoong": "không", "nhaan": "nhân", "nhana": "nhân", "tooi": "tôi", "baanj": "bận",
    # Vị trí thanh kiểu mới / Modern tone placement
    "hoaf": "hoà", "khoer": "khoẻ", "thuys": "thuý", "hoangf": "hoàng", "toans": "toán",
    "maif": "mài", "caus": "cáu", "chaof": "chào", "ngoaif": "ngoài", "tuyeenr": "tuyển",
    "muaf": "mùa", "bais": "bái", "ois": "ói", "nuoois": "nuối",
    # gi / qu
    "gif": "gì", "gias": "giá", "giuwax": "giữa", "quas": "quá", "quyeens": "quyến", "quoocs": "quốc",
    "giuwf": "giừ", "quy": "quy", "quys": "quý",
    # Hoàn tác / Undo
    "ass": "as", "aaa": "aa", "aww": "aw", "ddd": "dd", "uoww": "uow", "asss": "ass",
    "tess": "tes", "ee": "ê", "eee": "ee",
    # Không có nguyên âm thì giữ chữ / No vowel keeps letters
    "s": "s", "f": "f", "chs": "chs", "z": "z", "xyz": "xyz",
    # Hoa thường / Case
    "Ddaij": "Đại", "HOCJ": "HỌC", "Tieengs": "Tiếng", "Uw": "Ư",
}


def main() -> None:
    with tempfile.TemporaryDirectory() as tmp:
        tmp = Path(tmp)
        cases = list(CASES.items())
        lines = ['#include "ui_telex.h"', "#include <stdio.h>", "#include <string.h>", "int main(void){char out[128];"]
        for raw, _ in cases:
            lines.append(f'ui_telex_compose("{raw}",out,sizeof out);puts(out);')
        lines += [
            'char tiny[3];printf("%zu|%s\\n",ui_telex_compose("vieetj",tiny,sizeof tiny),tiny);',
            'printf("%zu\\n",ui_telex_compose("a1",out,sizeof out));',
            'printf("%d%d%d\\n",ui_telex_key(\'a\'),ui_telex_key(\'Z\'),ui_telex_key(\'1\'));',
            'char long_raw[40];memset(long_raw,\'b\',39);long_raw[39]=0;printf("%zu\\n",ui_telex_compose(long_raw,out,sizeof out));',
            "return 0;}",
        ]
        (tmp / "t.c").write_text("\n".join(lines))
        exe = tmp / "t"
        subprocess.run(["cc", "-std=c11", "-Wall", "-Wextra", "-Werror", "-I", str(UI), str(tmp / "t.c"),
                        str(UI / "ui_telex.c"), "-o", str(exe)], check=True)
        got = subprocess.run([str(exe)], check=True, capture_output=True, text=True).stdout.split("\n")
        bad = [(raw, want, got[i]) for i, (raw, want) in enumerate(cases) if got[i] != want]
        assert not bad, json.dumps(bad, ensure_ascii=False)
        tail = got[len(cases):len(cases) + 4]
        assert tail[0] == "0|", tail
        assert tail[1] == "0", tail
        assert tail[2] == "110", tail
        assert tail[3] == "24", tail
    print(f"ui_telex_host_test: {len(CASES)} cases OK")


if __name__ == "__main__":
    main()
