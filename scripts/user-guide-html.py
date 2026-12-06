"""Turns docs/user-guide/MatryoshkaV2-User-Guide.md into a print-ready HTML page.

Called by scripts/build-user-guide.ps1, which prints the page to PDF with Edge.
Usage: python user-guide-html.py <guide.md> <out.html>
"""
import pathlib
import re
import sys

import markdown

# A4 print styles. Colours follow the app's purple accent (qml/Theme.qml), but
# on white paper. Each chapter starts on a new page.
CSS = """
@page { size: A4; margin: 18mm 16mm 18mm 16mm; }
body { font-family: "Segoe UI", "Inter", sans-serif; font-size: 10.5pt; line-height: 1.45;
       color: #1d1b20; }
h1 { font-size: 26pt; color: #6b3fd4; margin: 0 0 4pt 0; }
h1 + p { color: #555; margin-top: 0; }
h2 { font-size: 17pt; color: #6b3fd4; border-bottom: 1.5pt solid #d9ccf7;
     padding-bottom: 3pt; margin-top: 0; break-before: page; }
h2#contents { break-before: auto; margin-top: 18pt; }
h3 { font-size: 12.5pt; color: #3b2a6b; margin: 14pt 0 4pt 0; break-after: avoid; }
p, li { orphans: 3; widows: 3; }
img { display: block; max-width: 100%; max-height: 120mm; margin: 8pt auto 2pt auto;
      border: 0.5pt solid #ccc; border-radius: 3pt; break-inside: avoid; }
p:has(> img) { break-inside: avoid; text-align: center; }
p.caption { text-align: center; font-size: 9pt; color: #666; margin-top: 0; }
code { font-family: "JetBrains Mono", Consolas, monospace; font-size: 9pt;
       background: #f2eefb; padding: 0 2pt; border-radius: 2pt; }
table { border-collapse: collapse; width: 100%; margin: 6pt 0; break-inside: avoid; font-size: 9.5pt; }
th, td { border: 0.5pt solid #ccc; padding: 3pt 5pt; text-align: left; vertical-align: top; }
th { background: #f2eefb; }
blockquote { margin: 8pt 0; padding: 6pt 10pt; background: #fff6e5; border-left: 3pt solid #e0a030; }
blockquote p { margin: 0; }
a { color: #6b3fd4; text-decoration: none; }
"""


def main() -> None:
    source = pathlib.Path(sys.argv[1]).resolve()
    out = pathlib.Path(sys.argv[2]).resolve()
    text = source.read_text(encoding="utf-8")
    body = markdown.markdown(text, extensions=["tables", "toc", "sane_lists"],
                             extension_configs={"toc": {"permalink": False}})
    # Image alt texts become captions under the pictures.
    body = body.replace('<p><img alt="', '<p class="figure"><img alt="')
    body = re.sub(r'<p class="figure"><img alt="([^"]*)" src="([^"]*)" />\s*</p>',
                  lambda m: f'<p class="figure"><img alt="{m[1]}" src="{m[2]}" /></p>'
                            f'<p class="caption">{m[1]}</p>', body)
    html = (f'<!doctype html><html lang="en"><head><meta charset="utf-8">'
            f'<base href="{source.parent.as_uri()}/">'
            f'<title>MatryoshkaV2 User Guide</title><style>{CSS}</style></head>'
            f'<body>{body}</body></html>')
    out.write_text(html, encoding="utf-8")


if __name__ == "__main__":
    main()
