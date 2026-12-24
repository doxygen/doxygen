#!/usr/bin/env python3
"""Check PDF table wrapping; requires pdflatex and pdftotext."""

import argparse
import csv
import io
from pathlib import Path
import re
import subprocess
import tempfile


SOURCE = r"""
/**
\mainpage Table wrapping

Some text:

K | V
--|--
A | 10
B | 12

More text.

Version | Macro | Value | Product Name | Release
--------|-------|-------|--------------|--------
10.0 | MAC_OS_X_VERSION_10_0 | 1000 | Cheetah | 2001
10.1 | MAC_OS_X_VERSION_10_1 | 1010 | Puma | 2001
10.10 | MAC_OS_X_VERSION_10_10 | 101000 | Yosemite | 2014
10.11 | MAC_OS_X_VERSION_10_11 | 101100 | El Capitan | 2015
11.0 | MAC_OS_VERSION_11_0 | 110000 | Big Sur | 2020
12.0 | MAC_OS_VERSION_12_0 | 120000 | Monterey | 2021

Long identifier | Description
----------------|------------
alpha_beta_gamma_delta_epsilon_zeta_eta_theta_iota_kappa_lambda_mu_nu_xi_omicron_pi_rho_sigma_tau_upsilon_phi_chi_psi_omega | test

<table>
<caption id="span_caption">Spanning caption</caption>
<tr><th colspan="2">Spanning heading</th></tr>
<tr><td>Complex</td><td>complex_identifier_with_underscores</td></tr>
</table>

<table>
<thead>
<tr><th>First heading</th><th>Value</th></tr>
<tr><th>Second heading</th><th>Value</th></tr>
</thead>
<tbody><tr><td>First value</td><td>Second value</td></tr></tbody>
</table>

<table>
<tr><td>Outer</td><td>
<table>
<tr><td>nested_identifier_with_underscores</td><td>Nested</td></tr>
</table>
</td></tr>
</table>

<table>
<tr><td>\latexonly \parbox{60pt}{narrowone\_\+narrowtwo\_\+narrowthree} \endlatexonly</td><td>Narrow</td></tr>
</table>
*/

/** \file */

/**
 * Check traits.
 * \param[in] bits trait bits
 * \param[in] pen_id a known pen identifier, or zero for the current pen
 */
void pen_traits(int bits, int pen_id);

/**
 * Check a long parameter name.
 * \param[in] argument_alpha_beta_gamma_delta_epsilon_zeta_eta_theta_iota_kappa_lambda_mu_nu_xi_omicron_pi_rho_sigma_tau_upsilon_phi_chi_psi_omega a long name
 */
void long_parameter(int argument_alpha_beta_gamma_delta_epsilon_zeta_eta_theta_iota_kappa_lambda_mu_nu_xi_omicron_pi_rho_sigma_tau_upsilon_phi_chi_psi_omega);
"""


def run(*args, **kwargs):
    subprocess.run(args, check=True, **kwargs)


