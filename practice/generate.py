"""Generate synthetic 365-day Scheduling practice cases."""
import argparse
import random
from pathlib import Path

parser = argparse.ArgumentParser(description=__doc__)
parser.add_argument("output_dir", type=Path)
parser.add_argument("--count", type=int, default=20)
parser.add_argument("--start-seed", type=int, default=0)
args = parser.parse_args()
if args.count <= 0 or args.start_seed < 0:
    parser.error("count must be positive and start-seed nonnegative")
args.output_dir.mkdir(parents=True, exist_ok=True)
for seed in range(args.start_seed, args.start_seed + args.count):
    rng = random.Random(seed)
    with (args.output_dir / f"{seed:04d}.txt").open("w", encoding="ascii") as output:
        print(365, file=output)
        print(*(rng.randint(0, 100) for _ in range(26)), file=output)
        for _ in range(365):
            print(*(rng.randint(0, 20000) for _ in range(26)), file=output)
