import os
import re
import random
import subprocess
import platform
import matplotlib.pyplot as plt

TRACE_PATH = "traces/workload_100k.trace"
PLOT_PATH = "docs/mpki_vs_sram.png"
NUM_BRANCHES = 100_000
M_VALUES = list(range(5, 17))  # m = 5 (32 entries) up to m = 16 (65,536 entries)


def generate_workload_trace(filepath: str, target_branches: int) -> None:
    """Generates a realistic 100K-branch trace mixing loops, correlated branches, and aliasing PCs."""
    os.makedirs(os.path.dirname(filepath), exist_ok=True)
    rng = random.Random(42)  # Deterministic seed for reproducible benchmarks

    # Pool of 64 distinct 4-byte aligned branch PCs across multiple functions
    function_bases = [0x401000 + i * 0x100 for i in range(16)]
    lines = []

    while len(lines) < target_branches:
        base = rng.choice(function_bases)
        workload_type = rng.choices(
            ["nested_loop", "correlated_if_else", "periodic_toggle", "noisy_branch"],
            weights=[0.40, 0.35, 0.15, 0.10],
            k=1,
        )[0]

        if workload_type == "nested_loop":
            outer_iters = rng.randint(4, 10)
            inner_iters = rng.randint(8, 20)
            for o in range(outer_iters):
                for i in range(inner_iters):
                    # Inner loop branch: Taken until final iteration
                    outcome = "T" if i < inner_iters - 1 else "N"
                    lines.append(f"0x{base + 0x10:x} {outcome}\n")
                # Outer loop branch
                o_outcome = "T" if o < outer_iters - 1 else "N"
                lines.append(f"0x{base + 0x24:x} {o_outcome}\n")

        elif workload_type == "correlated_if_else":
            # Branch A outcome directly determines Branch B and Branch C
            for _ in range(rng.randint(12, 30)):
                cond = rng.choice([True, False])
                lines.append(f"0x{base + 0x40:x} {'T' if cond else 'N'}\n")
                lines.append(f"0x{base + 0x48:x} {'N' if cond else 'T'}\n")
                lines.append(f"0x{base + 0x50:x} {'T' if cond else 'N'}\n")

        elif workload_type == "periodic_toggle":
            # Deterministic 3-step period (T, T, N) that confuses 1-bit/Bimodal counters
            for step in range(rng.randint(15, 36)):
                outcome = "N" if (step % 3 == 2) else "T"
                lines.append(f"0x{base + 0x64:x} {outcome}\n")

        else:
            # Uncorrelated ~80% biased branch
            for _ in range(rng.randint(8, 16)):
                outcome = "T" if rng.random() < 0.80 else "N"
                lines.append(f"0x{base + 0x80:x} {outcome}\n")

    with open(filepath, "w") as f:
        f.writelines(lines[:target_branches])
    print(f"[1/3] Generated {target_branches:,} branches -> {filepath}")


def sram_size_kb(predictor_type: str, m: int) -> float:
    """Calculates exact hardware storage in Kilobits (Kbits) for iso-area comparison."""
    entries = 1 << m
    if predictor_type == "Bimodal":
        bits = entries * 2
    elif predictor_type == "Gshare":
        bits = (entries * 2) + m
    elif predictor_type == "Tournament":
        # Bimodal PHT (2 bits) + Gshare PHT (2 bits) + Chooser PHT (2 bits) + GHR (m bits)
        bits = (3 * entries * 2) + m
    else:
        raise ValueError(f"Unknown predictor: {predictor_type}")
    return bits / 1024.0


def run_sweep() -> dict:
    exe = ".\\bp_sim.exe" if platform.system() == "Windows" else "./bp_sim"
    results = {
        "Bimodal": {"kb": [], "mpki": [], "acc": []},
        "Gshare": {"kb": [], "mpki": [], "acc": []},
        "Tournament": {"kb": [], "mpki": [], "acc": []},
    }

    line_pattern = re.compile(
        r"^(Bimodal|Gshare|Tournament)\s+\([^)]+\)\s+(\d+)\s+([\d.]+)\s+([\d.]+)"
    )

    print("[2/3] Running C++ simulator sweep across m = 5..16...")
    for m in M_VALUES:
        proc = subprocess.run(
            [exe, TRACE_PATH, str(m)],
            capture_output=True,
            text=True,
            check=True,
        )
        for line in proc.stdout.splitlines():
            match = line_pattern.match(line.strip())
            if match:
                pred_name = match.group(1)
                acc = float(match.group(3))
                mpki = float(match.group(4))
                results[pred_name]["kb"].append(sram_size_kb(pred_name, m))
                results[pred_name]["mpki"].append(mpki)
                results[pred_name]["acc"].append(acc)

    return results


def plot_results(results: dict) -> None:
    os.makedirs(os.path.dirname(PLOT_PATH), exist_ok=True)
    plt.figure(figsize=(9, 5.5), dpi=150)

    styles = {
        "Bimodal": {"color": "#d95f02", "marker": "o", "label": "Bimodal (Local 2-bit PHT)"},
        "Gshare": {"color": "#1b9e77", "marker": "s", "label": "Gshare (PC XOR GHR)"},
        "Tournament": {"color": "#7570b3", "marker": "^", "label": "Tournament Hybrid (Meta-Chooser)"},
    }

    for name, data in results.items():
        st = styles[name]
        plt.plot(
            data["kb"],
            data["mpki"],
            marker=st["marker"],
            color=st["color"],
            linewidth=2.2,
            markersize=6,
            label=st["label"],
        )

    plt.xscale("log", base=2)
    plt.xlabel("Hardware SRAM Budget (Kbits, log2 scale)", fontsize=11, fontweight="bold")
    plt.ylabel("Mispredictions Per Kilo-Instructions (MPKI)", fontsize=11, fontweight="bold")
    plt.title("Branch Predictor Iso-Area Scaling: MPKI vs. SRAM Budget (100K Trace)", fontsize=12, fontweight="bold")
    plt.grid(True, which="both", linestyle="--", alpha=0.45)
    plt.legend(frameon=True, fontsize=10)
    plt.tight_layout()
    plt.savefig(PLOT_PATH)
    print(f"[3/3] Saved benchmark plot -> {PLOT_PATH}")

if __name__ == "__main__":
    generate_workload_trace(TRACE_PATH, NUM_BRANCHES)
    sweep_data = run_sweep()
    plot_results(sweep_data)