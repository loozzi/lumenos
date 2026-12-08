"""Pages allowlist site (user option A, 2026-12-08): build it, stay far below 1 GB, keep every link Web Flash uses."""
from pathlib import Path
import json
import re
import subprocess
import sys
import tempfile

ROOT = Path(__file__).resolve().parents[1]


def main() -> None:
    with tempfile.TemporaryDirectory() as tmp:
        out = Path(tmp) / "public"
        (out / ".git").mkdir(parents=True)
        subprocess.run([sys.executable, str(ROOT / "tools/pages_site.py"), str(ROOT), str(out)], check=True,
                       stdout=subprocess.DEVNULL)
        files = [p for p in out.rglob("*") if p.is_file() and ".git" not in p.relative_to(out).parts]
        total = sum(p.stat().st_size for p in files)
        assert total < 300 * 2**20, f"site grew to {total} bytes"
        assert (out / ".nojekyll").is_file() and (out / ".git").is_dir()

        for served in ("releases", "releases/love-book"):
            folder = out / served
            feed = json.loads((folder / "metalio-s31-update.json").read_text())
            source_feed = json.loads((ROOT / served / "metalio-s31-update.json").read_text())
            assert feed == source_feed
            for name in ("dpReader_metalio47_firmware.bin", "bootloader.bin", "partitions.bin", "storage-empty.bin",
                         f"dpReader-metalio47-{feed['version']}-USB.zip"):
                assert (folder / name).read_bytes() == (ROOT / served / name).read_bytes(), name
            prev = folder / feed["previous_version"]
            assert (prev / "metalio-s31-update.json").is_file() and (prev / "dpReader_metalio47_firmware.bin").is_file()
            # Older versions are not served. / 更早版本不再由 Pages 提供。
            others = [p.name for p in folder.iterdir() if p.is_dir() and p.name != feed["previous_version"]
                      and re.match(r"^\d+\.\d+\.\d+", p.name)]
            assert others == [], others
        for name in ("dpReader_metalio47_firmware.bin", "metalio-s31-update.json", "SHA256SUMS.txt"):
            assert (out / name).read_bytes() == (ROOT / "releases" / name).read_bytes(), name

        index = (out / "index.html").read_text()
        app = (out / "red-studio-app.js").read_text()
        # #legacy-downloads stays hidden for NVS256 releases (no _full.bin); JS retargets it per folder.
        # #legacy-downloads 在 NVS256 版本下隐藏（没有 _full.bin），由脚本按目录改写。
        visible = re.sub(r'<p id="legacy-downloads" hidden>.*?</p>', "", index, flags=re.S)
        for link in re.findall(r'(?:href|src)="\./([^"#?]+)"', visible):
            assert (out / link).is_file(), f"index.html links to missing {link}"
        select = re.search(r'<select id="release-version">(.*?)</select>', index, re.S).group(1)
        for version in re.findall(r'<option value="(\d[^"]*)"', select):
            assert (out / "releases" / version / "metalio-s31-update.json").is_file(), f"Full option {version}"
        love = app[app.index('releaseOptions.set("love-book"'):]
        love = love[:love.index("]);")]
        for version in re.findall(r'value: "(\d[^"]*)"', love):
            assert (out / "releases/love-book" / version / "metalio-s31-update.json").is_file(), f"Love option {version}"
        assert "github.com/loozzi/lumenos/releases" in index
        print(f"pages_site_host_test: OK ({len(files)} files, {total / 2**20:.1f} MiB)")


if __name__ == "__main__":
    main()
