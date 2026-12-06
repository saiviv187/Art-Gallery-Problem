#!/usr/bin/env python3

import json
import sys
import os
import matplotlib
matplotlib.use('Agg')
import matplotlib.pyplot as plt
import matplotlib.patches as mpatches
import numpy as np

def plot_test_case(ax, data, idx):
    outer = np.array(data['outer'])
    holes = [np.array(h) for h in data['holes']]
    triangles = data['triangles']
    guards = data.get('guards', [])
    guard_bound = data.get('guard_bound', 0)

    ax.set_aspect('equal')
    ax.set_title(f'Test Case {idx+1}  |  Triangles: {len(triangles)}  |  Guard bound: {guard_bound}  |  Guards: {len(guards)}',
                 fontsize=10, fontweight='bold')

    
    colors = plt.cm.Pastel1(np.linspace(0, 1, max(len(triangles), 1)))
    for i, tri in enumerate(triangles):
        pts = np.array(tri)
        # Close the polygon
        patch = plt.Polygon(pts, closed=True,
                            facecolor=colors[i % len(colors)],
                            edgecolor='steelblue', linewidth=0.8, alpha=0.6)
        ax.add_patch(patch)

    # Draw outer boundary 
    outer_closed = np.vstack([outer, outer[0]])
    ax.plot(outer_closed[:, 0], outer_closed[:, 1],
            'k-', linewidth=2.0, zorder=3, label='Outer boundary')
    ax.fill(outer[:, 0], outer[:, 1], alpha=0.0)  # transparent fill (triangles cover it)

    # Draw holes 
    for j, hole in enumerate(holes):
        hole_closed = np.vstack([hole, hole[0]])
        ax.plot(hole_closed[:, 0], hole_closed[:, 1],
                'r-', linewidth=2.0, zorder=3, label='Hole' if j == 0 else None)
        ax.fill(hole[:, 0], hole[:, 1], color='white', zorder=2)

    
    orig_edges = set()
    def edge_key(a, b):
        return (min(a, b, key=lambda p: (p[0], p[1])),
                max(a, b, key=lambda p: (p[0], p[1])))

    def rounded(p):
        return (round(p[0], 3), round(p[1], 3))

    # Build original edge set
    for i in range(len(outer)):
        a = rounded(outer[i])
        b = rounded(outer[(i+1)%len(outer)])
        orig_edges.add((min(a,b), max(a,b)))
    for hole in holes:
        for i in range(len(hole)):
            a = rounded(hole[i])
            b = rounded(hole[(i+1)%len(hole)])
            orig_edges.add((min(a,b), max(a,b)))

    diag_drawn = set()
    for tri in triangles:
        pts = [rounded(p) for p in tri]
        for k in range(3):
            a, b = pts[k], pts[(k+1)%3]
            key = (min(a,b), max(a,b))
            if key not in orig_edges and key not in diag_drawn:
                diag_drawn.add(key)
                ax.plot([a[0], b[0]], [a[1], b[1]],
                        '--', color='darkorange', linewidth=0.9, zorder=4, alpha=0.7)

    # Draw vertices
    ax.scatter(outer[:, 0], outer[:, 1], color='black', s=40, zorder=5)
    for i, p in enumerate(outer):
        ax.annotate(f'v{i}', xy=(p[0], p[1]), fontsize=7, color='black',
                    xytext=(3, 3), textcoords='offset points', zorder=6)

    for hi, hole in enumerate(holes):
        ax.scatter(hole[:, 0], hole[:, 1], color='darkred', s=40, zorder=5)
        for j, p in enumerate(hole):
            ax.annotate(f'h{hi}v{j}', xy=(p[0], p[1]), fontsize=7, color='darkred',
                        xytext=(3, 3), textcoords='offset points', zorder=6)

    #Draw guards
    if guards:
        gx = [g[0] for g in guards]
        gy = [g[1] for g in guards]
        ax.scatter(gx, gy, color='limegreen', s=120, marker='*',
                   zorder=7, edgecolors='darkgreen', linewidths=0.8,
                   label=f'Guards ({len(guards)})')
        for k, g in enumerate(guards):
            ax.annotate(f'G{k+1}', xy=(g[0], g[1]), fontsize=7.5, color='darkgreen',
                        xytext=(4, 4), textcoords='offset points', zorder=8, fontweight='bold')

    
    legend_elements = [
        mpatches.Patch(facecolor='lightblue', edgecolor='steelblue', label='Triangle'),
        plt.Line2D([0], [0], color='k', linewidth=2, label='Outer boundary'),
        plt.Line2D([0], [0], color='r', linewidth=2, label='Hole boundary'),
        plt.Line2D([0], [0], linestyle='--', color='darkorange', label='Diagonal'),
        plt.Line2D([0], [0], marker='*', color='w', markerfacecolor='limegreen',
                   markersize=12, markeredgecolor='darkgreen', label=f'Guard (×{len(guards)})'),
    ]
    ax.legend(handles=legend_elements, loc='upper right', fontsize=7, framealpha=0.85)
    ax.grid(True, linestyle=':', alpha=0.4)
    ax.autoscale_view()


def main():
    json_path = 'output/data.json'
    if not os.path.exists(json_path):
        sys.exit(1)

    with open(json_path) as f:
        test_cases = json.load(f)

    if not test_cases:
        return

    for i, data in enumerate(test_cases):
        fig2, ax2 = plt.subplots(figsize=(10, 8))
        plot_test_case(ax2, data, i)
        plt.tight_layout()
        out_i = f'output/tc{i+1}_plot.png'
        plt.savefig(out_i, dpi=150, bbox_inches='tight')
        plt.close(fig2)


if __name__ == '__main__':
    main()
