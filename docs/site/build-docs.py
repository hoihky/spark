#!/usr/bin/env python3
"""Convert Afire markdown docs to static HTML pages under site/docs/."""

from __future__ import annotations

import re
import sys
from pathlib import Path

try:
    import markdown
    from markdown.extensions.tables import TableExtension
    from markdown.extensions.fenced_code import FencedCodeExtension
    from markdown.extensions.toc import TocExtension
except ImportError:
    print("Missing dependency: pip install markdown", file=sys.stderr)
    sys.exit(1)

REPO_ROOT = Path(__file__).resolve().parent.parent.parent
DOCS_ROOT = Path(__file__).resolve().parent.parent
OUT_DIR = DOCS_ROOT / "site" / "docs"

# Source markdown -> output HTML filename (under docs/site/docs/)
PAGES: list[tuple[Path, str, str]] = [
    (REPO_ROOT / "README.md", "readme.html", "Afire — README"),
    (DOCS_ROOT / "ARCHITECTURE_AND_DEVELOPER_GUIDE.md", "architecture-and-developer-guide.html", "Architecture & Developer Guide"),
    (DOCS_ROOT / "LIGHTING_AND_SHADOWS.md", "lighting-and-shadows.html", "Lighting & Shadows"),
    (DOCS_ROOT / "MATERIALS_AND_LIGHTING.md", "materials-and-lighting.html", "Materials & Lighting"),
    (DOCS_ROOT / "AFIRE_EDITOR_PLAN.md", "afire-editor-plan.html", "Afire Editor Plan"),
    (DOCS_ROOT / "VFX_ROADMAP.md", "vfx-roadmap.html", "VFX & Particles Roadmap"),
    (DOCS_ROOT / "GUI_EDITOR_ROADMAP.md", "gui-editor-roadmap.html", "GUI & Editor Roadmap"),
    (DOCS_ROOT / "ANIMATION_3D_ROADMAP.md", "animation-3d-roadmap.html", "3D Animation Roadmap"),
    (DOCS_ROOT / "WATER_ROADMAP.md", "water-roadmap.html", "Water Roadmap"),
    (DOCS_ROOT / "FOLIAGE_ROADMAP.md", "foliage-roadmap.html", "Foliage Roadmap"),
    (DOCS_ROOT / "ANIMATION_SAMPLE_ASSETS.md", "animation-sample-assets.html", "3D Animation Sample Assets"),
    (DOCS_ROOT / "BLENDER_GLTF_ANIMATION_EXPORT.md", "blender-gltf-animation-export.html", "Blender glTF Animation Export"),
    (DOCS_ROOT / "GLTF_DISPLAY_ROADMAP.md", "gltf-display-roadmap.html", "glTF Display Roadmap"),
    (DOCS_ROOT / "SCENE_AND_RENDERING_GAPS.md", "scene-and-rendering-gaps.html", "Scene & Rendering Gaps"),
    (DOCS_ROOT / "3D_ACTION_GAME_GAPS.md", "3d-action-game-gaps.html", "3D Action Game Gaps"),
    (DOCS_ROOT / "OPEN_WORLD_ACTION_ROADMAP.md", "open-world-action-roadmap.html", "Open World Action Roadmap"),
    (DOCS_ROOT / "FPS_CAMPAIGN_ROADMAP.md", "fps-campaign-roadmap.html", "FPS Campaign Roadmap"),
    (DOCS_ROOT / "AFIRE_SHARP.md", "afire-sharp.html", "afire-sharp (C# sibling repo)"),
    (DOCS_ROOT / "CSHARP_SCRIPTING.md", "csharp-scripting.html", "C# Scripting"),
    (DOCS_ROOT / "COMPONENT_SCRIPT_CODEGEN.md", "component-script-codegen.html", "Component Script Bindings"),
    (DOCS_ROOT / "BINDINGS_COVERAGE.md", "bindings-coverage.html", "C# Bindings Coverage"),
    (DOCS_ROOT / "LIT_RENDER_API.md", "lit-render-api.html", "Lit Render API (WorldRendering)"),
    (DOCS_ROOT / "SCENE_SUBMIT_AND_SPATIAL_REFACTOR.md", "scene-submit-and-spatial-refactor.html", "Scene Submit & Spatial Refactor"),
    (DOCS_ROOT / "CSHARP_SCENE_SUBMIT_SYNC.md", "csharp-scene-submit-sync.html", "C# Scene Submit Sync"),
    (DOCS_ROOT / "2D_ARPG_FEATURES.md", "2d-arpg-features.html", "2D ARPG Features"),
    (DOCS_ROOT / "GUI_TOOLKIT_ARCHITECTURE.md", "gui-toolkit-architecture.html", "GUI Toolkit Architecture"),
    (DOCS_ROOT / "CLION.md", "clion.html", "CLion"),
    (DOCS_ROOT / "README.md", "docs-readme.html", "Documentation Index"),
]

