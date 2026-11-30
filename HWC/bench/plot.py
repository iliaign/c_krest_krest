import sys
import os
import numpy as np
import pandas as pd
import plotly.graph_objects as go
from plotly.subplots import make_subplots
from plotly.colors import qualitative

# --- Настройка путей ---
path = sys.argv[1] if len(sys.argv) > 1 else "results.csv"
out_dir = "plots"
os.makedirs(out_dir, exist_ok=True)  # Создаем папку, если её нет

df = pd.read_csv(path)
mixed = df[df.phase == "mixed"].copy()

grp_keys = ["structure", "distribution", "n", "insert_ratio"]

agg = (
    mixed.assign(is_trunc=mixed.completed_ops < mixed.ops)
    .groupby(grp_keys)
    .agg(
        throughput=("throughput_ops_s", "mean"),
        std_tp=("throughput_ops_s", "std"),
        time_mean=("time_ms", "mean"),
        std_time=("time_ms", "std"),
        truncated=("is_trunc", "any"),
        runs=("throughput_ops_s", "count"),
    )
    .reset_index()
)

dists = sorted(agg.distribution.unique())
ratios = sorted(agg.insert_ratio.unique())
structs = sorted(agg.structure.unique())

_palette = qualitative.Plotly + qualitative.D3 + qualitative.Set1
struct_colors = {s: _palette[i % len(_palette)] for i, s in enumerate(structs)}

# ----------------------------------------------------------------------------
# 1. График на каждое распределение (время + throughput)
# ----------------------------------------------------------------------------
for d in dists:
    sub_d = agg[agg.distribution == d]
    n_ratios = len(ratios)

    fig = make_subplots(
        rows=2, cols=n_ratios,
        shared_xaxes=True,
        subplot_titles=[f"insert_ratio = {r:.2g}" for r in ratios],
        vertical_spacing=0.12,
        horizontal_spacing=0.06,
    )

    for j, r in enumerate(ratios):
        sub_dr = sub_d[sub_d.insert_ratio == r]
        col = j + 1

        for s in structs:
            sub = sub_dr[sub_dr.structure == s].sort_values("n")
            if sub.empty:
                continue
            color = struct_colors[s]

            fig.add_trace(
                go.Scatter(
                    x=sub.n, y=sub.time_mean,
                    error_y=dict(type="data", array=sub["std_time"], visible=True),
                    mode="lines+markers", name=s, legendgroup=s,
                    line=dict(color=color, width=2),
                    marker=dict(size=6, color=color),
                    showlegend=(j == 0),
                    hovertemplate=f"<b>{s}</b><br>n=%{{x}}<br>time=%{{y:.1f}} мс<extra></extra>",
                ),
                row=1, col=col,
            )
            fig.add_trace(
                go.Scatter(
                    x=sub.n, y=sub.throughput,
                    error_y=dict(type="data", array=sub["std_tp"], visible=True),
                    mode="lines+markers", name=s, legendgroup=s,
                    line=dict(color=color, width=2),
                    marker=dict(size=6, color=color),
                    showlegend=False,
                    hovertemplate=f"<b>{s}</b><br>n=%{{x}}<br>throughput=%{{y:,.0f}} ops/s<extra></extra>",
                ),
                row=2, col=col,
            )

            cut = sub[sub.truncated]
            if not cut.empty:
                for row_i, ycol in ((1, "time_mean"), (2, "throughput")):
                    fig.add_trace(
                        go.Scatter(
                            x=cut.n, y=cut[ycol],
                            mode="markers",
                            marker=dict(symbol="x", size=11, color="black"),
                            showlegend=False, hoverinfo="skip",
                        ),
                        row=row_i, col=col,
                    )

    for j in range(n_ratios):
        fig.update_xaxes(type="log", row=1, col=j + 1, showgrid=True)
        fig.update_xaxes(type="log", row=2, col=j + 1, showgrid=True, title_text="n (log)")
        fig.update_yaxes(type="log", row=1, col=j + 1, showgrid=True,
                         title_text="Время, мс" if j == 0 else None)
        fig.update_yaxes(type="log", row=2, col=j + 1, showgrid=True,
                         title_text="Throughput, ops/s" if j == 0 else None)

    fig.update_layout(
        title=dict(text=f"Распределение: {d}", x=0.5, font=dict(size=18)),
        height=800, width=max(500 * n_ratios, 900),
        legend=dict(orientation="h", yanchor="bottom", y=-0.15, xanchor="center", x=0.5),
        hovermode="closest", template="plotly_white",
    )
    
    # Сохраняем в папку out_dir
    html_path = os.path.join(out_dir, f"pattern_{d}.html")
    png_path = os.path.join(out_dir, f"pattern_{d}.png")
    fig.write_html(html_path)
    fig.write_image(png_path, scale=2)
    print(f"Сохранено: {html_path} / {png_path}")

