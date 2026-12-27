"""Leaderboard tables and charts from scores.json.

  python3 leaderboard/build.py        prints the README tables, writes the PNG charts next to this file

Overall = mean of the core tests, each as a percentage. Only models that took every core test are ranked:
averaging over whichever tests a model happened to take would reward skipping the hard ones.
Charts need matplotlib; the tables do not.
"""
import json
import pathlib
import statistics

HERE = pathlib.Path(__file__).resolve().parent
DATA = json.loads((HERE / "scores.json").read_text())
TESTS, CORE = DATA["tests"], DATA["core"]

# Reference palette from the dataviz method: one sequential hue on each surface, text in text inks.
THEMES = {
    "light": {"surface": "#ffffff", "text": "#191919", "muted": "#666666", "grid": "#e6e6e6", "bar": "#257de0"},
    "dark": {"surface": "#191919", "text": "#efefef", "muted": "#9c9c9c", "grid": "#333333", "bar": "#338ced"},
}


def score(model, test):
    """Percentage for one test, or None if the model did not take it."""
    v = model.get(test)
    if v is None:
        return None
    v = statistics.mean(v) if isinstance(v, list) else v
    return 100 * v / TESTS[test]["max"]


def ranked():
    rows = []
    for m in DATA["models"]:
        parts = [score(m, t) for t in CORE]
        if None not in parts:
            rows.append((statistics.mean(parts), m, parts))
    return sorted(rows, key=lambda r: -r[0])


def cell(x):
    return "-" if x is None else f"{x:.0f}%"


def tables():
    out = ["| # | Model | Overall | " + " | ".join(TESTS[t]["name"] for t in CORE) + " | tok/s |",
           "|---|---|---|" + "---|" * len(CORE) + "---|"]
    for i, (overall, m, parts) in enumerate(ranked(), 1):
        out.append(f"| {i} | `{m['name']}` | **{overall:.1f}%** | " + " | ".join(cell(p) for p in parts) + f" | {m['tok_s']:g} |")
    done = {m["name"] for _, m, _ in ranked()}
    out += ["", "| Model | Engine | " + TESTS["contest"]["name"] + " | " + TESTS["agent"]["name"] + " | tok/s |",
            "|---|---|---|---|---|"]
    for m in sorted((m for m in DATA["models"] if m["name"] not in done), key=lambda m: -(score(m, "contest") or 0)):
        out.append(f"| `{m['name']}` | {m['engine']} | {cell(score(m, 'contest'))} | {cell(score(m, 'agent'))} | {m['tok_s']:g} |")
    return "\n".join(out)


def charts():
    import matplotlib
    matplotlib.use("Agg")
    import matplotlib.pyplot as plt

    rows = ranked()
    names = [m["name"] for _, m, _ in rows][::-1]
    for mode, c in THEMES.items():
        plt.rcParams.update({"font.family": "DejaVu Sans", "font.size": 10, "text.color": c["text"],
                             "axes.labelcolor": c["muted"], "xtick.color": c["muted"], "ytick.color": c["text"]})

        def style(ax):
            ax.set_facecolor(c["surface"])
            ax.set_xlim(0, 100)
            ax.set_xticks(range(0, 101, 25))
            ax.xaxis.grid(True, color=c["grid"], linewidth=0.8)
            ax.set_axisbelow(True)
            for s in ax.spines.values():
                s.set_visible(False)
            ax.tick_params(length=0)

        # Overall ranking: one series, so no legend; the value sits at each bar tip.
        fig, ax = plt.subplots(figsize=(8, 0.42 * len(rows) + 1.2), dpi=160, facecolor=c["surface"])
        vals = [o for o, _, _ in rows][::-1]
        ax.barh(names, vals, height=0.55, color=c["bar"])
        for y, v in enumerate(vals):
            ax.text(v + 1.2, y, f"{v:.1f}%", va="center", color=c["text"])
        style(ax)
        ax.set_title(f"Overall score, mean of {len(CORE)} tests (%)", loc="left", color=c["text"], fontsize=11, pad=12)
        fig.text(0.01, 0.01, DATA["hardware"], color=c["muted"], fontsize=8)
        fig.tight_layout(rect=(0, 0.04, 1, 1))
        fig.savefig(HERE / f"overall-{mode}.png", facecolor=c["surface"])
        plt.close(fig)

        # One panel per core test, same model order, so a reader can see where each overall comes from.
        fig, axes = plt.subplots(1, len(CORE), figsize=(11, 0.42 * len(rows) + 1.2), dpi=160, sharey=True, facecolor=c["surface"])
        for ax, t in zip(axes, CORE):
            v = [score(m, t) for _, m, _ in rows][::-1]
            ax.barh(names, v, height=0.55, color=c["bar"])
            for y, x in enumerate(v):
                ax.text(x + 2, y, f"{x:.0f}", va="center", color=c["text"], fontsize=9)
            style(ax)
            ax.set_title(TESTS[t]["name"], loc="left", color=c["text"], fontsize=10, pad=10)
        fig.tight_layout()
        fig.savefig(HERE / f"tests-{mode}.png", facecolor=c["surface"])
        plt.close(fig)


if __name__ == "__main__":
    print(tables())
    charts()
