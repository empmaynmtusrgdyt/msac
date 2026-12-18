#!/opt/homebrew/bin/python3
import csv
import math
import random
import re
import shutil
import subprocess
import time
import zlib
import gzip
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

CSV_HEADERS = {
    "kind": "Тип данных",
    "label": "Размер набора",
    "orig_bytes": "Исходный размер (Б)",
    "entropy_bpb": "Энтропия (бит/байт)",
    "shannon_ratio": "Коэффициент по Шеннону",
    "static_bytes": "Статическая модель: Размер после сжатия (Б)",
    "static_ratio": "Статическая модель: Коэффициент сжатия",
    "static_enc_ms": "Статическая модель: Время кодирования (мс)",
    "static_dec_ms": "Статическая модель: Время декодирования (мс)",
    "static_enc_mbps": "Статическая модель: Скорость кодирования (МиБ/с)",
    "static_dec_mbps": "Статическая модель: Скорость декодирования (МиБ/с)",
    "static_rss_kb": "Статическая модель: Пиковая память (КиБ)",
    "adapt_bytes": "Адаптивная модель: Размер после сжатия (Б)",
    "adapt_ratio": "Адаптивная модель: Коэффициент сжатия",
    "adapt_enc_ms": "Адаптивная модель: Время кодирования (мс)",
    "adapt_dec_ms": "Адаптивная модель: Время декодирования (мс)",
    "adapt_enc_mbps": "Адаптивная модель: Скорость кодирования (МиБ/с)",
    "adapt_dec_mbps": "Адаптивная модель: Скорость декодирования (МиБ/с)",
    "adapt_rss_kb": "Адаптивная модель: Пиковая память (КиБ)",
    "zlib_bytes": "zlib: Размер после сжатия (Б)",
    "zlib_ratio": "zlib: Коэффициент сжатия",
    "zlib_enc_ms": "zlib: Время кодирования (мс)",
    "zlib_dec_ms": "zlib: Время декодирования (мс)",
    "zlib_enc_mbps": "zlib: Скорость кодирования (МиБ/с)",
    "zlib_dec_mbps": "zlib: Скорость декодирования (МиБ/с)",
    "gzip_bytes": "gzip: Размер после сжатия (Б)",
    "gzip_ratio": "gzip: Коэффициент сжатия",
    "gzip_enc_ms": "gzip: Время кодирования (мс)",
    "gzip_dec_ms": "gzip: Время декодирования (мс)",
    "gzip_enc_mbps": "gzip: Скорость кодирования (МиБ/с)",
    "gzip_dec_mbps": "gzip: Скорость декодирования (МиБ/с)",
}


def calc_entropy(data: bytes) -> float:
    if not data:
        return 0.0
    counts = Counter(data)
    total = len(data)
    return -sum((c / total) * math.log2(c / total) for c in counts.values())


