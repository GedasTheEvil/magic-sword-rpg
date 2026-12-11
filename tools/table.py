"""The data tables (plan data-tables, src/world/tsv.h): TSV files in content/tables/.

    python3 tools/table.py show FILE

show: prints the table aligned for reading in a terminal, the header underlined, empty cells as `.`; comments and
empty lines left out. The game's reader (src/world/tsv.cpp) is the authority on what a cell means: `bin/tablecheck`
checks every table.
"""

import sys


def read_tsv(text):
    """(header, rows) of a table's text: cells trimmed, short rows filled with empty cells."""
    header, rows = None, []
    for line in text.splitlines():
        if not line.strip() or line.lstrip().startswith("#") or not line.replace("\t", "").strip():
            continue
        cells = [c.strip() for c in line.split("\t")]
        if header is None:
            header = cells
        else:
            rows.append(cells + [""] * (len(header) - len(cells)))
    return header or [], rows


def show(text):
    """The table as aligned lines."""
    header, rows = read_tsv(text)
    shown = [[c or "." for c in row] for row in rows]
    widths = [max([len(header[i])] + [len(r[i]) for r in shown if i < len(r)]) for i in range(len(header))]

    def line(cells):
        return "  ".join(c.ljust(w) for c, w in zip(cells, widths)).rstrip()

    out = [line(header), line(["-" * w for w in widths])]
    out += [line(r) for r in shown]
    return "\n".join(out)


def main(argv):
    if len(argv) != 2 or argv[0] != "show":
        print(__doc__.strip(), file=sys.stderr)
        return 2
    try:
        with open(argv[1], encoding="utf-8") as f:
            print(show(f.read()))
    except OSError as e:
        print(f"cannot read {argv[1]}: {e.strerror}", file=sys.stderr)
        return 1
    return 0


if __name__ == "__main__":
    sys.exit(main(sys.argv[1:]))
