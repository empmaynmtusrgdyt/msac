#!/opt/homebrew/bin/python3
import csv
import math
import random
import re
import shutil
import subprocess
import time
import zlib
from collections import Counter
from pathlib import Path

import matplotlib.pyplot as plt

ROOT = Path(__file__).resolve().parent.parent
TMP_DIR = ROOT / "build" / "bench_tmp"
DOCS_DIR = ROOT / "docs"

MSAC_BIN = ROOT / "msac.out"
GEN_BIN = ROOT / "build" / "ssh_gen.out"

SSH_COUNTS = [1000, 5000, 10000, 50000, 100000, 500000, 1000000]
OTHER_SIZES = [100_000, 500_000, 1_000_000, 5_000_000, 10_000_000]
RUNS = 3
SEED = 8

TEXT_FILE = ROOT / "docs" / "the-gold-bug.txt"


def calc_entropy(data: bytes) -> float:
    if not data:
        return 0.0
    counts = Counter(data)
    total = len(data)
    return -sum((c / total) * math.log2(c / total) for c in counts.values())


def run_with_time_and_rss(cmd: list[str]) -> tuple[float, int]:
    t0 = time.perf_counter()
    res = subprocess.run(
        ["/usr/bin/time", "-l", *cmd],
        stdout=subprocess.PIPE,
        stderr=subprocess.PIPE,
        text=True,
        check=True,
    )
    ms = (time.perf_counter() - t0) * 1000.0

    m_ms = re.search(r"Execution time:\s*([0-9.]+)\s*ms", res.stdout)
    if m_ms:
        ms = float(m_ms.group(1))

    m_rss = re.search(r"(\d+)\s+maximum resident set size", res.stderr)
    rss = int(m_rss.group(1)) if m_rss else 0
    return ms, rss


def make_ssh_file(lines: int, dst: Path) -> None:
    subprocess.run([str(GEN_BIN), str(lines)], cwd=TMP_DIR, check=True)
    shutil.move(str(TMP_DIR / "ssh_gen.log"), str(dst))