def calc_mbps(mb: float, avg_ms: float) -> float:
    if avg_ms <= 0:
        return 0.0
    return round(mb / (avg_ms / 1000.0), 2)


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

    gz_enc, gz_dec = [], []
    gz_data = b""

    for _ in range(RUNS):
        t0 = time.perf_counter()
        gz_data = gzip.compress(raw, compresslevel=6, mtime=0)
        gz_enc.append((time.perf_counter() - t0) * 1000.0)

        t0 = time.perf_counter()
        restored = gzip.decompress(gz_data)
        gz_dec.append((time.perf_counter() - t0) * 1000.0)

        assert restored == raw

    st_size = st_bin.stat().st_size
    ad_size = ad_bin.stat().st_size
    z_size = len(z_data)
    gz_size = len(gz_data)
    mb = size / (1024 * 1024)

    st_enc_avg = sum(st_enc) / RUNS
    st_dec_avg = sum(st_d_times) / RUNS
    ad_enc_avg = sum(ad_enc) / RUNS
    ad_dec_avg = sum(ad_d_times) / RUNS
    z_enc_avg = sum(z_enc) / RUNS
    z_dec_avg = sum(z_dec) / RUNS
    gz_enc_avg = sum(gz_enc) / RUNS
    gz_dec_avg = sum(gz_dec) / RUNS

    return {
        "kind": kind,
        "label": label,
        "orig_bytes": size,
        "entropy_bpb": round(ent, 4),
        "shannon_ratio": round(shannon_ratio, 4),
        "static_bytes": st_size,
        "static_ratio": round(size / st_size, 4),
        "static_enc_ms": round(st_enc_avg, 2),
        "static_dec_ms": round(st_dec_avg, 2),
        "static_enc_mbps": calc_mbps(mb, st_enc_avg),
        "static_dec_mbps": calc_mbps(mb, st_dec_avg),
        "static_rss_kb": round(max(st_rss) / 1024.0, 1),
        "adapt_bytes": ad_size,
        "adapt_ratio": round(size / ad_size, 4),
        "adapt_enc_ms": round(ad_enc_avg, 2),
        "adapt_dec_ms": round(ad_dec_avg, 2),
        "adapt_enc_mbps": calc_mbps(mb, ad_enc_avg),
        "adapt_dec_mbps": calc_mbps(mb, ad_dec_avg),
        "adapt_rss_kb": round(max(ad_rss) / 1024.0, 1),
        "zlib_bytes": z_size,
        "zlib_ratio": round(size / z_size, 4),
        "zlib_enc_ms": round(z_enc_avg, 2),
        "zlib_dec_ms": round(z_dec_avg, 2),
        "zlib_enc_mbps": calc_mbps(mb, z_enc_avg),
        "zlib_dec_mbps": calc_mbps(mb, z_dec_avg),
        "gzip_bytes": gz_size,
        "gzip_ratio": round(size / gz_size, 4),
        "gzip_enc_ms": round(gz_enc_avg, 2),
        "gzip_dec_ms": round(gz_dec_avg, 2),
        "gzip_enc_mbps": calc_mbps(mb, gz_enc_avg),
        "gzip_dec_mbps": calc_mbps(mb, gz_dec_avg),
    }


def save_speed_csv(rows: list[dict]) -> Path:
    speed_file = DOCS_DIR / "speed_comparison.csv"
    fieldnames = [
        "kind",
        "label",
        "orig_bytes",
        "static_enc_ms",
        "static_dec_ms",
        "static_enc_mbps",
        "static_dec_mbps",
        "adapt_enc_ms",
        "adapt_dec_ms",
        "adapt_enc_mbps",
        "adapt_dec_mbps",
        "zlib_enc_ms",
        "zlib_dec_ms",
        "zlib_enc_mbps",
        "zlib_dec_mbps",
        "gzip_enc_ms",
        "gzip_dec_ms",
        "gzip_enc_mbps",
        "gzip_dec_mbps",
    ]
    with speed_file.open("w", newline="", encoding="utf-8") as out:
        writer = csv.DictWriter(out, fieldnames=fieldnames, extrasaction="ignore")
        writer.writerow({key: CSV_HEADERS[key] for key in writer.fieldnames})
        writer.writerows(rows)
    return speed_file


