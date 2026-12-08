#!/usr/bin/env python3
"""Vẽ đồ thị thực nghiệm cho bài nhân số nguyên và tính các số liệu fit.

Đầu vào  (thư mục results/): integer_results.csv, cutoff_results.csv, crossover_results.csv
Đầu ra   (thư mục results/): classical_time.png, karatsuba_time.png, compare_time.png,
                             ops.png, cutoff.png, crossover.png, fit_summary.txt

Quy ước:
  * Trục hoành là n (số chữ số thập phân), trục tung là thời gian (ms) hoặc số phép nhân limb.
  * Mọi đồ thị dùng thang log-log vì dải giá trị trải qua nhiều bậc độ lớn.
  * Đường lý thuyết là f(n) nhân hằng số c; c được fit trên thang log (trung bình lệch log)
    dựa trên các điểm n >= N_FIT, nơi n đủ lớn so với ngưỡng cutoff để hành vi tiệm cận hiện rõ.
  * Độ dốc thực nghiệm = hệ số góc hồi quy tuyến tính log(t) theo log(n) trên các điểm đó.
"""
import csv
import math
import os
from collections import defaultdict

import matplotlib

matplotlib.use("Agg")
import matplotlib.pyplot as plt  # noqa: E402

HERE = os.path.dirname(os.path.abspath(__file__))
RES = os.path.join(HERE, "..", "results")
N_FIT = 5000  # chỉ fit từ mức này trở lên

LOG2_3 = math.log2(3)
THEORY = {
    "classical": (lambda n: n ** 2, "n²", "Cổ điển Θ(n²)"),
    "karatsuba": (lambda n: n ** LOG2_3, "n^1.585", "Karatsuba Θ(n^1.585)"),
}
MARK = {"random": "o", "best": "^", "worst": "v"}
TYPE_VI = {"random": "ngẫu nhiên (TB 3 bộ)", "best": "tốt nhất (10^k × số ngẫu nhiên)",
           "worst": "xấu nhất (toàn chữ số 9)"}


def read_csv(name):
    with open(os.path.join(RES, name)) as f:
        return list(csv.DictReader(f))


def mean(xs):
    xs = list(xs)
    return sum(xs) / len(xs)


def loglog_slope(pts):
    """Hệ số góc hồi quy tuyến tính của log(y) theo log(x)."""
    xs = [math.log(x) for x, _ in pts]
    ys = [math.log(y) for _, y in pts]
    mx, my = mean(xs), mean(ys)
    return sum((x - mx) * (y - my) for x, y in zip(xs, ys)) / sum((x - mx) ** 2 for x in xs)


def fit_c(pts, f):
    """Hằng số c để c*f(n) khớp nhất (trung bình trên thang log)."""
    return math.exp(mean(math.log(y) - math.log(f(x)) for x, y in pts))


def grid(lo, hi, k=120):
    return [lo * (hi / lo) ** (i / k) for i in range(k + 1)]


def style(ax, xlabel, ylabel, title):
    ax.set_xlabel(xlabel)
    ax.set_ylabel(ylabel)
    ax.set_title(title)
    ax.grid(True, which="both", alpha=0.3)


def load_scale():
    """data[algo][case_type][n] -> (time_ms trung bình, ops trung bình)"""
    raw = defaultdict(lambda: defaultdict(lambda: defaultdict(list)))
    for r in read_csv("integer_results.csv"):
        raw[r["algorithm"]][r["case_type"]][int(r["n"])].append((float(r["time_ms"]), float(r["basic_ops"])))
    out = {}
    for algo, by_type in raw.items():
        out[algo] = {}
        for ctype, by_n in by_type.items():
            out[algo][ctype] = {n: (mean(t for t, _ in v), mean(o for _, o in v)) for n, v in by_n.items()}
    return out


def plot_single(data, algo, metric, fname, summary):
    """Một giải thuật: điểm thực nghiệm (3 loại dữ liệu) + đường lý thuyết đã nhân hằng số."""
    f, flabel, title = THEORY[algo]
    idx = 0 if metric == "time" else 1
    ylabel = "Thời gian thực thi (ms)" if metric == "time" else "Số phép nhân limb"
    fig, ax = plt.subplots(figsize=(7.5, 5.2))
    for ctype, series in data[algo].items():
        ns = sorted(series)
        ax.loglog(ns, [series[n][idx] for n in ns], MARK[ctype], label="Thực nghiệm – " + TYPE_VI[ctype])
    rnd = data[algo]["random"]
    fit_pts = [(n, rnd[n][idx]) for n in sorted(rnd) if n >= N_FIT]
    c = fit_c(fit_pts, f)
    slope = loglog_slope(fit_pts)
    ns = sorted(rnd)
    g = grid(ns[0], ns[-1])
    ax.loglog(g, [c * f(x) for x in g], "--", color="k", label=f"Lý thuyết c·{flabel}, c = {c:.3g}")
    style(ax, "n (số chữ số thập phân của mỗi thừa số)", ylabel, f"{title} – {'thời gian' if metric == 'time' else 'số phép toán'}")
    ax.legend(fontsize=8)
    fig.tight_layout()
    fig.savefig(os.path.join(RES, fname), dpi=150)
    plt.close(fig)
    summary.append(f"[{algo}, {metric}] độ dốc log-log (n >= {N_FIT}, dữ liệu ngẫu nhiên) = {slope:.3f}; "
                   f"hằng số c = {c:.4g} ({'ms' if metric == 'time' else 'phép nhân limb'} / {flabel})")


