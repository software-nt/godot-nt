"""Embed the Windows NT editor theme."""

import json
import re
from pathlib import Path


def make_theme_header(target, source, env):
    root = Path(str(source[0])).parent
    text = Path(str(source[0])).read_text(encoding="utf-8")
    sections = re.split(r"(?m)^\[", text)
    externals = {}
    resources = {}
    theme = ""
    for section in sections[1:]:
        title, _, body = section.partition("]\n")
        if title.startswith("ext_resource "):
            fields = dict(re.findall(r'(\w+)="([^"]*)"', title))
            externals[fields["id"]] = fields
        elif title.startswith("sub_resource "):
            fields = dict(re.findall(r'(\w+)="([^"]*)"', title))
            resources[fields["id"]] = (fields["type"], body)
        elif title == "resource":
            theme = body
    blobs = []
    textures = {}
    for key, fields in externals.items():
        if fields["type"] == "Texture2D":
            textures[key] = len(blobs)
            blobs.append(((root / fields["path"]).read_bytes(), 0, 0))
    for key, (kind, body) in resources.items():
        if kind == "ImageTexture":
            image_id = re.search(r'SubResource\("([^"]+)"\)', body)[1]
            image_kind, image_body = resources[image_id]
            assert image_kind == "Image" and '"format": "RGBA8"' in image_body
            raw = re.search(r"PackedByteArray\(([^)]*)\)", image_body)[1]
            data = bytes(int(x) for x in raw.split(",") if x.strip())
            width = int(re.search(r'"width": (\d+)', image_body)[1])
            height = int(re.search(r'"height": (\d+)', image_body)[1])
            assert len(data) == width * height * 4
            textures[key] = len(blobs)
            blobs.append((data, width, height))
    styles = []
    style_ids = {}
    for key, (kind, body) in resources.items():
        if kind not in ("StyleBoxTexture", "StyleBoxEmpty"):
            continue
        style_ids[key] = len(styles)
        fields = dict(re.findall(r"(?m)^(\w+) = (.*)$", body))
        texture = -1
        if kind == "StyleBoxTexture":
            texture = textures[re.search(r'\("([^"]+)"\)', fields["texture"])[1]]
        margins = [float(fields.get("texture_margin_" + side, 0)) for side in ("left", "top", "right", "bottom")]
        if texture >= 0:
            data, width, height = blobs[texture]
            if width == 0:
                width = int.from_bytes(data[16:20], "big")
                height = int.from_bytes(data[20:24], "big")
            if int(fields.get("axis_stretch_horizontal", 0)) and margins[0] + margins[2] >= width:
                raise ValueError(f"{key}: horizontal tiling margins leave no texture interior.")
            if int(fields.get("axis_stretch_vertical", 0)) and margins[1] + margins[3] >= height:
                raise ValueError(f"{key}: vertical tiling margins leave no texture interior.")
        styles.append(
            (
                margins,
                texture,
                int(fields.get("axis_stretch_horizontal", 0)),
                int(fields.get("axis_stretch_vertical", 0)),
            )
        )
    rows = []
    for line in theme.splitlines():
        if not line or line.startswith("default_font ="):
            continue
        path, value = line.split(" = ", 1)
        type_name, category, item_name = path.split("/")
        color = "Color()"
        number = 0
        if category == "colors":
            kind = "COLOR"
            color = value
        elif category == "constants":
            kind = "CONSTANT"
            number = int(value)
        elif category == "font_sizes":
            kind = "FONT_SIZE"
        elif category == "fonts":
            kind = "FONT"
        else:
            key = re.search(r'\("([^"]+)"\)', value)[1]
            kind = "ICON" if category == "icons" else "STYLE"
            number = textures[key] if category == "icons" else style_ids[key]
        rows.append((type_name, item_name, color, number, kind))
    lines = ["// Generated from the original Windows NT theme. Do not edit.", ""]
    for index, (data, width, height) in enumerate(blobs):
        lines.append(f"static const unsigned char WINDOWS_NT_ASSET_{index}[] = {{")
        for pos in range(0, len(data), 24):
            lines.append("\t" + ", ".join(str(x) for x in data[pos : pos + 24]) + ",")
        lines.append("};")
    lines.append("const WindowsNTEditorTheme::Asset WindowsNTEditorTheme::ASSETS[] = {")
    for index, (data, width, height) in enumerate(blobs):
        lines.append(f"\t{{ WINDOWS_NT_ASSET_{index}, {len(data)}, {width}, {height} }},")
    lines.append("};\nconst WindowsNTEditorTheme::Style WindowsNTEditorTheme::STYLES[] = {")
    for margins, texture, horizontal, vertical in styles:
        values = ", ".join(str(x) + "f" for x in margins)
        lines.append(f"\t{{ {{ {values} }}, {texture}, {horizontal}, {vertical} }},")
    lines.append("};\nconst WindowsNTEditorTheme::Item WindowsNTEditorTheme::ITEMS[] = {")
    for type_name, name, color, value, kind in rows:
        lines.append(f"\t{{ {json.dumps(type_name)}, {json.dumps(name)}, {color}, {value}, ITEM_{kind} }},")
    lines.append("};\nconst unsigned char WindowsNTEditorTheme::FONT_DATA[] = {")
    data = (root / "fonts/ms_sans_serif.ttf").read_bytes()
    for pos in range(0, len(data), 24):
        lines.append("\t" + ", ".join(str(x) for x in data[pos : pos + 24]) + ",")
    lines.append("};\n")
    Path(str(target[0])).write_text("\n".join(lines), encoding="utf-8", newline="\n")


if __name__ == "__main__":
    from platform_methods import subprocess_main

    subprocess_main(globals())
