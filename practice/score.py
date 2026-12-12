"""Independent checker for the Scheduling practice problem. Usage: score.py INPUT OUTPUT."""
import sys
from pathlib import Path


def score(input_path, output_path):
    data = list(map(int, Path(input_path).read_text().split()))
    answer = [int(t) - 1 for t in Path(output_path).read_text().split()]
    days = data[0]
    if len(answer) != days or any(not 0 <= t < 26 for t in answer):
        raise ValueError("output must contain exactly D integers between 1 and 26")
    cost = data[1:27]
    last = [0] * 26
    satisfaction = 0
    for day, t in enumerate(answer, 1):
        satisfaction += data[27 + 26 * (day - 1) + t]
        last[t] = day
        satisfaction -= sum(cost[j] * (day - last[j]) for j in range(26))
    return max(0, satisfaction + 1_000_000)


if __name__ == "__main__":
    try:
        print(f"score={score(*sys.argv[1:])}")
    except (IndexError, OSError, TypeError, ValueError) as error:
        sys.exit(str(error))