# Maps any .md basename (or docs/foo.md path) to site/docs HTML output.
MD_LINK_MAP: dict[str, str] = {src.name: dst for src, dst, _ in PAGES}
MD_LINK_MAP.update(
    {
        "ARCHITECTURE_AND_DEVELOPER_GUIDE.md": "architecture-and-developer-guide.html",
        "LIGHTING_AND_SHADOWS.md": "lighting-and-shadows.html",
        "MATERIALS_AND_LIGHTING.md": "materials-and-lighting.html",
        "AFIRE_EDITOR_PLAN.md": "afire-editor-plan.html",
        "VFX_ROADMAP.md": "vfx-roadmap.html",
        "GUI_EDITOR_ROADMAP.md": "gui-editor-roadmap.html",
        "ANIMATION_3D_ROADMAP.md": "animation-3d-roadmap.html",
        "WATER_ROADMAP.md": "water-roadmap.html",
        "FOLIAGE_ROADMAP.md": "foliage-roadmap.html",
        "ANIMATION_SAMPLE_ASSETS.md": "animation-sample-assets.html",
        "BLENDER_GLTF_ANIMATION_EXPORT.md": "blender-gltf-animation-export.html",
        "GLTF_DISPLAY_ROADMAP.md": "gltf-display-roadmap.html",
        "SCENE_AND_RENDERING_GAPS.md": "scene-and-rendering-gaps.html",
        "3D_ACTION_GAME_GAPS.md": "3d-action-game-gaps.html",
        "OPEN_WORLD_ACTION_ROADMAP.md": "open-world-action-roadmap.html",
        "FPS_CAMPAIGN_ROADMAP.md": "fps-campaign-roadmap.html",
        "AFIRE_SHARP.md": "afire-sharp.html",
        "CSHARP_SCRIPTING.md": "csharp-scripting.html",
        "COMPONENT_SCRIPT_CODEGEN.md": "component-script-codegen.html",
        "BINDINGS_COVERAGE.md": "bindings-coverage.html",
        "LIT_RENDER_API.md": "lit-render-api.html",
        "SCENE_SUBMIT_AND_SPATIAL_REFACTOR.md": "scene-submit-and-spatial-refactor.html",
        "CSHARP_SCENE_SUBMIT_SYNC.md": "csharp-scene-submit-sync.html",
        "2D_ARPG_FEATURES.md": "2d-arpg-features.html",
        "GUI_TOOLKIT_ARCHITECTURE.md": "gui-toolkit-architecture.html",
        "CLION.md": "clion.html",
        "README.md": "readme.html",
        "docs/README.md": "docs-readme.html",
    }
)

PROGRAMMING_GUIDE_SITE = "../../programming-guide/site"

