#!/usr/bin/env python3
import argparse
import csv
import os

import matplotlib
matplotlib.use('Agg')
import matplotlib.pyplot as plt

def load(path):
    t, x, v = [], [], []
    with open(path) as f:
        for row in csv.DictReader(f):
            t.append(float(row['t']))
            x.append(float(row['x']))
            v.append(float(row['v']))
    return t, x, v

def main():
    ap = argparse.ArgumentParser()
    ap.add_argument('csv', nargs='+')
    ap.add_argument('-o', '--output', default='plot.png')
    ap.add_argument('-t', '--title', default='П-регулятор суглоба')
    ap.add_argument('--target', type=float, default=0.05)
    args = ap.parse_args()

    fig, (ax_x, ax_v) = plt.subplots(2, 1, figsize=(10, 7), sharex=True)
    for path in args.csv:
        t, x, v = load(path)
        label = os.path.splitext(os.path.basename(path))[0]
        ax_x.plot(t, x, label=label, linewidth=1.6)
        ax_v.plot(t, v, label=label, linewidth=1.6)

    ax_x.axhline(args.target, color='gray', linestyle='--', linewidth=1, label='ціль')
    ax_x.set_ylabel('Положення x, рад')
    ax_x.set_title(args.title)
    ax_x.grid(alpha=0.3)
    ax_x.legend(fontsize=9)
    ax_v.axhline(0.0, color='gray', linewidth=0.8)
    ax_v.set_ylabel('Швидкість v, рад/с')
    ax_v.set_xlabel('Час t, с')
    ax_v.grid(alpha=0.3)

    fig.tight_layout()
    out_dir = os.path.dirname(os.path.abspath(args.output))
    os.makedirs(out_dir, exist_ok=True)
    fig.savefig(args.output, dpi=130)
    print(f'Графік збережено: {args.output}')

if __name__ == '__main__':
    main()
