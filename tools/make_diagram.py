#!/usr/bin/env python3
"""
PRISM (simple edition) - pipeline diagram
=========================================
Draws docs/pipeline.png: the steps of the batch pipeline and what each step uses.

Usage:   python3 tools/make_diagram.py
"""
import os

import matplotlib
matplotlib.use("Agg")
import matplotlib.pyplot as plt
from matplotlib.patches import FancyArrowPatch, FancyBboxPatch

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
OUT = os.path.join(ROOT, "docs", "pipeline.png")

BLUE = "#1F3864"
MID = "#2E5496"
LIGHT = "#D9E2F3"
GREEN = "#E2EFDA"
ORANGE = "#FCE4D6"

STEPS = [
    ("Load the CSV file", "DynamicArray", "reads the file and finds the column types"),
    ("Validate", "HashTable", "counts missing, invalid and duplicate cells"),
    ("Clean", "Stack", "fixes the data; every step can be undone"),
    ("Index", "BST", "builds a search tree for one numeric column"),
    ("Statistics", "merge sort", "mean, median, mode, quartiles, standard deviation"),
    ("Correlation", "-", "Pearson r for every pair of numeric columns"),
    ("Top-K", "Heap", "the K largest or smallest values"),
    ("Graph", "Queue", "BFS, DFS and connected components"),
    ("Report", "text file", "writes the report, the CSV and the project file"),
]


def box(ax, x, y, w, h, text, fc, ec, size=9, weight="normal", color="#1a1a1a"):
    ax.add_patch(FancyBboxPatch((x, y), w, h, boxstyle="round,pad=0.006,rounding_size=0.012",
                                linewidth=1.2, edgecolor=ec, facecolor=fc, zorder=2))
    ax.text(x + w / 2.0, y + h / 2.0, text, ha="center", va="center", fontsize=size,
            color=color, zorder=3, fontweight=weight)


def arrow(ax, x1, y1, x2, y2):
    ax.add_patch(FancyArrowPatch((x1, y1), (x2, y2), arrowstyle="-|>", mutation_scale=13,
                                 linewidth=1.3, color=MID, zorder=4, shrinkA=0, shrinkB=0))


def main():
    fig, ax = plt.subplots(figsize=(9.0, 6.6), dpi=160)
    ax.set_xlim(0, 1)
    ax.set_ylim(0, 1)
    ax.axis("off")

    ax.text(0.5, 0.965, "PRISM - how a dataset is processed", ha="center", va="center",
            fontsize=15, fontweight="bold", color=BLUE)
    ax.text(0.16, 0.905, "Step", ha="center", va="center", fontsize=10,
            fontweight="bold", color=BLUE)
    ax.text(0.41, 0.905, "Main structure", ha="center", va="center", fontsize=10,
            fontweight="bold", color=BLUE)
    ax.text(0.77, 0.905, "What it does", ha="center", va="center", fontsize=10,
            fontweight="bold", color=BLUE)

    height = 0.075
    gap = 0.022
    y = 0.88 - height
    for index, (step, structure, what) in enumerate(STEPS):
        box(ax, 0.03, y, 0.26, height, step, GREEN, "#548235", size=9.5, weight="bold")
        box(ax, 0.31, y, 0.20, height, structure, ORANGE, "#C55A11", size=9)
        box(ax, 0.53, y, 0.44, height, what, LIGHT, MID, size=8.5)
        if index < len(STEPS) - 1:
            arrow(ax, 0.16, y - 0.002, 0.16, y - gap + 0.002)
        y -= height + gap

    os.makedirs(os.path.dirname(OUT), exist_ok=True)
    fig.savefig(OUT, bbox_inches="tight", facecolor="white")
    plt.close(fig)
    print("wrote", os.path.relpath(OUT, ROOT))


if __name__ == "__main__":
    main()
