"""Run local A/B tests using the same inputs and a separate scorer."""
import argparse
import csv
import re
import shlex
import statistics
import subprocess
import sys
import time
from pathlib import Path


def command(tokens, input_path, output_path):
    return [
        part.replace("{in}", str(input_path)).replace("{out}", str(output_path))
        for part in tokens
    ]


def run_solver(solver, checker, pattern, case, output, timeout):
    log = output.with_suffix(".log")
    with case.open("rb") as source, output.open("wb") as dest, log.open("wb") as err:
        start = time.perf_counter()
        subprocess.run(command(solver, case, output), stdin=source, stdout=dest,
                       stderr=err, timeout=timeout, check=True)
        ms = (time.perf_counter() - start) * 1000

    check_log = output.with_suffix(".check.log")
    with check_log.open("wb") as dest:
        subprocess.run(command(checker, case, output), stdout=dest,
                       stderr=subprocess.STDOUT, timeout=timeout, check=True)
    raw = check_log.read_text(encoding="utf-8", errors="replace")
    matches = list(pattern.finditer(raw))
    if len(matches) != 1:
        raise ValueError(f"expected exactly one score in {check_log}, got {len(matches)}")
    return int(matches[0].group(1)), ms


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("inputs", type=Path, help="folder containing *.txt input files")
    parser.add_argument("--a", required=True, help="baseline command")
    parser.add_argument("--b", help="candidate command")
    parser.add_argument("--checker", required=True, help="checker command with {in} and {out}")
    parser.add_argument("--out", type=Path, required=True, help="new output folder")
    parser.add_argument("--timeout", type=float, default=5.0, help="seconds per subprocess")
    parser.add_argument("--limit", type=int, help="use the first N inputs in filename order")
    parser.add_argument("--score-regex", default=r"(?im)^\s*score\s*=\s*([+-]?\d+)\s*$",
                        help="capture group 1 must be the integer score")
    parser.add_argument("--minimize", action="store_true", help="smaller score is better")
    args = parser.parse_args()
    if args.timeout <= 0 or (args.limit is not None and args.limit <= 0):
        parser.error("timeout and limit must be positive")
    try:
        pattern = re.compile(args.score_regex)
        a = shlex.split(args.a)
        b = shlex.split(args.b) if args.b is not None else None
        checker = shlex.split(args.checker)
        if not a or b == [] or not checker or pattern.groups < 1:
            parser.error("commands must be nonempty and the regex must capture the score")
        if not all(any(key in token for token in checker) for key in ("{in}", "{out}")):
            parser.error("the checker command must contain {in} and {out}")
        cases = sorted(p.resolve() for p in args.inputs.glob("*.txt") if p.is_file())[:args.limit]
        if not cases:
            parser.error("no *.txt inputs found")
        args.out.mkdir(parents=True)
        (args.out / "a").mkdir()
        if b:
            (args.out / "b").mkdir()
        times_a, times_b, scores_a, scores_b = [], [], [], []
        with (args.out / "results.csv").open("w", newline="", encoding="utf-8") as f:
            writer = csv.writer(f)
            writer.writerow(["case", "score_a", "ms_a"] +
                            (["score_b", "ms_b", "improvement"] if b else []))
            for case in cases:
                try:
                    score_a, ms_a = run_solver(a, checker, pattern, case,
                                               args.out / "a" / case.name, args.timeout)
                    scores_a.append(score_a)
                    times_a.append(ms_a)
                    row = [case.name, score_a, f"{ms_a:.1f}"]
                    if b:
                        score_b, ms_b = run_solver(b, checker, pattern, case,
                                                   args.out / "b" / case.name, args.timeout)
                        scores_b.append(score_b)
                        times_b.append(ms_b)
                        improvement = score_a - score_b if args.minimize else score_b - score_a
                        row += [score_b, f"{ms_b:.1f}", improvement]
                    writer.writerow(row)
                    f.flush()
                except (OSError, ValueError, subprocess.SubprocessError) as error:
                    sys.exit(f"{case.name}: {error}\nSee {args.out} for partial results and logs.")
        print(f"A: {len(cases)} cases, mean={statistics.mean(scores_a):.1f}, "
              f"worst wall={max(times_a):.1f} ms")
        if b:
            diffs = [(a - b if args.minimize else b - a) for a, b in zip(scores_a, scores_b)]
            wins = sum(x > 0 for x in diffs)
            losses = sum(x < 0 for x in diffs)
            print(f"B: mean={statistics.mean(scores_b):.1f}, worst wall={max(times_b):.1f} ms")
            print(f"B vs A: {wins} better / {len(diffs)-wins-losses} tied / {losses} worse; "
                  f"mean improvement={statistics.mean(diffs):.1f}, worst={min(diffs):+d}")
        print(args.out / "results.csv")
    except (OSError, re.error) as error:
        sys.exit(str(error))


if __name__ == "__main__":
    main()
