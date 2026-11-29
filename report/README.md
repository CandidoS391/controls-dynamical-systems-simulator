# Technical report

This provisional report introduces the Computational Systems and EM Toolkit,
with a current emphasis on control systems and numerical simulation.

```text
report/
├── main.tex                    # Preamble, title page, contents, section order
├── references.bib              # Verified bibliographic entries
├── sections/
│   ├── introduction.tex
│   └── control_systems.tex
├── figures/                    # Reserved for report figures
├── appendices/                 # Reserved for supplementary material
├── build/                      # Local compilation artifacts and PDF
└── README.md
```

The empty figures and appendices directories contain `.gitkeep` placeholders.
No abstract, results, conclusion, or appendix content is included at this stage.
Author, institutional affiliation, and report date remain unset pending review.

## LaTeX configuration

The document uses the standard `article` class at 11 pt on letter paper with
one-inch margins. `amsmath` and `amssymb` support equations and matrices;
`graphicx` supports figures; `booktabs` and `tabularx` support tables. `listings`
provides code listings without shell escape or an external syntax highlighter.
`natbib` supplies numeric citations with BibTeX and the `plainnat` style.
`hyperref` and `cleveref` support linked references. Latin Modern fonts,
T1/UTF-8 encoding, `microtype`, and `xcolor` support typography and listing styles.

Add future sections as separate files and include them with `\input` in
`main.tex`. Use unique `sec:`, `eq:`, `fig:`, and `tab:` labels and `\cref` or
`\Cref` for references. Equations are numbered by section. Place future approved
figures in `figures/`; none of the existing generated outputs is copied or
included in this draft. When appendices are ready, add `\appendix` and the
relevant `\input` commands after the main sections.

## Compilation

Use a LaTeX installation containing pdfLaTeX, BibTeX, and the packages above.
From the repository root:

```sh
cd report
mkdir -p build
pdflatex -interaction=nonstopmode -halt-on-error -output-directory=build main.tex
bibtex build/main
pdflatex -interaction=nonstopmode -halt-on-error -output-directory=build main.tex
pdflatex -interaction=nonstopmode -halt-on-error -output-directory=build main.tex
```

The final document is `report/build/main.pdf`. Run all commands from `report/`
so section and bibliography paths resolve. On macOS with MacTeX installed outside
`PATH`, prefix the compiler and bibliography commands with `/Library/TeX/texbin/`.
The first LaTeX pass may report unresolved citations and cross-references;
BibTeX and the subsequent passes should resolve them. Review `build/main.log`
and `build/main.blg` for remaining diagnostics. No package installation is
performed by these commands.

## Sources and scope

Project-capability statements were checked against the repository documentation
and C++ implementations. The bibliography currently contains only Åström and
Murray's *Feedback Systems*, second edition (2021), with publication metadata
verified against the publisher's catalog linked in the entry. It supports the
introductory control-system context, not claims about project validation.
No experimental results or claims of hardware validation are included.
