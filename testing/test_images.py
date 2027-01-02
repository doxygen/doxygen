#!/usr/bin/env python3
"""Check which image files are copied to the output and which warnings are given for Markdown image links."""

import argparse
import os
from pathlib import Path
import re
import subprocess
import tempfile


# all images have their own path as contents
IMAGES = ["images/a/two.png", "images/b/two.png", "images/only.png", "images/up.png", "images/vector.svg",
          "images/upper.EPS", "images/meta.mps", "images/linked.png", "images/a/rel.png", "images/b/rel.png", "images/strip/strip.png",
          "docs/strip/strip.png", "outside/only.png", "outside/out.png", "docs/images/inc.png", "docs/images/own.svg",
          "docs/plain.png", "images/plain.png", "images/a/inc.png", "images/code.png", "images/snip.png",
          "images/a#b.png", "images/%22.png", "images/(é).png", "docs/images/c#d.png", "docs/images/c%d.png"]
# an image block is not possible inside these elements
INSIDE = [
    *((f"<{tag}>", f"</{tag}>") for tag in ("h1", "h2", "h3", "h4", "h5", "h6", "u", "s", "strike", "del", "ins", "sub", "sup", "SUB")),
    ('<h1 align="center">', "</h1>"), ('<a href="up.html">', "</a>"), ('<A HREF="up.html">', "</A>"), ('<a\nhref="up.html">', "</a>"),
    ('<a href="up.html"/>', "</a>"), ('<see cref="md_docs_2up">', "</see>"),
    ("<table><caption>", "</caption><tr><td>Cell</td></tr></table>"), ("<table><CAPTION>", "</CAPTION><tr><td>Cell</td></tr></table>"),
    (r"\link md_docs_2up text", r"\endlink"), ("@link md_docs_2up text", "@endlink"), ("{@link md_docs_2up text", "}"),
    # these only seem to be closed
    ("<sub>1<sub>2</sub>", "</sub>"), ('<a href="up.html">Text <!-- </a> -->', "</a>"), (r"<u>Text \</u>", "</u>"),
    (r"\link md_docs_2up endlink \\endlink", r"\endlink"), (r"\\\link md_docs_2up text", r"\endlink"),
    ("\\parblock\nText endparblock", r"\endparblock"), ('<a title="a>b" href="up.html">', "</a>"),
    ("<a title='a>b' href='up.html'>", "</a>"), ('<a title="</a>" href="up.html">', "</a>"), ("<u title='/>'>", "</u>"), ("<u class=a/>", "</u>"), ("<u class/>", "</u>"),
    ("""'"' <a href="up.html">""", "</a>"), (r'\"<u>\"', "</u>"),
]
# but it is after these
AFTER = ["{@link md_docs_2up text}", '<a name="top"/>', "<h2>Heading</h2>", "<span>Text</span>", r"set\<S\>", "`<sub>`", "```\nset<S> <u>\n```",
         '<a name="named"/> `href`', '<a name="href"/>', '<a href="up.html">Text</a >', "<!-- <u> -->",
         # these are not tags, or not a link
         "for 0<u<1, see `f`", "0<s && s>1", '<a title="<u>" href="up.html">Text</a>', "<span title='<u>'>Text</span>", 'the "<u>" tag', r'"a \" <u> b"',
         '<a name="data" data-href="up.html">']
