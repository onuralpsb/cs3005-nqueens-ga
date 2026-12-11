#!/usr/bin/env python3
"""Converts docs/report.md to a single self-contained HTML (images embedded) for printing to PDF.
Requires: pip install markdown.   Usage: python3 scripts/build_report_html.py"""
import base64, os, re
import markdown

src = open("docs/report.md", encoding="utf-8").read()
html = markdown.markdown(src, extensions=["tables", "fenced_code"])

def embed(m):
    path = os.path.join("docs", m.group(1))
    data = base64.b64encode(open(path, "rb").read()).decode()
    return f'src="data:image/png;base64,{data}"'

html = re.sub(r'src="(figures/[^"]+)"', embed, html)
css = """body{font-family:Georgia,serif;max-width:820px;margin:2em auto;line-height:1.45;font-size:11pt}
table{border-collapse:collapse;font-size:9pt;margin:1em 0}td,th{border:1px solid #999;padding:3px 6px}
pre{background:#f4f4f4;padding:8px;font-size:9pt;overflow-x:auto}img{max-width:100%}
h1,h2,h3{font-family:Helvetica,Arial,sans-serif}h2{margin-top:1.6em}@media print{h2{page-break-after:avoid}}"""
open("docs/report.html", "w", encoding="utf-8").write(f"<!DOCTYPE html><html><head><meta charset='utf-8'><title>N-Queens GA report</title><style>{css}</style></head><body>{html}</body></html>")
print("wrote docs/report.html")
