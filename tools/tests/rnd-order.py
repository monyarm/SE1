#!/usr/bin/env python3
"""No gameplay expression draws two synchronized random numbers in an unspecified order.

C++ leaves the order of a call's arguments, and of an operator's operands,
unspecified; GCC evaluates them right to left on x86 and left to right on ARM, and
Clang left to right everywhere. `FLOAT3D(FRnd(), FRnd(), FRnd())` therefore puts
different numbers in x, y and z on different builds, and lockstep play and demos
desync. Ordered instead: the elements of a braced list (`FLOAT3D{FRnd(), FRnd(),
FRnd()}`), `&&`, `||`, `?:`, and separate statements.

    rnd-order.py <Sources dir>     prints file:line for each offending statement

A line can opt out with `// rnd-order: ok` (say why).
"""
import os, re, sys

DRAWS = {"FRnd", "IRnd", "FRndIn"}
DIRS = ["Entities", "Engine/Classes"]
EXTS = (".es", ".cpp", ".h")
SKIP_DIRS = {"variants"}
TOKEN = re.compile(r"""
    (?P<str>"(?:\\.|[^"\\])*"|'(?:\\.|[^'\\])*')
  | (?P<op>&&|\|\||[(){}\[\];,?:])
  | (?P<id>[A-Za-z_]\w*)
  | (?P<ws>\s+)
  | (?P<other>.)""", re.X | re.S)


def strip_comments(text):
    """Comments to spaces (keeping newlines, so lines still count), opt-out lines kept
    as a marker the tokenizer sees."""
    out, i, n = [], 0, len(text)
    while i < n:
        if text.startswith("//", i):
            j = text.find("\n", i)
            j = n if j < 0 else j
            out.append(" @OK " if "rnd-order: ok" in text[i:j] else " ")
            i = j
        elif text.startswith("/*", i):
            j = text.find("*/", i + 2)
            j = n if j < 0 else j + 2
            out.append(re.sub(r"[^\n]", " ", text[i:j]))
            i = j
        elif text[i] in "\"'":
            m = TOKEN.match(text, i)
            out.append(m.group(0))
            i = m.end()
        else:
            out.append(text[i])
            i += 1
    return "".join(out)


def strip_preprocessor(text):
    """Preprocessor lines (and their continuations) to spaces: a macro's body is
    checked where it is used."""
    out, cont = [], False
    for line in text.split("\n"):
        if cont or line.lstrip().startswith("#"):
            cont = line.rstrip().endswith("\\")
            out.append("")
        else:
            out.append(line)
    return "\n".join(out)


def tokens(text):
    line = 1
    for m in TOKEN.finditer(text):
        kind = m.lastgroup
        if kind != "ws":
            yield kind, m.group(0), line
        line += m.group(0).count("\n")


def parse(toks, i, close):
    """A group's items up to `close`: a token (kind, text, line) or a nested group
    ("group", opener, items)."""
    items = []
    while i < len(toks):
        kind, text, line = toks[i]
        if text == close:
            return items, i + 1
        if text in "({[":
            sub, i = parse(toks, i + 1, {"(": ")", "{": "}", "[": "]"}[text])
            items.append(("group", text, sub))
            continue
        items.append(toks[i])
        i += 1
    return items, i


def split(items, seps):
    parts, cur = [], []
    for it in items:
        if it[0] == "op" and it[1] in seps:
            parts.append(cur)
            cur = []
        else:
            cur.append(it)
    parts.append(cur)
    return parts


def statements(items):
    """`;`-separated statements, a block (`if (...) { }`) also ending one."""
    out, cur = [], []
    for it in items:
        if it[0] == "op" and it[1] == ";":
            out.append(cur)
            cur = []
            continue
        cur.append(it)
        if it[0] == "group" and it[1] == "{" and is_block(cur[-2] if len(cur) > 1 else None):
            out.append(cur)
            cur = []
    out.append(cur)
    return out


def has_draw(items):
    for k, it in enumerate(items):
        if it[0] == "id" and it[1] in DRAWS and k + 1 < len(items) and items[k + 1][0] == "group" and items[k + 1][1] == "(":
            return True
        if it[0] == "group" and has_draw(it[2]):
            return True
    return False


def first_line(items):
    for it in items:
        if it[0] == "group":
            l = first_line(it[2])
            if l:
                return l
        else:
            return it[2]
    return 0


def is_block(before):
    """Whether a `{` after this item opens a block rather than a braced list (which
    follows a type or `=`, `(`, `,`, `return`)."""
    if before is None:
        return True
    if before[0] == "group":
        return before[1] == "("  # `if (...) {`, `f() {`
    if before[0] == "op":
        return before[1] in {")", ":", "{", "}", ";"}
    return before[1] in {"else", "do", "try", "const", "override", "procedures", "functions"}


def check_expr(items, bad):
    """One expression (no sequence point inside at this level): its draw-bearing
    operands are unordered among themselves."""
    for seg in split(items, {"&&", "||", "?", ":"}):
        units, k = 0, 0
        while k < len(seg):
            it = seg[k]
            if it[0] == "id" and it[1] in DRAWS and k + 1 < len(seg) and seg[k + 1][0] == "group" and seg[k + 1][1] == "(":
                units += 1
                k += 2
                continue
            if it[0] == "group" and has_draw(it[2]):
                # a block (a function's or an if's body) is statements, not an operand
                if not (it[1] == "{" and is_block(seg[k - 1] if k else None)):
                    units += 1
                check_group(it, bad)
            k += 1
        if units >= 2:
            bad.add(first_line(seg))


def check_group(group, bad):
    _, opener, items = group
    elements = split(items, {","})
    if opener == "{":
        # a braced list evaluates its elements in order; a block's statements too
        for stmt in statements(items):
            for el in split(stmt, {","}):
                check_expr(el, bad)
        return
    # a call's arguments (and a parenthesized expression's operands) are unordered
    if sum(1 for el in elements if has_draw(el)) >= 2:
        bad.add(first_line(items))
    for el in elements:
        for stmt in split(el, {";"}):  # for (a; b; c)
            check_expr(stmt, bad)


def check_file(path):
    text = strip_preprocessor(strip_comments(open(path, encoding="latin-1").read()))
    toks = list(tokens(text))
    ok_lines = {line for kind, t, line in toks if t == "@OK" or (kind == "other" and t == "@")}
    toks = [t for t in toks if not (t[0] == "other" and t[1] == "@") and t[1] != "OK"]
    items, _ = parse(toks, 0, None)
    bad = set()
    for stmt in statements(items):
        check_expr(stmt, bad)
    return sorted(l for l in bad if l and l not in ok_lines)


def main():
    root = os.path.abspath(sys.argv[1])
    failed = 0
    for d in DIRS:
        for dirpath, dirnames, files in os.walk(os.path.join(root, d)):
            dirnames[:] = sorted(x for x in dirnames if x not in SKIP_DIRS)
            for f in sorted(files):
                if not f.endswith(EXTS):
                    continue
                path = os.path.join(dirpath, f)
                # ECC's generated C++ is checked through its .es
                if f.endswith((".cpp", ".h")) and os.path.exists(re.sub(r"(_tables)?\.(cpp|h)$", ".es", path)):
                    continue
                for line in check_file(path):
                    print("%s:%d: random draws in an unspecified order" % (os.path.relpath(path, root), line))
                    failed += 1
    sys.exit(1 if failed else 0)


if __name__ == "__main__":
    main()
