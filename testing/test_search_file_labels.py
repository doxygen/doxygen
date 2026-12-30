#!/usr/bin/env python3
"""Check that files with the same name have distinct labels in the JavaScript search index."""

import argparse
import ast
from pathlib import Path
import subprocess
import tempfile


INPUT_DIR = Path(__file__).resolve().parent / "search_file_labels"
EXPECTED = ["a/same.h", "b/same.h", "c/same.h"]


def prepare_test(tmp):
    """Returns the output directory and the doxygen configuration that writes to it."""
    output = Path(tmp).resolve()
    config = (INPUT_DIR / "Doxyfile").read_text(encoding="utf-8")
    config += f'OUTPUT_DIRECTORY = "{output.as_posix()}"\n'
    return output, config


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--doxygen", required=True, help="path to the doxygen executable")
    args = parser.parse_args()

    with tempfile.TemporaryDirectory(prefix="doxygen-search-labels-") as tmp:
        output, config = prepare_test(tmp)
        subprocess.run([str(Path(args.doxygen).resolve()), "-"], input=config,
                       encoding="utf-8", cwd=INPUT_DIR, check=True)
        text = (output / "html" / "search" / "all_0.js").read_text(encoding="utf-8")

    # the data is a nested array of strings and numbers, which is also a valid Python literal
    data = ast.literal_eval(text[text.index("["):text.rindex("]") + 1])
    labels = [label for _, (_, *links) in data for _, _, label in links]
    if sorted(labels) != EXPECTED:
        raise AssertionError(f"Expected labels {EXPECTED}, got {labels}")


if __name__ == "__main__":
    main()
