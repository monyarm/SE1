#!/usr/bin/env python3
"""One-off extraction of SetupCompModel_t()'s hardcoded if/else branches into
per-model TOML data files under games/Sam1/<GAME>/models/<category>/<Name>.toml.

This is not part of the build. It was used once to port CompModels.cpp to the
data-driven loader (Se1Config / Se1CompModel); keep it for reference, or delete
after review. Run with the pre-data-driven CompModels.cpp as input, e.g.:

    git show HEAD:Sources/Game/CompModels.cpp > /tmp/CompModels.cpp
    python3 tools/extract-compmodels.py /tmp/CompModels.cpp

Enum resolution: every ANIM/ATTACHMENT/PARTICLES_* identifier is looked up in the
per-model headers that the parsed source #includes (Sources/Models*/**.h), plus
the PARTICLES_* #defines in the source itself. Those headers carry plain
`#define NAME <int>` lines; the emitted TOMLs hold the resolved numbers.

Per-game placement: upstream TFE and TSE SetupCompModel_t branch sets are
byte-identical (verified: SamTFE/Sources/GameMP/CompModels.cpp == the TSE copy,
modulo the floor path / particle block), so each game's directory receives the
full model set. Only the computer-preview floor model differs per game, and that
already lives in games/Sam1/<GAME>/game.toml (floor_model).
"""
import argparse
import os
import re
import subprocess
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
GAMES = ROOT / "games" / "Sam1"

# --------------------------------------------------------------------------
# Enum resolution
# --------------------------------------------------------------------------

RE_DEFINE = re.compile(r"^\s*#\s*define\s+([A-Za-z_]\w*)\s+(\S+)\s*$", re.M)
RE_INCLUDE = re.compile(r'#include\s+"([^"]+\.h)"')


def parse_defines(text):
    """Map #define NAME <intliteral|n<<m> to int."""
    out = {}
    for m in RE_DEFINE.finditer(text):
        name, val = m.group(1), m.group(2)
        try:
            if "<<" in val:
                a, b = val.split("<<")
                a = re.sub(r"[uUlL()\s]", "", a)
                b = re.sub(r"[uUlL()\s]", "", b)
                out[name] = int(a or "0", 0) << int(b or "0", 0)
            else:
                out[name] = int(re.sub(r"[uUlL()\s]", "", val) or "0", 0)
        except ValueError:
            pass
    return out


def build_enums(src_text, src_path):
    """Resolve identifiers from the headers the source includes, plus its own
    #defines. Conflicts among the included headers abort (there are none)."""
    vals, where = {}, {}
    headers = [i for i in RE_INCLUDE.findall(src_text) if i.startswith("Models")]
    for inc in headers:
        p = Path("Sources") / inc
        if not p.exists():
            p = src_path.parent / inc
        if not p.exists():
            print("warn: missing include %s" % inc, file=sys.stderr)
            continue
        d = parse_defines(p.read_text(errors="replace"))
        for k, v in d.items():
            if k in vals and vals[k] != v:
                sys.exit("enum conflict for %s: %d vs %d" % (k, vals[k], v))
            vals[k] = v
            where[k] = inc
    for k, v in parse_defines(src_text).items():
        vals.setdefault(k, v)
    return vals


# --------------------------------------------------------------------------
# C++ literal / number helpers
# --------------------------------------------------------------------------


def strip_comments(s):
    s = re.sub(r"/\*.*?\*/", " ", s, flags=re.S)
    s = re.sub(r"//[^\n]*", " ", s)
    return s


def unescape(s):
    return s.replace("\\\\", "\\")


def eval_num(expr):
    """Evaluate a C float expression (strip the `f` suffix, allow +-*/().)."""
    e = re.sub(r"(?<=[0-9.])[fF]\b", "", expr).strip()
    if not re.fullmatch(r"[0-9eE+\-*/(). ]+", e):
        raise ValueError("unsupported float expr %r" % expr)
    return float(eval(e, {"__builtins__": {}}, {}))