def print_speed_table(rows: list[dict]) -> None:
    print("\nСравнение скорости кодирования / декодирования (МиБ/с):")
    print(
        f"{'Набор':24s} | "
        f"{'Стат. код./дек.':>17s} | "
        f"{'Адапт. код./дек.':>17s} | "
        f"{'zlib код./дек.':>17s} | "
        f"{'gzip код./дек.':>17s}"
    )
    print("-" * 104)
    for r in rows:
        name = f"{r['kind']} {r['label']}"
        st_pair = f"{r['static_enc_mbps']:.2f}/{r['static_dec_mbps']:.2f}"
        ad_pair = f"{r['adapt_enc_mbps']:.2f}/{r['adapt_dec_mbps']:.2f}"
        z_pair = f"{r['zlib_enc_mbps']:.2f}/{r['zlib_dec_mbps']:.2f}"
        gz_pair = f"{r['gzip_enc_mbps']:.2f}/{r['gzip_dec_mbps']:.2f}"
        print(f"{name:24s} | {st_pair:>17s} | {ad_pair:>17s} | {z_pair:>17s} | {gz_pair:>17s}")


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
    w = 0.16
    plt.figure(figsize=(9, 5.5))
    plt.bar([i - 2 * w for i in x], [r["static_ratio"] for r in last_per_kind], w, label="msac Static")
    plt.bar([i - w for i in x], [r["adapt_ratio"] for r in last_per_kind], w, label="msac Adaptive")
    plt.bar(x, [r["shannon_ratio"] for r in last_per_kind], w, label="Шеннон")
    plt.bar([i + w for i in x], [r["zlib_ratio"] for r in last_per_kind], w, label="zlib")
    plt.bar([i + 2 * w for i in x], [r["gzip_ratio"] for r in last_per_kind], w, label="gzip")
    plt.xticks(x, titles)
    plt.ylabel("Коэффициент сжатия")
    plt.title("Сравнение сжатия на разных типах данных")
    plt.grid(True, axis="y", linestyle="--", alpha=0.5)
    plt.legend()
    plt.tight_layout()
    plt.savefig(DOCS_DIR / "compression_comparison.png", dpi=200)

    fig, axes = plt.subplots(1, 2, figsize=(12, 5))
    w2 = 0.2

    axes[0].bar([i - 1.5 * w2 for i in x], [r["static_enc_mbps"] for r in last_per_kind], w2, label="msac Static")
    axes[0].bar([i - 0.5 * w2 for i in x], [r["adapt_enc_mbps"] for r in last_per_kind], w2, label="msac Adaptive")
    axes[0].bar([i + 0.5 * w2 for i in x], [r["zlib_enc_mbps"] for r in last_per_kind], w2, label="zlib")
    axes[0].bar([i + 1.5 * w2 for i in x], [r["gzip_enc_mbps"] for r in last_per_kind], w2, label="gzip")
    axes[0].set_xticks(x, titles)
    axes[0].set_ylabel("Скорость, МБ/с")
    axes[0].set_title("Скорость кодирования (enc)")
    axes[0].set_yscale("log")
    axes[0].grid(True, axis="y", linestyle="--", alpha=0.5)
    axes[0].legend()

    axes[1].bar([i - 1.5 * w2 for i in x], [r["static_dec_mbps"] for r in last_per_kind], w2, label="msac Static")
    axes[1].bar([i - 0.5 * w2 for i in x], [r["adapt_dec_mbps"] for r in last_per_kind], w2, label="msac Adaptive")
    axes[1].bar([i + 0.5 * w2 for i in x], [r["zlib_dec_mbps"] for r in last_per_kind], w2, label="zlib")
    axes[1].bar([i + 1.5 * w2 for i in x], [r["gzip_dec_mbps"] for r in last_per_kind], w2, label="gzip")
    axes[1].set_xticks(x, titles)
    axes[1].set_ylabel("Скорость, МБ/с")
    axes[1].set_title("Скорость декодирования (dec)")
    axes[1].set_yscale("log")
    axes[1].grid(True, axis="y", linestyle="--", alpha=0.5)
    axes[1].legend()

    plt.tight_layout()
    plt.savefig(DOCS_DIR / "speed_comparison.png", dpi=200)
    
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
        writer.writerow({key: CSV_HEADERS[key] for key in writer.fieldnames})
        writer.writerows(rows)

    speed_file = save_speed_csv(rows)
    draw_plots(rows)
    shutil.rmtree(TMP_DIR, ignore_errors=True)
    print_speed_table(rows)
    print(f"\nГотово: {csv_file}, {speed_file} и графики в {DOCS_DIR}")


if __name__ == "__main__":
    main()