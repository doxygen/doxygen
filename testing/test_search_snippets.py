#!/usr/bin/env python3
"""Check that recording snippets does not add example files to server search."""

import argparse
from pathlib import Path
import subprocess
import tempfile


def check_search(doxygen, root, external, browser):
    output = f"out-{external}-{browser}"
    config = f"""
INPUT = real.cpp
EXAMPLE_PATH = examples
OUTPUT_DIRECTORY = {output}
SEARCHENGINE = YES
SERVER_BASED_SEARCH = YES
EXTERNAL_SEARCH = {external}
SOURCE_BROWSER = {browser}
GENERATE_LATEX = NO
HAVE_DOT = NO
QUIET = YES
"""
    subprocess.run([doxygen, "-"], input=config, cwd=root, encoding="utf-8", check=True)
    html = root / output / "html"
    if "inside_snippet" not in (html / "index.html").read_text(encoding="utf-8"):
        raise AssertionError("The snippet was not rendered")

    index = root / output / "searchdata.xml" if external == "YES" else html / "search" / "search.idx"
    data = index.read_bytes()
    if b"overview" not in data:
        raise AssertionError(f"Missing page text in {index}")
    for token in (b"demo_8cpp_source", b"inside_snippet", b"outside_snippet"):
        if token in data:
            raise AssertionError(f"Unexpected example entry {token!r} in {index}")
    if browser == "YES" and (b"real_8cpp_source.html" not in data or b"genuine_source" not in data):
        raise AssertionError(f"Missing input source in {index}")


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--doxygen", required=True, help="path to the doxygen executable")
    args = parser.parse_args()
    doxygen = str(Path(args.doxygen).resolve())
    with tempfile.TemporaryDirectory(prefix="doxygen-search-snippets-") as tmp:
        root = Path(tmp)
        (root / "examples").mkdir()
        (root / "examples" / "demo.cpp").write_text(
            "int outside_snippet;\n//! [sample]\nint inside_snippet;\n//! [sample]\n",
            encoding="utf-8")
        (root / "real.cpp").write_text(
            "/** \\mainpage Main\n * An overview.\n * \\snippet demo.cpp sample\n */\n"
            "/** \\file */\n//! An input variable.\nint genuine_source;\n", encoding="utf-8")
        for external in ("NO", "YES"):
            for browser in ("NO", "YES"):
                check_search(doxygen, root, external, browser)


if __name__ == "__main__":
    main()