def parse_floats(expr):
    """'0.0f,-1.0,-1.75' -> [0.0, -1.0, -1.75]."""
    return [eval_num(p) for p in expr.split(",")]


def eval_vec(expr):
    """'FLOAT3D(a,b,c)*2/3' or 'a,b,c' -> [float, float, float]."""
    m = re.match(r"FLOAT3D\s*\(([^)]*)\)\s*(.*)$", expr.strip())
    inner, trailing = (m.group(1), m.group(2).strip()) if m else (expr, "")
    return [eval_num("(" + c + ")" + trailing) for c in inner.split(",")]


def fmt(x):
    r = repr(float(x))
    return r


def toml_str(s):
    return "'" + s + "'"


# --------------------------------------------------------------------------
# Branch body statement matching
# --------------------------------------------------------------------------

CTF = r'CTFILENAME\s*\(\s*"((?:[^"\\]|\\.)*)"\s*\)'
RE_BRANCH = re.compile(
    r'(?:\}\s*)?(?:else\s+)?if\s*\(\s*strName\s*==\s*"([^"]*)"\s*\)\s*\{'
)

STMTS = [
    ("base_model", re.compile(r'^pmo->SetData_t\s*\(\s*' + CTF + r'\s*\)$')),
    ("base_anim", re.compile(r'^pmo->PlayAnim\s*\(\s*([A-Za-z_]\w*)\s*,\s*AOF_LOOPING\s*\)$')),
    ("tex", re.compile(r'^pmo->(mo_toTexture|mo_toBump|mo_toReflection|mo_toSpecular)\.SetData_t\s*\(\s*' + CTF + r'\s*\)$')),
    ("colblend", re.compile(r'^pmo->mo_colBlendColor\s*=\s*(0x[0-9A-Fa-f]+|\d+)$')),
    ("stretch", re.compile(r'^pmo->StretchModel\s*\(\s*FLOAT3D\s*\(([^)]*)\)\s*\)$')),
    ("stretch_rel", re.compile(r'^pmo->StretchModelRelative\s*\(\s*FLOAT3D\s*\(([^)]*)\)\s*\)$')),
    ("placement", re.compile(r'^_plModel\s*=\s*CPlacement3D\s*\(\s*(.+?)\s*,\s*ANGLE3D\s*\(([^)]*)\)\s*\)$')),
    ("rotation", re.compile(r'^_aRotation\s*=\s*ANGLE3D\s*\(([^)]*)\)$')),
    ("fov", re.compile(r'^_fFOV\s*=\s*([-\d.]+f?)$')),
    ("light", re.compile(r'^_vLightDir\s*=\s*FLOAT3D\s*\(([^)]*)\)$')),
    ("collight", re.compile(r'^_colLight\s*=\s*(C_\w+)$')),
    ("colamb", re.compile(r'^_colAmbient\s*=\s*(C_\w+)$')),
    ("particle", re.compile(r'^_iParticleType\s*=\s*([A-Za-z_]\w*)$')),
    ("hasfloor", re.compile(r'^_bHasFloor\s*=\s*(TRUE|FALSE)$')),
    ("floory", re.compile(r'^_fFloorY\s*=\s*([-\d.]+f?)$')),
    # AddAttachment_t(target, POS, "model", anim, "tex"[, "refl"[, "spec"]])
    ("attach", re.compile(
        r'^AddAttachment_t\s*\(\s*(\w+)\s*,\s*([A-Za-z_]\w*)\s*,\s*' + CTF +
        r'\s*,\s*(\d+)\s*,\s*' + CTF +
        r'(?:\s*,\s*' + CTF + r'(?:\s*,\s*' + CTF + r')?)?\s*\)$')),
    # CModelObject *pmoX = &pmo->GetAttachmentModel(POS)->amo_moModelObject
    ("var_cmo", re.compile(r'^(?:CModelObject\s*\*\s*)?(\w+)\s*=\s*&\s*(\w+)->GetAttachmentModel\s*\(\s*([A-Za-z_]\w*)\s*\)->amo_moModelObject$')),
    # CAttachmentModelObject *pmoX = pmo->GetAttachmentModel(POS)
    ("var_camo", re.compile(r'^CAttachmentModelObject\s*\*\s*(\w+)\s*=\s*(\w+)->GetAttachmentModel\s*\(\s*([A-Za-z_]\w*)\s*\)$')),
    # X->StretchModel(FLOAT3D(...))
    ("att_stretch", re.compile(r'^(\w+)->StretchModel\s*\(\s*FLOAT3D\s*\(([^)]*)\)\s*\)$')),
    # X->PlayAnim(ANIM, AOF_LOOPING)
    ("att_anim", re.compile(r'^(\w+)->PlayAnim\s*\(\s*([A-Za-z_]\w*)\s*,\s*AOF_LOOPING\s*\)$')),
    # X->amo_plRelative.pl_OrientationAngle(k) = v
    ("att_angle", re.compile(r'^(\w+)->amo_plRelative\.pl_OrientationAngle\s*\(\s*(\d+)\s*\)\s*=\s*([-\d.]+f?)$')),
    # CModelObject *pmoX;  (declaration only, no initializer)
    ("decl_only", re.compile(r'^CModelObject\s*\*\s*\w+$')),
]