DOCS = {
    "docs/image.h": r"""/** \file
 *  \image html a/two.png
 *  \image docbook a/two.png
 *  \image docbook unknown/only.png
 */
""",
    "docs/up.md": "# Up\n\n![Up](../images/up.png)\n",
    "docs/rel.md": "# Rel\n\n![Rel](../images/b/rel.png)\n",
    "docs/symlink.md": "# Symlink\n\n![Symlink](./link/linked.png)\n",
    # not supported by LaTeX
    "docs/vector.md": "# Vector\n\n![Vector](../images/vector.svg)\n\n![Upper](../images/upper.EPS)\n\n"
                      "![Meta](../images/meta.mps)\n",
    # this image was already found before by its name
    "docs/own.md": "# Own\n\n![Own](./images/own.svg)\n",
    "docs/climb.md": "# Climb\n\n![Climb](" + "../" * 40 + "images/up.png)\n",
    # these characters have a special meaning in a URL
    "docs/special.md": "# Special\n\n![Hash](../images/a#b.png)\n\n![Percent](../images/%2522.png)\n",
    "docs/encoded.md": "# Encoded\n\n![Encoded](../images/%28%c3%A9%29.png)\n",
    # not the path of an image: these end the path, are part of a name and are not valid UTF-8
    "docs/invalid.md": "# Invalid\n\n![Null](../images/up.png%00/up.png)\n\n![Backslash](../images%5Cup.png)\n\n![Bytes](../images/%FF.png)\n",
    # these links are found by their name as before; an image with a % was never found
    "docs/byname.md": "# By name\n\n![Hash](./images/c#d.png)\n\n![Percent](./images/c%d.png)\n",
    # an image that is not in IMAGE_PATH; without a directory the name is enough, as for \image
    "docs/outside.md": "# Outside\n\n| A | B |\n|---|---|\n| 1 | 2 |\n\n- item \"\\\\iline 50 \"\n\n  ![Outside](../outside/out.png)\n\n"
                       "![Other](../outside/only.png)\n",
    "docs/plain.md": "# Plain\n\n![Plain](./plain.png)\n",
    # both directories are in STRIP_FROM_INC_PATH, so \image only finds the first image
    "docs/strip/strip.md": "# Strip\n\n![Strip](./strip.png)\n",
    # an included link is relative to the included file, which is in another directory
    "docs/include.h": "/** \\file\n *  \\include{doc} text/include.md\n *\n *  ![Outside](../outside/out.png)\n */\n",
    "text/include.md": "Text\n\n![Include](../docs/images/inc.png)\n\n![Outside](.././outside/out.png)\n\n"
                       "\\image html up.png",
    "docs/snippet.md": "# Snippet\n\n\\snippet{doc} text/sub/snippet.md Block\n\n![Outside](../outside/out.png)\n",
    "text/sub/snippet.md": "Text\n\n<!-- [Block] -->\n![Snippet](../../images/snip.png)\n\n"
                           "![Outside](../../outside/out.png) in a 19\" rack\n<!-- [Block] -->\n",
    # a command in a code block is not a command and neither is an escaped command
    "docs/code.md": "# Code\n\n```\n\\ifile \"text/sub/snippet.md\" \\iline 50\n```\n\n"
                    "\"\\\\ifile \"text/sub/snippet.md\" x\"\n\n![Code](../images/code.png)\n",
    # an image in a title should not end the title
    "docs/title.h": "/** \\file\n *  Text. \\par ![Par](../images/up.png) Par title\n *  Text\n */\n"
                    "/** \\defgroup grp ![Group](../images/up.png) Group title */\n"
                    "/** \\requirement req ![Requirement](../images/up.png) Requirement title\n *  Text\n */\n",
    "docs/inside.md": "# Inside\n\n" + "".join(f"{begin}\n\n![Inside](../images/up.png)\n\n{end}\n\n" for begin, end in INSIDE),
    "docs/after.md": "# After\n\n" + "".join(f"{text}\n\n![After](../images/up.png)\n\n" for text in AFTER),
    "docs/twice.md": "# ![Twice](../images/b/rel.png) Twice title\n\n[![Link](../images/b/rel.png)](twice.md) text\n",
}
NOT_FOUND = "is not found in IMAGE_PATH. Please add the file or its directory to IMAGE_PATH."
NO_NAME = "has no unique name without special characters in IMAGE_PATH."
NOT_ALONE = "has no unique file name in IMAGE_PATH, which is needed for an image that does not stand alone."
WARNINGS = [
    "docs/byname.md:5: warning: image file ./images/c is not found in IMAGE_PATH: assuming external image.",
    "docs/image.h:4: warning: image file unknown/only.png is not found in IMAGE_PATH: assuming external image.",
    f"docs/include.h:4: warning: image '../outside/out.png' is not copied for this link, because 'outside/out.png' {NOT_FOUND}",
    "docs/inside.md:112: warning: HTML tag ('<a/>') may not use the 'empty tag' XHTML syntax.",
    f"docs/outside.md:11: warning: image '../outside/only.png' is not copied for this link, because 'outside/only.png' {NOT_FOUND}",
    f"docs/outside.md:9: warning: image '../outside/out.png' is not copied for this link, because 'outside/out.png' {NOT_FOUND}",
    "docs/plain.md:3: warning: image './plain.png' is replaced by 'images/plain.png', "
    f"because 'docs/plain.png' {NOT_FOUND}",
    f"docs/snippet.md:5: warning: image '../outside/out.png' is not copied for this link, because 'outside/out.png' {NOT_FOUND}",
    f"docs/special.md:3: warning: image '../images/a#b.png' is not copied for this link, because 'images/a#b.png' {NO_NAME}",
    f"docs/special.md:5: warning: image '../images/%2522.png' is not copied for this link, because 'images/%22.png' {NO_NAME}",
    "docs/strip/strip.md:3: warning: image './strip.png' is replaced by 'images/strip/strip.png', "
    f"because 'docs/strip/strip.png' {NO_NAME}",
    f"docs/twice.md:1: warning: image '../images/b/rel.png' is not copied for this link, because 'images/b/rel.png' {NOT_ALONE}",
    f"docs/twice.md:3: warning: image '../images/b/rel.png' is not copied for this link, because 'images/b/rel.png' {NOT_ALONE}",
    f"text/include.md:5: warning: image '.././outside/out.png' is not copied for this link, because 'outside/out.png' {NOT_FOUND}",
    f"text/sub/snippet.md:6: warning: image '../../outside/out.png' is not copied for this link, because 'outside/out.png' {NOT_FOUND}",
]


