#!/usr/bin/env python3
"""The renderer's shaders for Vulkan: port/render/shaders/*.vert and *.frag, compiled, as numbers in port/render/shaders_spirv.h. Needed again only when one of them changes.

shaders.py           writes the header (needs glslangValidator; with spirv-val the result is checked, too)
shaders.py -         prints it instead, for a compiler on another machine
shaders.py metal     writes shaders_night_metal.h: the night's shaders are written once, in GLSL, and turned into Metal's language here; needs no compiler
shaders.py --check   says whether the headers belong to the shaders as they are now; needs no compiler"""
import hashlib
import re
import shutil
import struct
import subprocess
import sys
import tempfile
from pathlib import Path

HERE = Path(__file__).resolve().parent
HEADER = HERE / "shaders_spirv.h"
NIGHT_HEADER = HERE / "shaders_night_metal.h"
NIGHT = ["night_bake.frag", "night_fields.frag", "night_scene.frag", "night_dot.vert", "night_dot.frag", "night_bloom.frag", "night_show.frag"]
NAMES = ["draw.vert", "draw.frag", "draw_each.frag", "show.vert", "show.frag"] + NIGHT


MADE = {"draw_each.frag": ("draw.frag", "-DPART=sample")}      # the same text, compiled in another way


def mark(names=NAMES) -> str:
    h = hashlib.sha256()
    for n in names:
        h.update(n.encode() + b"\0" + (HERE / "shaders" / MADE.get(n, (n,))[0]).read_bytes() + b"".join(x.encode() for x in MADE.get(n, (n,))[1:]) + b"\0")
    return h.hexdigest()[:16]


def compiled(name: str) -> tuple:
    with tempfile.TemporaryDirectory() as d:
        out = Path(d) / "out.spv"
        p = subprocess.run(["glslangValidator", "-V", "--target-env", "vulkan1.0", "-g0", *MADE.get(name, (name,))[1:], "-o", str(out), str(HERE / "shaders" / MADE.get(name, (name,))[0])], capture_output=True, text=True)
        if p.returncode:
            sys.exit(p.stdout + p.stderr)
        if shutil.which("spirv-val"):
            p = subprocess.run(["spirv-val", "--target-env", "vulkan1.0", str(out)], capture_output=True, text=True)
            if p.returncode:
                sys.exit(f"{name}: {p.stdout}{p.stderr}")
        b = out.read_bytes()
    return struct.unpack(f"<{len(b) // 4}I", b)


def metal(name: str) -> str:
    """The same shader for Metal. Its functions become members of a structure, so that they see textures and numbers as they do in GLSL."""
    text = (HERE / "shaders" / name).read_text()
    vertex, entry = name.endswith(".vert"), re.sub(r"[._](\w)", lambda m: m[1].upper(), name.rsplit(".", 1)[0]) + ("Vertex" if name.endswith(".vert") else "Fragment")
    text = re.sub(r"^//.*\n", "", text).replace("#version 450\n", "")
    block = re.search(r"layout\([^)]*\) uniform (\w+) \{(.*?)\} (\w+);\n", text, re.S)
    samplers = re.findall(r"layout\(set = 2, binding = (\d+)\) uniform sampler2D (\w+);", text)
    ins = re.findall(r"layout\(location = (\d+)\) in (\w+) (\w+);", text)
    outs = re.findall(r"layout\(location = (\d+)\) out (\w+) (\w+);", text)
    body = text.replace(block[0], "")
    body = re.sub(r"^layout\(.*\n", "", body, flags=re.M).replace("void main()", "void run()").strip()
    types = ["vec2", "vec3", "vec4", "uvec2"]
    plain = [f"#define {t} {t.replace('uvec', 'uint').replace('vec', 'float')}" for t in types]
    used = [x for x in ins if re.search(rf"\b{x[2]}\b", body)]
    o = ["#include <metal_stdlib>", "using namespace metal;", *plain, f"struct {block[1]} {{{block[2]}}};"]
    struct = [f"constant {block[1]} &{block[3]};"] + [f"texture2d<float> {s}; sampler {s}S;" for _, s in samplers]
    values = [block[3]] + [f"{s}, {s}S" for _, s in samplers]
    takes = [f"constant {block[1]} &{block[3]} [[buffer(0)]]"] + [f"texture2d<float> {s} [[texture({k})]], sampler {s}S [[sampler({k})]]" for k, s in samplers]
    if vertex:
        o.append("struct Out { float4 position [[position]]; " + " ".join(f"{t} {n};" for _, t, n in outs) + " };")
        struct += ["uint vertexNumber;", "float4 position;"] + [f"{t} {n};" for _, t, n in outs]
        values += ["vertexNumber"]
        takes = ["uint vertexNumber [[vertex_id]]"] + takes
    else:
        o.append("struct In { float4 position [[position]]; " + " ".join(f"{t} {n};" for _, t, n in used) + " };")
        o.append("struct Out { " + " ".join(f"{t} {n} [[color({k})]];" for k, t, n in outs) + " };")
        struct += ["float4 position;"] + [f"{t} {n};" for _, t, n in used + outs]
        values += ["in.position"] + [f"in.{n}" for _, _, n in used]
        takes = ["In in [[stage_in]]"] + takes
    o += ["#define texture(t, at) t.sample(t##S, at)", "#define gl_VertexIndex int(vertexNumber)", "#define gl_Position position", "#define gl_FragCoord position"]
    o += ["struct Shader {", *struct, body, "};", "#undef texture"]
    o.append(f"{'vertex' if vertex else 'fragment'} Out {entry}({', '.join(takes)})\n{{\n    Shader s = {{{', '.join(values)}}};\n    s.run();")
    o.append(f"    return {{{', '.join((['s.position'] if vertex else []) + ['s.' + n for _, _, n in outs])}}};\n}}")
    return "\n".join(o) + "\n"


def night() -> str:
    text = ["// The night's shaders for Metal, made by shaders.py from shaders/night_*: not to be changed by hand.", f"// From the text {mark(NIGHT)}", "#pragma once"]
    for n in NIGHT:
        text.append(f"static const char *const {n.replace('.', '_').upper()}_METAL = R\"(\n{metal(n)})\";")
    return "\n".join(text) + "\n"


def header() -> str:
    text = ["// The renderer's shaders for Vulkan (SPIR-V), made by shaders.py from shaders/*.vert and *.frag: not to be changed by hand.", f"// From the text {mark()}", "#pragma once", "#include <cstdint>"]
    for n in NAMES:
        words = compiled(n)
        text.append(f"static const uint32_t {n.replace('.', '_').upper()}_SPIRV[] = {{")
        text += ["    " + " ".join(f"0x{w:x}," for w in words[i:i + 16]) for i in range(0, len(words), 16)]
        text.append("};")
    return "\n".join(text) + "\n"


if __name__ == "__main__":
    if sys.argv[1:] == ["--check"]:
        if not HEADER.exists() or f"// From the text {mark()}\n" not in HEADER.read_text():
            sys.exit("shaders_spirv.h is older than the shaders: run port/render/shaders.py")
        if not NIGHT_HEADER.exists() or NIGHT_HEADER.read_text() != night():
            sys.exit("shaders_night_metal.h is older than the shaders: run port/render/shaders.py metal")
        print("the headers belong to the shaders")
    elif sys.argv[1:] == ["metal"]:
        NIGHT_HEADER.write_text(night())
    elif sys.argv[1:] == ["-"]:
        sys.stdout.write(header())
    else:
        HEADER.write_text(header())