COLORS = {
    "C_vdGRAY": 0x1F1F1F00, "C_dGRAY": 0x3F3F3F00, "C_GRAY": 0x7F7F7F00,
    "C_lGRAY": 0xBFBFBF00, "C_WHITE": 0xFFFFFF00, "C_BLACK": 0x00000000,
}

MAX_INT_SUFFIX = re.compile(r'[uUlL]+$')


def match_stmt(stmt):
    for tag, rx in STMTS:
        m = rx.match(stmt)
        if m:
            return tag, m
    return None, None


def find_child(vars_, root, parent, position):
    plist = root["attachments"] if parent == "pmo" else vars_[parent]["attachments"]
    for att in plist:
        if att["position"] == position:
            return att
    raise KeyError("attachment slot %r not found under %r" % (position, parent))


def parse_branch(chunk, enums):
    root = {
        "model": None, "texture": None, "bump": None, "reflection": None,
        "specular": None, "anim": None, "colblend": None, "stretch": None,
        "stretch_rel": False, "placement": None, "rotation": None, "fov": None,
        "light": None, "collight": None, "colamb": None, "particle": None,
        "hasfloor": None, "floory": None, "attachments": [],
    }
    vars_ = {}
    base_stretches = []
    for raw in chunk.split(";"):
        stmt = re.sub(r"\s+", " ", raw).strip()
        if not stmt:
            continue
        tag, m = match_stmt(stmt)
        if tag is None:
            sys.exit("unhandled statement: %r" % stmt)
        assert m is not None
        try:
            if tag == "base_model":
                root["model"] = unescape(m.group(1))
            elif tag == "base_anim":
                root["anim"] = enums[m.group(1)]
            elif tag == "tex":
                root[m.group(1).replace("mo_to", "").lower()] = unescape(m.group(2))
            elif tag == "colblend":
                root["colblend"] = int(m.group(1), 0)
            elif tag in ("stretch", "stretch_rel"):
                base_stretches.append((tag, parse_floats(m.group(1))))
            elif tag == "placement":
                root["placement"] = (eval_vec(m.group(1)), parse_floats(m.group(2)))
            elif tag == "rotation":
                root["rotation"] = parse_floats(m.group(1))
            elif tag == "fov":
                root["fov"] = float(m.group(1).rstrip("fF"))
            elif tag == "light":
                root["light"] = parse_floats(m.group(1))
            elif tag == "collight":
                root["collight"] = COLORS[m.group(1)]
            elif tag == "colamb":
                root["colamb"] = COLORS[m.group(1)]
            elif tag == "particle":
                root["particle"] = enums[m.group(1)]
            elif tag == "hasfloor":
                root["hasfloor"] = (m.group(1) == "TRUE")
            elif tag == "floory":
                root["floory"] = float(m.group(1).rstrip("fF"))
            elif tag == "attach":
                target, pos = m.group(1), enums[m.group(2)]
                att = {
                    "position": pos, "anim": int(m.group(4)), "model": unescape(m.group(3)),
                    "texture": unescape(m.group(5)),
                    "reflection": unescape(m.group(6)) if m.group(6) else "",
                    "specular": unescape(m.group(7)) if m.group(7) else "",
                    "hasAngle": False, "angle": [0.0, 0.0, 0.0],
                    "hasStretch": False, "stretch": [1.0, 1.0, 1.0],
                    "attachments": [],
                }
                plist = root["attachments"] if target == "pmo" else vars_[target]["attachments"]
                plist.append(att)
            elif tag in ("var_cmo", "var_camo"):
                varname, parent, pos = m.group(1), m.group(2), enums[m.group(3)]
                vars_[varname] = find_child(vars_, root, parent, pos)
            elif tag == "att_stretch":
                node = root if m.group(1) == "pmo" else vars_[m.group(1)]
                node["hasStretch"] = True
                node["stretch"] = parse_floats(m.group(2))
            elif tag == "att_anim":
                vars_[m.group(1)]["anim"] = enums[m.group(2)]
            elif tag == "att_angle":
                node = vars_[m.group(1)]
                node["hasAngle"] = True
                node["angle"][int(m.group(2))] = float(m.group(3).rstrip("fF"))
            elif tag == "decl_only":
                pass
        except KeyError as e:
            sys.exit("in branch: %s (%r)" % (e, stmt))

    # Base stretch: fold the (at most two) base ops into one. The only model
    # with two is Exotech Larva: StretchModel(1,1,1) before the attachments and
    # StretchModelRelative(2.5) after — the identity one is a no-op, so keep the
    # final op and carry its relative flag.
    if base_stretches:
        last = base_stretches[-1]
        if len(base_stretches) > 1 and any(v != [1.0, 1.0, 1.0] for _, v in base_stretches[:-1]):
            sys.exit("base stretch before a later one is not identity")
        root["stretch"] = last[1]
        root["stretch_rel"] = (last[0] == "stretch_rel")
    return root