# ----------------------------------------------------------------------------
# 2. Тепловая карта throughput для каждого n
# ----------------------------------------------------------------------------
for n_val in sorted(agg.n.unique()):
    sub_n = agg[agg.n == n_val]
    if sub_n.empty:
        continue

    pivot = sub_n.pivot_table(
        index=["distribution", "insert_ratio"], columns="structure", values="throughput"
    )
    norm = pivot.div(pivot.max(axis=1), axis=0)

    y_labels = [f"{d}, ins={r:.2g}" for d, r in pivot.index]
    text = [[f"{v:,.0f}" if pd.notna(v) else "" for v in row] for row in pivot.values]

    fig = go.Figure(data=go.Heatmap(
        z=norm.values,
        x=list(pivot.columns),
        y=y_labels,
        text=text,
        texttemplate="%{text}",
        textfont=dict(size=11),
        colorscale="Viridis",
        colorbar=dict(title="Отн. лучшей"),
        hovertemplate="%{y}<br>%{x}: %{text} ops/s<extra></extra>",
    ))
    fig.update_layout(
        title=dict(text=f"Throughput (ops/s), n = {n_val:,}", x=0.5, font=dict(size=15)),
        height=max(300, 60 * len(pivot) + 150),
        width=max(700, 140 * len(structs) + 200),
        xaxis=dict(side="bottom", tickangle=-30),
        yaxis=dict(autorange="reversed"),
        template="plotly_white",
    )
    
    # Сохраняем в папку out_dir
    html_path = os.path.join(out_dir, f"heatmap_throughput_n{int(n_val)}.html")
    png_path = os.path.join(out_dir, f"heatmap_throughput_n{int(n_val)}.png")
    fig.write_html(html_path)
    fig.write_image(png_path, scale=2)
    print(f"Сохранено: {html_path} / {png_path}")

# ----------------------------------------------------------------------------
# 3. Сводка в консоль
# ----------------------------------------------------------------------------
print("\n" + "=" * 90)
print("СВОДКА: лучшая структура на каждую (distribution, insert_ratio, n)")
print("=" * 90)
for n_val in sorted(agg.n.unique()):
    sub_n = agg[agg.n == n_val]
    print(f"\n--- n = {n_val:,} ---")
    for d in sorted(sub_n.distribution.unique()):
        for r in sorted(sub_n.insert_ratio.unique()):
            cell = sub_n[(sub_n.distribution == d) & (sub_n.insert_ratio == r)]
            if cell.empty:
                continue
            best = cell.loc[cell["throughput"].idxmax()]
            worst = cell.loc[cell["throughput"].idxmin()]
            print(f"  {d:<12} ins={r:.2g}  ->  {best['structure']:<8} "
                  f"{best['throughput']:>12,.0f} ops/s   "
                  f"(худшая: {worst['structure']}, {worst['throughput']:,.0f})")
print("\nГотово!")