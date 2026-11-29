#!/usr/bin/env python3
"""Merge GCC gcov JSON reports by source line, not by template instantiation."""
import argparse
import gzip
import json
from pathlib import Path
import subprocess
import tempfile


def measure(root, build, gcov):
    coverage = {}
    notes = sorted(build.rglob('*.gcno'))
    if not notes:
        raise RuntimeError('No .gcno files: configure with -DENABLE_COVERAGE=ON')
    with tempfile.TemporaryDirectory() as directory:
        for note in notes:
            subprocess.run([gcov, '--json-format', str(note)], cwd=directory,
                           check=True, stdout=subprocess.DEVNULL)
            for report in Path(directory).glob('*.gcov.json.gz'):
                with gzip.open(report, 'rt', encoding='utf-8') as stream:
                    data = json.load(stream)
                for source in data['files']:
                    path = Path(data['current_working_directory']) / source['file']
                    try:
                        relative = path.resolve().relative_to(root)
                    except ValueError:
                        continue
                    if relative.parts[0] not in {'include', 'src', 'cli'}:
                        continue
                    lines = coverage.setdefault(relative, {})
                    for line in source['lines']:
                        number = line['line_number']
                        lines[number] = lines.get(number, 0) + line['count']
                report.unlink()
    return coverage


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--build', required=True, type=Path)
    parser.add_argument('--gcov', default='gcov')
    parser.add_argument('--min', type=float, default=90.0, help='Strict lower bound for line coverage')
    parser.add_argument('--show-missing', action='store_true')
    args = parser.parse_args()
    root = Path(__file__).resolve().parents[1]
    coverage = measure(root, args.build.resolve(), args.gcov)
    total = covered = 0
    print(f'{"File":45} {"Hit":>6} {"Lines":>6} {"Coverage":>9}')
    for path, lines in sorted(coverage.items()):
        if not lines:
            continue
        hit = sum(count > 0 for count in lines.values())
        total += len(lines)
        covered += hit
        print(f'{str(path):45} {hit:6} {len(lines):6} {100 * hit / len(lines):8.2f}%')
        if args.show_missing:
            missing = sorted(number for number, count in lines.items() if count == 0)
            if missing:
                print('  Uncovered:', ', '.join(map(str, missing)))
    if not total:
        raise RuntimeError('No executable project lines found')
    ratio = 100 * covered / total
    print(f'{"TOTAL":45} {covered:6} {total:6} {ratio:8.2f}%')
    return 0 if ratio > args.min else 1


if __name__ == '__main__':
    raise SystemExit(main())
