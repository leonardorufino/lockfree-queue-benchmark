#!/usr/bin/env python3
"""
Plot results from the C++ concurrency benchmark.
Generates:
- Line/dot plots per queue type (execution time vs threads).
- Bar charts comparing queues for same producer/consumer counts.
"""

import argparse
import os

import matplotlib.pyplot as plt
import pandas as pd
import seaborn as sns


def load_data(csv_file: str) -> pd.DataFrame:
    """Load the CSV file and ensure numeric types."""
    df = pd.read_csv(csv_file)
    for col in ["producers", "consumers", "threads"]:
        df[col] = df[col].astype(int)
    df["mean_execution_time_in_seconds"] = df["mean_execution_time_in_seconds"].astype(
        float
    )
    return df


def plot_line_per_queue(df: pd.DataFrame, output_dir: str):
    """Generate line/dot plots for each queue type."""
    for queue in df["pattern"].unique():
        subset = df[df["pattern"] == queue]
        plt.figure(figsize=(8, 6))

        for (p, c), group in subset.groupby(["producers", "consumers"]):
            group_sorted = group.sort_values("threads")
            label = f"p={p}, c={c}"
            plt.plot(
                group_sorted["threads"].values,
                group_sorted["mean_execution_time_in_seconds"].values,
                marker="o",
                linestyle="-",
                label=label,
            )

        plt.title(f"{queue} Performance")
        plt.xlabel("Threads")
        plt.ylabel("Mean Execution Time (s)")
        plt.legend(title="Producers/Consumers")
        plt.grid(True)
        plt.tight_layout()
        plt.savefig(f"{output_dir}/{queue}_execution_time.png")
        plt.close()


def plot_bar_comparison(df: pd.DataFrame, output_dir: str):
    """Generate bar charts comparing queue types for same producer/consumer counts."""
    same_p_c = df.groupby(["producers", "consumers"]).filter(lambda x: len(x) > 1)
    for (p, c), group in same_p_c.groupby(["producers", "consumers"]):
        plt.figure(figsize=(8, 5))
        plt.title(f"Execution Time Comparison (Producers={p}, Consumers={c})")
        plt.xlabel("Queue Type")
        plt.ylabel("Execution Time (s)")
        sns.barplot(x="pattern", y="mean_execution_time_in_seconds", data=group)
        plt.xticks(rotation=45)
        plt.grid(axis="y")
        plt.tight_layout()
        plt.savefig(f"{output_dir}/comparison_p{p}_c{c}.png")
        plt.close()


def main():
    """Parse arguments, load data, and generate plots."""
    parser = argparse.ArgumentParser(description="Plot concurrency benchmark results")
    parser.add_argument(
        "--csv", default="results/results.csv", help="Path to CSV results file"
    )
    parser.add_argument(
        "--outdir", default="results/plots", help="Directory to save plots"
    )
    args = parser.parse_args()

    os.makedirs(args.outdir, exist_ok=True)
    df = load_data(args.csv)
    plot_line_per_queue(df, args.outdir)
    plot_bar_comparison(df, args.outdir)
    print(f"Plots saved to {args.outdir}/")


if __name__ == "__main__":
    main()