TEMPLATE = """<!DOCTYPE html>
<html lang="en">
<head>
  <meta charset="utf-8">
  <meta name="viewport" content="width=device-width, initial-scale=1">
  <title>{title} · Afire Game Engine</title>
  <meta name="description" content="{description}">
  <link rel="preconnect" href="https://fonts.googleapis.com">
  <link rel="preconnect" href="https://fonts.gstatic.com" crossorigin>
  <link href="https://fonts.googleapis.com/css2?family=Inter:wght@400;500;600;700&family=JetBrains+Mono:wght@400;500&display=swap" rel="stylesheet">
  <link rel="stylesheet" href="../css/site.css">
  <link rel="stylesheet" href="../../programming-guide/site/assets/vendor/atom-one-dark.min.css">
  <script src="https://cdn.jsdelivr.net/npm/mermaid@10.9.8/dist/mermaid.min.js"></script>
  <script>mermaid.initialize({{ startOnLoad: true, theme: 'dark', securityLevel: 'loose' }});</script>
  <script src="../../programming-guide/site/assets/vendor/highlight.min.js"></script>
</head>
<body>
  <div class="site">
    <header class="topbar">
      <a href="../../index.html" class="brand">Afire Game Engine</a>
      <nav class="topbar-nav" aria-label="Primary">
        <a href="../../index.html#documentation">Documentation</a>
        <a href="{programming_guide}">Programming guide</a>
        <a href="https://github.com/hoihky/AfireGame" target="_blank" rel="noopener">GitHub</a>
      </nav>
    </header>

    <main class="doc-page">
      <article class="doc-body">
        {body}
      </article>
    </main>

    <footer class="site-footer doc-page-footer">
      <p>
        <a href="../../index.html">← Back to Afire home</a>
        · <a href="https://github.com/hoihky/AfireGame" target="_blank" rel="noopener">GitHub</a>
      </p>
    </footer>
  </div>
  <script>
    document.querySelectorAll('pre code').forEach((block) => {{
      if (block.classList.contains('language-mermaid')) return;
      if (typeof hljs !== 'undefined') hljs.highlightElement(block);
    }});
  </script>
</body>
</html>
"""


def rewrite_links(html: str) -> str:
    def replace_href(match: re.Match[str]) -> str:
        href = match.group(1)
        if href.startswith(("http://", "https://", "mailto:", "#")):
            return match.group(0)
        if "programming-guide/" in href and href.endswith(".md"):
            rel = href.removeprefix("docs/").removeprefix("programming-guide/")
            rel = rel.removesuffix(".md") + ".html"
            return f'href="{PROGRAMMING_GUIDE_SITE}/{rel}"'
        if href.endswith(".md"):
            base = Path(href).name
            if base in MD_LINK_MAP:
                return f'href="{MD_LINK_MAP[base]}"'
        return match.group(0)

    html = re.sub(r'href="([^"]+)"', replace_href, html)
    return html


def fix_mermaid(html: str) -> str:
    pattern = re.compile(
        r'<pre><code class="language-mermaid">(.*?)</code></pre>',
        re.DOTALL,
    )

    def to_mermaid_div(match: re.Match[str]) -> str:
        import html as html_module

        body = html_module.unescape(match.group(1)).strip()
        return f'<div class="mermaid-wrap"><div class="mermaid">{body}</div></div>'

    return pattern.sub(to_mermaid_div, html)


def convert_md_to_html(text: str) -> str:
    md = markdown.Markdown(
        extensions=[
            TableExtension(),
            FencedCodeExtension(),
            TocExtension(permalink=False, toc_depth=3),
        ]
    )
    html = md.convert(text)
    html = fix_mermaid(html)
    html = rewrite_links(html)
    return html


def build_page(src: Path, out_name: str, title: str) -> None:
    text = src.read_text(encoding="utf-8")
    body = convert_md_to_html(text)
    description = re.sub(r"\s+", " ", text.split("\n", 1)[0].lstrip("# ").strip())[:200]
    page = TEMPLATE.format(
        title=title,
        description=description,
        body=body,
        programming_guide=f"{PROGRAMMING_GUIDE_SITE}/index.html",
    )
    out_path = OUT_DIR / out_name
    out_path.write_text(page, encoding="utf-8")
    print(f"Wrote {out_path.relative_to(DOCS_ROOT)}")


def main() -> None:
    OUT_DIR.mkdir(parents=True, exist_ok=True)
    for src, out_name, title in PAGES:
        if not src.is_file():
            print(f"Skip missing: {src}", file=sys.stderr)
            continue
        build_page(src, out_name, title)
    print(f"Done — {len(PAGES)} pages in {OUT_DIR.relative_to(DOCS_ROOT)}/")

    ensure = DOCS_ROOT / "ensure-html-theme.py"
    if ensure.is_file():
        import subprocess

        subprocess.run([sys.executable, str(ensure)], check=True)


if __name__ == "__main__":
    main()
