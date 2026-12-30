"""Check class and member include directives in the generated HTML."""

from html.parser import HTMLParser
from pathlib import Path
import re
import subprocess
import sys
import tempfile


class PageText(HTMLParser):
    def __init__(self):
        super().__init__()
        self.parts = []

    def handle_data(self, data):
        self.parts.append(data)


def check_member_includes(doxygen):
    with tempfile.TemporaryDirectory() as tmp:
        root = Path(tmp)
        (root / "widget.h").write_text(r"""
/** A widget. */
class Widget {
public:
    /** An ordinary method. */
    void ordinary();
    /** An explicitly documented include.
     *  \headerfile widget.h public.h
     */
    void custom();
};
""", encoding="utf-8")
        for verbatim in ("YES", "NO"):
            config = f"""INPUT = widget.h
OUTPUT_DIRECTORY = {verbatim}
QUIET = YES
GENERATE_LATEX = NO
HAVE_DOT = NO
VERBATIM_HEADERS = {verbatim}
"""
            subprocess.run([doxygen, "-"], input=config, text=True, cwd=root, check=True)
            page = PageText()
            page.feed((root / verbatim / "html" / "classWidget.html").read_text(encoding="utf-8"))
            includes = sorted(re.findall(r"#include\s*<([^>\n]+)>", "".join(page.parts)))
            assert includes == ["public.h", "widget.h"], (verbatim, includes)


if __name__ == "__main__":
    check_member_includes(sys.argv[1])