# --------------------------------------------------------------------------
# Emit
# --------------------------------------------------------------------------


def category(path):
    parts = [p for p in path.replace("/", "\\").split("\\") if p]
    for i, p in enumerate(parts):
        if p.lower() in ("models", "modelsmp") and i + 1 < len(parts):
            return parts[i + 1].lower()
    return "misc"


def emit_toml(root):
    L = []
    L.append("# Computer-console preview model (SetupCompModel_t data).")
    L.append("# Generated by tools/extract-compmodels.py from the compiled-in if/else —")
    L.append("# indices are the numeric model-format enum values from the model headers.")
    L.append("")
    L.append("model = " + toml_str(root["model"]))
    if root["texture"]:
        L.append("texture = " + toml_str(root["texture"]))
    if root["bump"]:
        L.append("bump = " + toml_str(root["bump"]))
    if root["reflection"]:
        L.append("reflection = " + toml_str(root["reflection"]))
    if root["specular"]:
        L.append("specular = " + toml_str(root["specular"]))
    if root["anim"] is not None:
        L.append("anim = %d" % root["anim"])
    if root["colblend"] is not None:
        L.append("col_blend = 0x%08X" % root["colblend"])
    if root["placement"] is not None:
        pos, ang = root["placement"]
        L.append("placement = { pos = [%s], angle = [%s] }" % (
            ", ".join(fmt(v) for v in pos), ", ".join(fmt(v) for v in ang)))
    if root["rotation"] is not None:
        L.append("rotation = [%s]" % ", ".join(fmt(v) for v in root["rotation"]))
    if root["fov"] is not None:
        L.append("fov = %s" % fmt(root["fov"]))
    if root["light"] is not None:
        L.append("light_dir = [%s]" % ", ".join(fmt(v) for v in root["light"]))
    if root["collight"] is not None:
        L.append("col_light = 0x%08X" % root["collight"])
    if root["colamb"] is not None:
        L.append("col_ambient = 0x%08X" % root["colamb"])
    if root["particle"] is not None:
        L.append("particle_type = %d" % root["particle"])
    if root["hasfloor"] is not None:
        L.append("has_floor = %s" % ("true" if root["hasfloor"] else "false"))
    if root["floory"] is not None:
        L.append("floor_y = %s" % fmt(root["floory"]))
    if root["stretch"] is not None:
        if root["stretch_rel"]:
            L.append("stretch_relative = true")
        L.append("stretch = [%s]" % ", ".join(fmt(v) for v in root["stretch"]))

    def emit_atts(atts, indent):
        pad = "  " * indent
        for a in atts:
            L.append("")
            L.append(pad + "[[%sattachments]]" % ("" if indent == 0 else "attachments."))
            L.append(pad + "  position = %d" % a["position"])
            L.append(pad + "  model    = " + toml_str(a["model"]))
            L.append(pad + "  anim     = %d" % a["anim"])
            L.append(pad + "  texture  = " + toml_str(a["texture"]))
            if a["reflection"]:
                L.append(pad + "  reflection = " + toml_str(a["reflection"]))
            if a["specular"]:
                L.append(pad + "  specular = " + toml_str(a["specular"]))
            if a["hasAngle"]:
                L.append(pad + "  angle    = [%s]" % ", ".join(fmt(v) for v in a["angle"]))
            if a["hasStretch"]:
                L.append(pad + "  stretch  = [%s]" % ", ".join(fmt(v) for v in a["stretch"]))
            emit_atts(a["attachments"], indent + 1)

    emit_atts(root["attachments"], 0)
    return "\n".join(L) + "\n"