def plot_compare(data, summary):
    fig, ax = plt.subplots(figsize=(7.5, 5.2))
    for algo, color in (("classical", "tab:red"), ("karatsuba", "tab:blue")):
        f, flabel, title = THEORY[algo]
        rnd = data[algo]["random"]
        ns = sorted(rnd)
        ax.loglog(ns, [rnd[n][0] for n in ns], "o-", color=color, label=f"{title} – thực nghiệm")
        c = fit_c([(n, rnd[n][0]) for n in ns if n >= N_FIT], f)
        g = grid(ns[0], ns[-1])
        ax.loglog(g, [c * f(x) for x in g], "--", color=color, alpha=0.6, label=f"{title} – lý thuyết")
    style(ax, "n (số chữ số thập phân)", "Thời gian thực thi (ms)", "So sánh hai giải thuật (dữ liệu ngẫu nhiên)")
    ax.legend(fontsize=8)
    fig.tight_layout()
    fig.savefig(os.path.join(RES, "compare_time.png"), dpi=150)
    plt.close(fig)
    k, c_ = data["karatsuba"]["random"], data["classical"]["random"]
    for n in sorted(k):
        summary.append(f"  n = {n:>7}: cổ điển {c_[n][0]:10.3f} ms, Karatsuba {k[n][0]:9.3f} ms, "
                       f"tỉ lệ nhanh hơn x{c_[n][0] / k[n][0]:.2f}")


def plot_cutoff(summary):
    rows = read_csv("cutoff_results.csv")
    fig, ax = plt.subplots(figsize=(7.5, 5.2))
    for n in sorted({int(r["n"]) for r in rows}):
        kara = [(int(r["cutoff_limbs"]), float(r["time_ms"])) for r in rows
                if int(r["n"]) == n and r["algorithm"] == "karatsuba"]
        classic = [float(r["time_ms"]) for r in rows if int(r["n"]) == n and r["algorithm"] == "classical"][0]
        line, = ax.loglog([c for c, _ in kara], [t for _, t in kara], "o-", label=f"Karatsuba, n = {n}")
        ax.axhline(classic, color=line.get_color(), ls=":", label=f"Cổ điển, n = {n}")
        best_c, best_t = min(kara, key=lambda p: p[1])
        summary.append(f"[cutoff n={n}] tốt nhất ở cutoff = {best_c} limb ({best_c * 4} chữ số): "
                       f"{best_t:.3f} ms; Karatsuba thuần (cutoff 2) = {dict(kara)[2]:.3f} ms; cổ điển = {classic:.3f} ms")
        near = sorted(kara, key=lambda p: p[1])[:4]
        summary.append("    4 cutoff tốt nhất: " + ", ".join(f"{c}→{t:.2f} ms" for c, t in near))
    style(ax, "Ngưỡng cutoff (số limb; 1 limb = 4 chữ số)", "Thời gian thực thi (ms)",
          "Ảnh hưởng của ngưỡng cutoff tới Karatsuba")
    ax.legend(fontsize=8)
    fig.tight_layout()
    fig.savefig(os.path.join(RES, "cutoff.png"), dpi=150)
    plt.close(fig)


def plot_crossover(summary):
    rows = read_csv("crossover_results.csv")
    by = defaultdict(dict)
    for r in rows:
        by[r["algorithm"]][int(r["n"])] = float(r["time_ms"])
    fig, ax = plt.subplots(figsize=(7.5, 5.2))
    names = {"classical": "Cổ điển", "karatsuba_pure": "Karatsuba thuần (cutoff = 2 limb)",
             "karatsuba_hybrid": "Karatsuba lai (cutoff = 32 limb)"}
    for algo, label in names.items():
        ns = sorted(by[algo])
        ax.loglog(ns, [by[algo][n] for n in ns], "o-", label=label)
    style(ax, "n (số chữ số thập phân)", "Thời gian thực thi (ms)",
          "Điểm giao nhau: khi nào Karatsuba bắt đầu nhanh hơn")
    ax.legend(fontsize=8)
    fig.tight_layout()
    fig.savefig(os.path.join(RES, "crossover.png"), dpi=150)
    plt.close(fig)
    ns = sorted(by["classical"])
    first = next((n for n in ns if by["karatsuba_pure"][n] < by["classical"][n]), None)
    summary.append(f"[crossover] Karatsuba thuần (cutoff = 2 limb) nhanh hơn cổ điển lần đầu tại n = {first} chữ số")
    summary.append("[crossover] Karatsuba lai trùng với cổ điển khi n <= 4*cutoff = 128 chữ số "
                   "(cùng một đoạn code), nên chênh lệch ở n nhỏ chỉ là nhiễu đo")
    for n in ns:
        summary.append(f"  n = {n:>6}: cổ điển {by['classical'][n]:9.4f} ms | thuần {by['karatsuba_pure'][n]:9.4f} ms "
                       f"| lai {by['karatsuba_hybrid'][n]:9.4f} ms")


def main():
    data = load_scale()
    summary = []
    plot_single(data, "classical", "time", "classical_time.png", summary)
    plot_single(data, "karatsuba", "time", "karatsuba_time.png", summary)
    plot_single(data, "classical", "ops", "classical_ops.png", summary)
    plot_single(data, "karatsuba", "ops", "karatsuba_ops.png", summary)
    summary.append("\nSo sánh thời gian (dữ liệu ngẫu nhiên):")
    plot_compare(data, summary)
    summary.append("")
    plot_cutoff(summary)
    summary.append("")
    plot_crossover(summary)
    with open(os.path.join(RES, "fit_summary.txt"), "w") as f:
        f.write("\n".join(summary) + "\n")
    print("\n".join(summary))
    print("\nĐã lưu đồ thị và fit_summary.txt vào", os.path.abspath(RES))


if __name__ == "__main__":
    main()