def check(condition, message):
    if not condition:
        raise AssertionError(message)


def run_doxygen(doxygen, root, doc_errors=True, pdflatex=True):
    """Creates the input below root, runs doxygen and returns the warnings."""
    for name, contents in [*DOCS.items(), *((image, image) for image in IMAGES)]:
        file = root / name
        file.parent.mkdir(parents=True, exist_ok=True)
        file.write_text(contents, encoding="utf-8")
    try:
        (root / "docs/link").symlink_to(Path("../images"), target_is_directory=True)
    except OSError:  # not allowed for each user on Windows
        pass
    try:
        (root / "images" / os.fsdecode(b"\xff.png")).write_text("bytes", encoding="utf-8")
    except (OSError, UnicodeError):  # only possible on Linux
        pass
    config = f"""
INPUT            = docs docs/strip
EXAMPLE_PATH     = .
IMAGE_PATH       = images images/a images/b images/strip docs/strip docs/images
STRIP_FROM_INC_PATH = "{root.as_posix()}/images/strip" "{root.as_posix()}/docs/strip"
OUTPUT_DIRECTORY = out
NUM_PROC_THREADS = 1
GENERATE_RTF     = YES
GENERATE_XML     = YES
GENERATE_DOCBOOK = YES
QUIET            = YES
WARN_IF_DOC_ERROR = {"YES" if doc_errors else "NO"}
USE_PDFLATEX     = {"YES" if pdflatex else "NO"}
"""
    result = subprocess.run([doxygen, "-"], input=config, encoding="utf-8", cwd=root, check=True,
                            stderr=subprocess.PIPE)
    return result.stderr.replace(root.as_posix() + "/", "").splitlines()


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--doxygen", required=True, help="path to the doxygen executable")
    args = parser.parse_args()

    # a space and an @ in the path should not matter
    with tempfile.TemporaryDirectory(prefix="doxygen images @ x ") as tmp:
        root = Path(tmp).resolve()
        warnings = run_doxygen(str(Path(args.doxygen).resolve()), root)

        def check_copied(name, source, outputs):
            for output in outputs:
                file = root / "out" / output / name
                check(file.is_file(), f"{name} is not copied to {output}")
                check(file.read_text(encoding="utf-8") == source, f"wrong {name} in {output}")

        check_copied("two.png", "images/a/two.png", ["html", "xml", "docbook"])
        check(not (root / "out/docbook/only.png").exists(), "image that was not asked for is copied")

        def read_output(pattern):
            return next((root / "out").glob(pattern)).read_text(encoding="utf-8")

        check_copied("up.png", "images/up.png", ["html", "latex", "rtf", "xml", "docbook"])
        check_copied("rel.png", "images/b/rel.png", ["html", "latex", "rtf", "xml", "docbook"])
        check_copied("inc.png", "docs/images/inc.png", ["html", "latex", "rtf", "xml", "docbook"])
        check_copied("snip.png", "images/snip.png", ["html"])
        check_copied("code.png", "images/code.png", ["html", "latex", "rtf", "xml", "docbook"])
        check_copied("(é).png", "images/(é).png", ["html", "latex", "rtf", "xml", "docbook"])
        check_copied("vector.svg", "images/vector.svg", ["html"])
        check_copied("upper.EPS", "images/upper.EPS", ["html"])
        if (root / "docs/link").exists():
            check_copied("linked.png", "images/linked.png", ["html"])
        for file, name in (("vector", "vector.svg"), ("vector", "upper.EPS"), ("own", "own.svg")):
            check(name not in read_output(f"latex/md_*{file}.tex"), f"{name} is used in latex")
        check("meta.mps" in read_output("latex/md_*vector.tex"), "meta.mps is not used in latex")
        check("../images/up.png\"" in read_output("html/md_*climb.html"), "image that does not exist is found")
        for link in ("../images/up.png%00/up.png", "../images%5Cup.png", "../images/%FF.png"):
            check(f'"{link}"' in read_output("html/md_*invalid.html"), f"{link} is changed")
        check(read_output("xml/md_*inside.xml").count('type="html"') == len(INSIDE), "image inside an element is missing")
        check('type="latex"' not in read_output("xml/md_*inside.xml"), "image block inside an element")
        check(read_output("xml/md_*after.xml").count('type="latex"') == len(AFTER), "no image block after an element")
        # a link starting with ./ that is not resolved is still searched for by name
        check_copied("plain.png", "images/plain.png", ["html"])
        check_copied("strip.png", "images/strip/strip.png", ["html"])
        check_copied("c#d.png", "docs/images/c#d.png", ["html", "latex", "rtf", "xml", "docbook"])
        for name in ("out.png", "a#b.png", "%22.png"):
            check(not (root / "out/html" / name).exists(), f"{name} is copied")
        for file, title in (("title_8h", "Par"), ("group__grp", "Group"), ("requirement_req", "Requirement"),
                            ("md_*twice", "Twice")):
            check(re.search(rf"<title>\s*<image [^>]*>\s*(</image>)?\s*{title} title", read_output(f"xml/{file}.xml")),
                  f"{title} title is not complete")

        check(sorted(warnings) == WARNINGS, "unexpected warnings:\n" + "\n".join(sorted(warnings)))
        warnings = run_doxygen(str(Path(args.doxygen).resolve()), root, doc_errors=False, pdflatex=False)
        check(not warnings, "warnings without WARN_IF_DOC_ERROR:\n" + "\n".join(warnings))
        check("up.png" not in read_output("latex/md_*up.tex"), "up.png is used in latex without pdflatex")
        check("meta.mps" in read_output("latex/md_*vector.tex"), "meta.mps is not used in latex without pdflatex")


if __name__ == "__main__":
    main()
