#!/usr/bin/env python3
"""Check which image files are copied to the output."""

import argparse
from pathlib import Path
import subprocess
import tempfile


# all images have their own path as contents
IMAGES = ["images/a/two.png", "images/b/two.png", "images/only.png"]
DOCS = {
    "docs/image.h": r"""/** \file
 *  \image html a/two.png
 *  \image docbook a/two.png
 *  \image docbook unknown/only.png
 */
""",
}


def check(condition, message):
    if not condition:
        raise AssertionError(message)


def run_doxygen(doxygen, root):
    """Creates the input below root, runs doxygen and returns the warnings."""
    for name, contents in [*DOCS.items(), *((image, image) for image in IMAGES)]:
        file = root / name
        file.parent.mkdir(parents=True, exist_ok=True)
        file.write_text(contents, encoding="utf-8")
    config = """
INPUT            = docs
IMAGE_PATH       = images images/a images/b
OUTPUT_DIRECTORY = out
GENERATE_LATEX   = NO
GENERATE_XML     = YES
GENERATE_DOCBOOK = YES
QUIET            = YES
"""
    result = subprocess.run([doxygen, "-"], input=config, encoding="utf-8", cwd=root, check=True,
                            stderr=subprocess.PIPE)
    return result.stderr.replace(root.as_posix() + "/", "").splitlines()


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--doxygen", required=True, help="path to the doxygen executable")
    args = parser.parse_args()

    # a space and an @ in the path should not matter
    with tempfile.TemporaryDirectory(prefix="doxygen images @x ") as tmp:
        root = Path(tmp).resolve()
        run_doxygen(str(Path(args.doxygen).resolve()), root)

        def check_copied(name, source, outputs):
            for output in outputs:
                file = root / "out" / output / name
                check(file.is_file(), f"{name} is not copied to {output}")
                check(file.read_text(encoding="utf-8") == source, f"wrong {name} in {output}")

        check_copied("two.png", "images/a/two.png", ["html", "xml", "docbook"])
        check(not (root / "out/docbook/only.png").exists(), "image that was not asked for is copied")


if __name__ == "__main__":
    main()