def check_parameter_pagination(latex, pdflatex, pdftotext):
    large_rows = "".join(
        rf"LargeRow{i:02} & description \\ \hline" + "\n"
        for i in range(60)
    )
    huge_rows = "".join(
        rf"HugeRow{i:02} & \rule{{0pt}}{{250pt}} description \\ \hline" + "\n"
        for i in range(70)
    )
    wrapped_description = "wrapped description " * 40
    source = r"""
\documentclass{article}
\usepackage{hyperref}
\usepackage{doxygen}
\begin{document}
\vspace*{0.25\textheight}
FitsBefore
\begin{DoxyParams}{FitsHeading}
FitsFirst & first description \\ \hline
FitsLast & last description \\ \hline
\end{DoxyParams}
\clearpage
\vspace*{\dimexpr\textheight-75pt\relax}
NearBefore
\begin{DoxyParams}{NearHeading}
NearFirst & first description \\ \hline
NearLast & last description \\ \hline
\end{DoxyParams}
\clearpage
\vspace*{0.75\textheight}
WrappedBefore
\begin{DoxyParams}{WrappedHeading}
WrappedFirst & """ + wrapped_description + r""" \\ \hline
WrappedLast & last description \\ \hline
\end{DoxyParams}
\clearpage
\vspace*{0.3\textheight}
LargeBefore
\begin{DoxyParams}{LargeHeading}
""" + large_rows + r"""
\end{DoxyParams}
\clearpage
\begin{DoxyParams}{HugeHeading}
""" + huge_rows + r"""
\end{DoxyParams}
\end{document}
"""
    (latex / "pagination.tex").write_text(source, encoding="utf-8")
    run(pdflatex, "-interaction=nonstopmode", "-halt-on-error", "pagination.tex",
        cwd=latex, stdout=subprocess.DEVNULL)
    result = subprocess.run(
        [pdftotext, "-layout", str(latex / "pagination.pdf"), "-"],
        check=True, stdout=subprocess.PIPE, encoding="utf-8",
    ).stdout
    pages = result.split("\f")

    def page_of(text):
        matching = [i for i, page in enumerate(pages) if re.search(rf"\b{text}\b", page)]
        if len(matching) != 1:
            raise AssertionError(f"Expected {text} on exactly one page: {matching}")
        return matching[0]

    if len({page_of(text) for text in
            ("FitsBefore", "FitsHeading", "FitsFirst", "FitsLast")}) != 1:
        raise AssertionError("A parameter table that fits was moved or split")
    near_page = page_of("NearHeading")
    if page_of("NearBefore") >= near_page or any(
            page_of(text) != near_page for text in ("NearFirst", "NearLast")):
        raise AssertionError("A short parameter table was not kept together on the next page")
    wrapped_page = page_of("WrappedHeading")
    if page_of("WrappedBefore") >= wrapped_page or any(
            page_of(text) != wrapped_page for text in ("WrappedFirst", "WrappedLast")):
        raise AssertionError("A wrapped parameter table was not kept together on the next page")
    large_page = page_of("LargeHeading")
    if (page_of("LargeBefore") != large_page or page_of("LargeRow00") != large_page
            or page_of("LargeRow59") <= large_page):
        raise AssertionError("An oversized parameter table did not break across pages")
    if page_of("HugeRow69") <= page_of("HugeHeading"):
        raise AssertionError("A very tall parameter table did not break across pages")


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--doxygen", required=True, help="path to the doxygen executable")
    parser.add_argument("--pdflatex", default="pdflatex")
    parser.add_argument("--pdftotext", default="pdftotext")
    args = parser.parse_args()

    with tempfile.TemporaryDirectory(prefix="doxygen-latex-tables-") as tmp:
        root = Path(tmp)
        source = root / "tables.h"
        source.write_text(SOURCE, encoding="utf-8")
        config = root / "Doxyfile"
        config.write_text(
            f'INPUT = "{source.as_posix()}"\n'
            f'OUTPUT_DIRECTORY = "{root.as_posix()}"\n'
            "QUIET = YES\nGENERATE_HTML = NO\nGENERATE_LATEX = YES\n"
            "COMPACT_LATEX = YES\n",
            encoding="utf-8",
        )
        run(args.doxygen, str(config))
        latex = root / "latex"
        tex = (latex / "index.tex").read_text(encoding="utf-8")
        if r"MAC\_\+OS" not in tex or r"MAC\+\_" in tex:
            raise AssertionError("Underscore breaks are not emitted after the underscore")
        for header in (r"\begin{DoxyTable}{2}{}{}{1}",
                       r"\begin{DoxyTable}{5}{}{}{1}",
                       r"\begin{DoxyTable}{2}{}{}{0}",
                       r"\begin{DoxyTable}{2}{}{}{2}",
                       r"\begin{DoxyTableNested}{2}{0}"):
            if header + "\n" not in tex:
                raise AssertionError(f"Incorrect table arguments: {header}")
        if not re.search(r"\\begin\{DoxyTable\}\{2\}\{Spanning caption\}\{[^{}]+\}\{1\}\n", tex):
            raise AssertionError("Incorrect captioned table arguments")
        run(args.pdflatex, "-interaction=nonstopmode", "-halt-on-error", "refman.tex",
            cwd=latex)
        result = subprocess.run(
            [args.pdftotext, "-layout", str(latex / "refman.pdf"), "-"],
            check=True, stdout=subprocess.PIPE, encoding="utf-8",
        ).stdout
        bbox = subprocess.run(
            [args.pdftotext, "-tsv", str(latex / "refman.pdf"), "-"],
            check=True, stdout=subprocess.PIPE, encoding="utf-8",
        ).stdout
        rows = list(csv.DictReader(io.StringIO(bbox), delimiter="\t"))
        words = [word for word in rows if word["level"] == "5"]

        def check_gap(first, second, maximum):
            left = next(word for word in words if word["text"] == first)
            right = next(word for word in words if word["text"] == second)
            gap = float(right["left"]) - float(left["left"]) - float(left["width"])
            if left["page_num"] != right["page_num"] or not 0 <= gap <= maximum:
                raise AssertionError(f"Unnecessary gap between {first} and {second}: {gap:.2f}pt")

        check_gap("K", "V", 20)
        check_gap("Complex", "complex_identifier_with_underscores", 20)
        check_gap("Outer", "nested_identifier_with_underscores", 25)
        check_gap("nested_identifier_with_underscores", "Nested", 20)
        check_gap("bits", "trait", 35)
        wide_cell = next(word for word in words if word["text"] == "test")
        page = next(row for row in rows
                    if row["level"] == "1" and row["page_num"] == wide_cell["page_num"])
        if not 0.7 * float(page["width"]) < float(wide_cell["left"]) < float(page["width"]):
            raise AssertionError("The oversized table did not use the available page width")
        for version, name in (
            ("10.0", "MAC_OS_X_VERSION_10_0"),
            ("10.1", "MAC_OS_X_VERSION_10_1"),
            ("10.10", "MAC_OS_X_VERSION_10_10"),
            ("10.11", "MAC_OS_X_VERSION_10_11"),
            ("11.0", "MAC_OS_VERSION_11_0"),
            ("12.0", "MAC_OS_VERSION_12_0"),
        ):
            if not re.search(rf"{re.escape(version)}\s+{name}\b", result):
                raise AssertionError(f"Unnecessary table break in {name}:\n{result}")
        if not re.search(r"pen_id\s+a known pen identifier", result):
            raise AssertionError(f"Unnecessary parameter-name break:\n{result}")
        for name in ("complex_identifier_with_underscores", "nested_identifier_with_underscores"):
            if name not in result:
                raise AssertionError(f"Unnecessary complex-table break in {name}:\n{result}")
        if not re.search(r"_[^\w\s]+[^\n]*\n\s*[a-z]+_", result):
            raise AssertionError(f"Long identifier did not break after an underscore:\n{result}")
        if not re.search(r"argument_alpha_[^\n]*_[^\w\s]+[^\n]*\n\s*[a-z]+_", result):
            raise AssertionError(f"Long parameter did not break after an underscore:\n{result}")
        if not re.search(r"narrowone_[^\n]*\n\s*narrowtwo_", result):
            raise AssertionError(f"Identifier did not wrap in a narrow table cell:\n{result}")
        check_parameter_pagination(latex, args.pdflatex, args.pdftotext)


if __name__ == "__main__":
    main()