def make_text_file(size_bytes: int, dst: Path) -> None:
    base = TEXT_FILE.read_bytes()
    if len(base) >= size_bytes:
        dst.write_bytes(base[:size_bytes])
    else:
        repeats = (size_bytes // len(base)) + 1
        dst.write_bytes((base * repeats)[:size_bytes])


def make_random_file(size_bytes: int, dst: Path) -> None:
    rng = random.Random(SEED)
    dst.write_bytes(rng.randbytes(size_bytes))


def measure_one(kind: str, label: str, path: Path) -> dict:
    raw = path.read_bytes()
    size = len(raw)
    ent = calc_entropy(raw)
    ideal_size = (size * ent) / 8.0
    shannon_ratio = (size / ideal_size) if ideal_size > 0 else 1.0

    st_bin, st_dec = TMP_DIR / "s.bin", TMP_DIR / "s.dec"
    st_enc, st_d_times, st_rss = [], [], []
    for _ in range(RUNS):
        t1, r1 = run_with_time_and_rss([str(MSAC_BIN), "-se", str(path), str(st_bin)])
        t2, r2 = run_with_time_and_rss([str(MSAC_BIN), "-sd", str(st_bin), str(st_dec)])
        st_enc.append(t1)
        st_d_times.append(t2)
        st_rss.append(max(r1, r2))
    assert st_dec.read_bytes() == raw

    ad_bin, ad_dec = TMP_DIR / "a.bin", TMP_DIR / "a.dec"
    ad_enc, ad_d_times, ad_rss = [], [], []
    for _ in range(RUNS):
        t1, r1 = run_with_time_and_rss([str(MSAC_BIN), "-ae", str(path), str(ad_bin)])
        t2, r2 = run_with_time_and_rss([str(MSAC_BIN), "-ad", str(ad_bin), str(ad_dec)])
        ad_enc.append(t1)
        ad_d_times.append(t2)
        ad_rss.append(max(r1, r2))
    assert ad_dec.read_bytes() == raw

    z_enc, z_dec = [], []
    z_data = b""
    for _ in range(RUNS):
        t0 = time.perf_counter()
        z_data = zlib.compress(raw, level=6)
        z_enc.append((time.perf_counter() - t0) * 1000.0)

        t0 = time.perf_counter()
        restored = zlib.decompress(z_data)
        z_dec.append((time.perf_counter() - t0) * 1000.0)
        assert restored == raw

    st_size = st_bin.stat().st_size
    ad_size = ad_bin.stat().st_size
    z_size = len(z_data)
    mb = size / (1024 * 1024)

    st_enc_avg = sum(st_enc) / RUNS
    ad_enc_avg = sum(ad_enc) / RUNS
    z_enc_avg = sum(z_enc) / RUNS

    return {
        "kind": kind,
        "label": label,
        "orig_bytes": size,
        "entropy_bpb": round(ent, 4),
        "shannon_ratio": round(shannon_ratio, 4),
        "static_bytes": st_size,
        "static_ratio": round(size / st_size, 4),
        "static_enc_ms": round(st_enc_avg, 2),
        "static_dec_ms": round(sum(st_d_times) / RUNS, 2),
        "static_mbps": round(mb / (st_enc_avg / 1000.0), 2),
        "static_rss_kb": round(max(st_rss) / 1024.0, 1),
        "adapt_bytes": ad_size,
        "adapt_ratio": round(size / ad_size, 4),
        "adapt_enc_ms": round(ad_enc_avg, 2),
        "adapt_dec_ms": round(sum(ad_d_times) / RUNS, 2),
        "adapt_mbps": round(mb / (ad_enc_avg / 1000.0), 2),
        "adapt_rss_kb": round(max(ad_rss) / 1024.0, 1),
        "zlib_bytes": z_size,
        "zlib_ratio": round(size / z_size, 4),
        "zlib_enc_ms": round(z_enc_avg, 2),
        "zlib_dec_ms": round(sum(z_dec) / RUNS, 2),
        "zlib_mbps": round(mb / (z_enc_avg / 1000.0), 2),
    }


def draw_plots(rows: list[dict]) -> None:
    DOCS_DIR.mkdir(parents=True, exist_ok=True)
    ssh = [r for r in rows if r["kind"] == "ssh"]

    sizes_mb = [r["orig_bytes"] / (1024 * 1024) for r in ssh]
    st_enc = [r["static_enc_ms"] for r in ssh]
    st_dec = [r["static_dec_ms"] for r in ssh]
    ad_enc = [r["adapt_enc_ms"] for r in ssh]
    ad_dec = [r["adapt_dec_ms"] for r in ssh]

    theo_st = [(st_enc[-1] / sizes_mb[-1]) * x for x in sizes_mb]
    theo_ad = [(ad_enc[-1] / sizes_mb[-1]) * x for x in sizes_mb]

    plt.figure(figsize=(9, 5.5))
    plt.plot(sizes_mb, st_enc, "o-", label="msac Static (enc)")
    plt.plot(sizes_mb, st_dec, "s-", label="msac Static (dec)")
    plt.plot(sizes_mb, ad_enc, "^-", label="msac Adaptive (enc)")
    plt.plot(sizes_mb, ad_dec, "d-", label="msac Adaptive (dec)")
    plt.plot(sizes_mb, theo_st, "--", color="gray", label="O(n) Static")
    plt.plot(sizes_mb, theo_ad, ":", color="black", label="O(n) Adaptive")
    plt.xlabel("Размер входа, МБ")
    plt.ylabel("Среднее время, мс")
    plt.title("Время работы и теоретическая оценка O(n)")
    plt.grid(True, linestyle="--", alpha=0.5)
    plt.legend()
    plt.tight_layout()
    plt.savefig(DOCS_DIR / "time_vs_size.png", dpi=200)
    plt.close()

    kinds = ["ssh", "text", "random"]
    titles = ["SSH-логи", "Золотой жук (текст)", "Случайные байты"]
    last_per_kind = [[r for r in rows if r["kind"] == k][-1] for k in kinds]

    x = list(range(len(kinds)))
    w = 0.2
    plt.figure(figsize=(9, 5.5))
    plt.bar([i - 1.5 * w for i in x], [r["static_ratio"] for r in last_per_kind], w, label="msac Static")
    plt.bar([i - 0.5 * w for i in x], [r["adapt_ratio"] for r in last_per_kind], w, label="msac Adaptive")
    plt.bar([i + 0.5 * w for i in x], [r["shannon_ratio"] for r in last_per_kind], w, label="Шеннон")
    plt.bar([i + 1.5 * w for i in x], [r["zlib_ratio"] for r in last_per_kind], w, label="zlib")
    plt.xticks(x, titles)
    plt.ylabel("Коэффициент сжатия")
    plt.title("Сравнение сжатия на разных типах данных")
    plt.grid(True, axis="y", linestyle="--", alpha=0.5)
    plt.legend()
    plt.tight_layout()
    plt.savefig(DOCS_DIR / "compression_comparison.png", dpi=200)
    plt.close()


def main() -> None:
    if not MSAC_BIN.exists() or not GEN_BIN.exists():
        raise SystemExit("Сначала выполни: make all build/ssh_gen.out")

    TMP_DIR.mkdir(parents=True, exist_ok=True)
    DOCS_DIR.mkdir(parents=True, exist_ok=True)

    rows = []
    for n in SSH_COUNTS:
        f = TMP_DIR / f"ssh_{n}.log"
        make_ssh_file(n, f)
        rows.append(measure_one("ssh", f"{n} lines", f))
        f.unlink(missing_ok=True)

    for sz in OTHER_SIZES:
        f = TMP_DIR / f"text_{sz}.txt"
        make_text_file(sz, f)
        rows.append(measure_one("text", f"{sz} B", f))
        f.unlink(missing_ok=True)

    for sz in OTHER_SIZES:
        f = TMP_DIR / f"rand_{sz}.bin"
        make_random_file(sz, f)
        rows.append(measure_one("random", f"{sz} B", f))
        f.unlink(missing_ok=True)

    csv_file = DOCS_DIR / "benchmark_summary.csv"
    with csv_file.open("w", newline="", encoding="utf-8") as out:
        writer = csv.DictWriter(out, fieldnames=list(rows[0].keys()))
        writer.writeheader()
        writer.writerows(rows)

    draw_plots(rows)
    shutil.rmtree(TMP_DIR, ignore_errors=True)
    print(f"Готово: {csv_file} и графики в {DOCS_DIR}")


if __name__ == "__main__":
    main()