# --------------------------------------------------------------------------
# Main
# --------------------------------------------------------------------------


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("source", help="pre-data-driven CompModels.cpp (full if/else)")
    ap.add_argument("--dry-run", action="store_true")
    args = ap.parse_args()

    src_path = Path(args.source)
    text = src_path.read_text()
    enums = build_enums(text, src_path)
    enums.setdefault("PARTICLES_NONE", 0)

    # Isolate the function body: from the first branch to the final else.
    fn = text.index("extern void SetupCompModel_t")
    fn_end = text.index("void RenderMessageModel", fn)
    body = strip_comments(text[fn:fn_end])

    matches = list(RE_BRANCH.finditer(body))
    if not matches:
        sys.exit("no branches found")
    models = []
    for i, m in enumerate(matches):
        name = m.group(1)
        chunk = body[m.end():body.index("}", m.end())]
        root = parse_branch(chunk, enums)
        models.append((name, root))

    # Clear prior game model trees, then write fresh.
    written = 0
    for game in ("TFE", "TSE"):
        base = GAMES / game / "models"
        if base.exists():
            for p in sorted(base.rglob("*.toml")):
                if not args.dry_run:
                    p.unlink()
            # prune now-empty dirs
            for d in sorted(base.rglob("*"), reverse=True):
                if d.is_dir() and not any(d.iterdir()):
                    d.rmdir()
        for name, root in models:
            cat = category(root["model"])
            out = base / cat / (name + ".toml")
            data = emit_toml(root)
            if args.dry_run:
                print("would write", out)
            else:
                out.parent.mkdir(parents=True, exist_ok=True)
                out.write_text(data)
            written += 1
    print("extracted %d models x 2 games (%d files)" % (len(models), written))
    for name, root in models:
        print("  %-18s -> %s/%s.toml" % (name, category(root["model"]), name))


if __name__ == "__main__":
    main()
