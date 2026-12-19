#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-or-later
"""Regenerate docs/PANDUAN_PENGGUNA.md from the in-app guide (ui/qml/GuideContent.js).

Usage: scripts/gen-guide-md.py VERSION
"""
import html, json, pathlib, re, sys

root = pathlib.Path(__file__).resolve().parent.parent
version = sys.argv[1] if len(sys.argv) > 1 else "dev"
js = (root / "ui/qml/GuideContent.js").read_text(encoding="utf-8")


def sections(name):
    m = re.search(r"var %s = (\[.*?\n\]);" % name, js, re.S)
    return json.loads(m.group(1))


def md(h):
    h = h.replace("\n", " ")
    h = re.sub(r"</?b>", "**", h)
    h = re.sub(r"</?i>", "*", h)
    h = re.sub(r"<kbd>(.*?)</kbd>", r"**\1**", h)

    def table(m):
        rows = re.findall(r"<tr>(.*?)</tr>", m.group(0), re.S)
        out = []
        for i, r in enumerate(rows):
            cells = [re.sub(r"<[^>]+>", "", c).strip() for c in re.findall(r"<t[dh][^>]*>(.*?)</t[dh]>", r, re.S)]
            out.append("| " + " | ".join(cells) + " |")
            if i == 0:
                out.append("|" + "---|" * len(cells))
        return "\n\n" + "\n".join(out) + "\n\n"

    h = re.sub(r"<table.*?</table>", table, h, flags=re.S)

    def olist(m):
        items = re.findall(r"<li>(.*?)</li>", m.group(1), re.S)
        return "\n\n" + "\n".join("%d. %s" % (i + 1, t.strip()) for i, t in enumerate(items)) + "\n\n"

    h = re.sub(r"<ol>(.*?)</ol>", olist, h, flags=re.S)
    h = re.sub(r"<ul>(.*?)</ul>", lambda m: "\n\n" + "\n".join("- " + t.strip() for t in re.findall(r"<li>(.*?)</li>", m.group(1), re.S)) + "\n\n", h, flags=re.S)
    h = re.sub(r"<p>(.*?)</p>", r"\n\n\1\n\n", h, flags=re.S)
    h = re.sub(r"<br\s*/?>", "  \n", h)
    h = re.sub(r"<[^>]+>", "", h)
    h = html.unescape(h)
    return re.sub(r"\n{3,}", "\n\n", h).strip()


out = ["# Panduan Pengguna — Virtual ATEM Studio %s" % version, "",
       "> Panduan yang sama tersedia dalam aplikasi (butang **Panduan** atau kekunci **H**), dalam Bahasa Melayu dan English.", ""]
for i, (t, b) in enumerate(sections("ms"), 1):
    out += ["## %d. %s" % (i, t), "", md(b), ""]
out += ["# User Guide (English)", ""]
for i, (t, b) in enumerate(sections("en"), 1):
    out += ["## %d. %s" % (i, t), "", md(b), ""]
(root / "docs/PANDUAN_PENGGUNA.md").write_text("\n".join(out), encoding="utf-8")
print("docs/PANDUAN_PENGGUNA.md: %d + %d sections" % (len(sections("ms")), len(sections("en"))))
