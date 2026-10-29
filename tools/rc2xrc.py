#!/usr/bin/env python3
"""Convert the dialogs and menus of an MFC .rc file to wxWidgets XRC.

    tools/rc2xrc.py <file.rc> <out.xrc> [--images <dir> <prefix>] [IDD_A IDR_B ...]

A one-shot step of the editors' port: the XRC it writes is committed as source and
refined by hand from then on (the .rc goes away). With names, only those resources
are converted.

- Dialogs keep the absolute layout of the template, in dialog units ("x,yd"), so
  they look as they did; the template's size is the client size (EdLoadDialog sets
  it). A template with WS_CHILD (a property page, a dialog bar) becomes a wxPanel.
- Controls map to the wx control of the same kind; group boxes come first, so they
  lie behind the controls they frame. Owner-drawn buttons and black
  frames (the old code's custom controls and GL previews) become XRC "unknown"
  placeholders, which the code fills with wxXmlResource::AttachUnknownControl.
- IDs become names (IDC_FOO stays "IDC_FOO", for XRCID/XRCCTRL); IDOK, IDCANCEL
  and the like become the stock wx IDs; IDC_STATIC and -1 get no name.
- Menus become wxMenuBar objects named by their ID (an item right on the bar gets a
  menu of its own); the string table's prompts
  become the items' help strings.
- Toolbars become wxAuiToolBar objects named <IDR>_TOOLBAR; with --images, each button of the strip
  bitmap is cut into <dir>/<IDR>_<n>.png (ImageMagick's `magick`, the MFC button
  face gray made transparent) and referenced as <prefix><IDR>_<n>.png. The string
  table gives the tooltips.
- Accelerator tables become se1Accelerators objects named <IDR>_ACCEL,
  <accel key="Ctrl+N">ID</accel>, which EditorKit reads (EdLoadAccelerators).
"""
import os
import subprocess
import re
import sys
from xml.sax.saxutils import escape

STOCK = {
    "IDOK": "wxID_OK", "IDCANCEL": "wxID_CANCEL", "IDYES": "wxID_YES",
    "IDNO": "wxID_NO", "IDHELP": "wxID_HELP", "IDABORT": "wxID_ABORT",
    "IDRETRY": "wxID_RETRY", "IDIGNORE": "wxID_IGNORE", "IDCLOSE": "wxID_CLOSE",
    "ID_APP_EXIT": "wxID_EXIT", "ID_APP_ABOUT": "wxID_ABOUT",
    "ID_FILE_NEW": "wxID_NEW", "ID_FILE_OPEN": "wxID_OPEN",
    "ID_FILE_SAVE": "wxID_SAVE", "ID_FILE_SAVE_AS": "wxID_SAVEAS",
    "ID_FILE_CLOSE": "wxID_CLOSE", "ID_EDIT_UNDO": "wxID_UNDO",
    "ID_EDIT_REDO": "wxID_REDO", "ID_EDIT_CUT": "wxID_CUT",
    "ID_EDIT_COPY": "wxID_COPY", "ID_EDIT_PASTE": "wxID_PASTE",
}

CONTROL_KEYWORDS = (
    "LTEXT", "RTEXT", "CTEXT", "EDITTEXT", "PUSHBUTTON", "DEFPUSHBUTTON",
    "GROUPBOX", "COMBOBOX", "LISTBOX", "SCROLLBAR", "ICON", "CONTROL",
    "CHECKBOX", "AUTOCHECKBOX", "RADIOBUTTON", "AUTORADIOBUTTON", "STATE3",
    "AUTO3STATE",
)


def read_rc(path):
    data = open(path, "rb").read()
    if data[:2] in (b"\xff\xfe", b"\xfe\xff"):
        text = data.decode("utf-16")
    else:
        text = data.decode("latin-1")
    text = text.replace("\r", "")
    # drop comments (not inside strings: .rc strings never hold //)
    text = re.sub(r"//[^\n]*", "", text)
    return text


def split_args(s):
    """Split a statement's arguments at top-level commas, keeping strings whole."""
    out, cur, q = [], "", False
    i = 0
    while i < len(s):
        c = s[i]
        if c == '"':
            if q and i + 1 < len(s) and s[i + 1] == '"':
                cur += '""'
                i += 2
                continue
            q = not q
        if c == "," and not q:
            out.append(cur.strip())
            cur = ""
        else:
            cur += c
        i += 1
    if cur.strip():
        out.append(cur.strip())
    return out


def unquote(s):
    s = s.strip()
    if s.startswith('"') and s.endswith('"'):
        s = s[1:-1].replace('""', '"')
    return s.replace("\\t", "\t").replace("\\n", "\n").replace("\\\\", "\\")


def label(s):
    """An .rc label as XRC text: '_' is XRC's mnemonic marker, so a literal one
    doubles; '&' stays the mnemonic."""
    return escape(s.replace("_", "__"))


def styles(s):
    """The style flags of an expression like 'A | B | NOT C', as (set, set-not)."""
    on, off = set(), set()
    toks = [t.strip() for t in s.split("|")]
    for t in toks:
        if t.startswith("NOT "):
            off.add(t[4:].strip())
        elif t:
            on.add(t)
    return on, off


def name_attr(ident):
    ident = ident.strip()
    if ident in ("IDC_STATIC", "-1", "") or re.fullmatch(r"-?\d+", ident):
        return ""
    return ' name="%s"' % STOCK.get(ident, ident)


def geom(x, y, w=None, h=None):
    g = "<pos>%s,%sd</pos>" % (x.strip(), y.strip())
    if w is not None:
        g += "<size>%s,%sd</size>" % (w.strip(), (h or "-1").strip())
    return g


def common(on, off, ex=""):
    x = ""
    if "WS_DISABLED" in on:
        x += "<enabled>0</enabled>"
    if "WS_VISIBLE" in off:
        x += "<hidden>1</hidden>"
    return x


def wx_style(flags):
    flags = [f for f in flags if f]
    return "<style>%s</style>" % "|".join(flags) if flags else ""


def control(kw, args):
    """One dialog control as an XRC <object>, or None."""
    if kw in ("LTEXT", "RTEXT", "CTEXT"):
        text, ident, x, y, w, h = (args + [""] * 7)[:6]
        on, off = styles(args[6] if len(args) > 6 else "")
        align = {"LTEXT": "", "RTEXT": "wxALIGN_RIGHT", "CTEXT": "wxALIGN_CENTRE_HORIZONTAL"}[kw]
        st = [align, "wxST_NO_AUTORESIZE"]
        if "SS_LEFTNOWORDWRAP" in on or "SS_ENDELLIPSIS" in on:
            st.append("wxST_ELLIPSIZE_END")
        return ('<object class="wxStaticText"%s><label>%s</label>%s%s%s</object>'
                % (name_attr(ident), label(unquote(text)), geom(x, y, w, h), wx_style(st), common(on, off)))
    if kw == "EDITTEXT":
        ident, x, y, w, h = (args + [""] * 6)[:5]
        on, off = styles(args[5] if len(args) > 5 else "")
        st = []
        if "ES_MULTILINE" in on:
            st.append("wxTE_MULTILINE")
        if "ES_READONLY" in on:
            st.append("wxTE_READONLY")
        if "ES_PASSWORD" in on:
            st.append("wxTE_PASSWORD")
        if "ES_RIGHT" in on:
            st.append("wxTE_RIGHT")
        if "ES_CENTER" in on:
            st.append("wxTE_CENTRE")
        if "ES_WANTRETURN" in on or "ES_MULTILINE" not in on:
            st.append("wxTE_PROCESS_ENTER")
        return ('<object class="wxTextCtrl"%s>%s%s%s</object>'
                % (name_attr(ident), geom(x, y, w, h), wx_style(st), common(on, off)))
    if kw in ("PUSHBUTTON", "DEFPUSHBUTTON"):
        text, ident, x, y, w, h = (args + [""] * 7)[:6]
        on, off = styles(args[6] if len(args) > 6 else "")
        if "BS_OWNERDRAW" in on:
            return unknown(ident, x, y, w, h, on, off)
        d = "<default>1</default>" if kw == "DEFPUSHBUTTON" or "BS_DEFPUSHBUTTON" in on else ""
        return ('<object class="wxButton"%s><label>%s</label>%s%s%s</object>'
                % (name_attr(ident), label(unquote(text)), geom(x, y, w, h), d, common(on, off)))
    if kw == "GROUPBOX":
        text, ident, x, y, w, h = (args + [""] * 7)[:6]
        on, off = styles(args[6] if len(args) > 6 else "")
        return ('<object class="wxStaticBox"%s><label>%s</label>%s%s</object>'
                % (name_attr(ident), label(unquote(text)), geom(x, y, w, h), common(on, off)))
    if kw == "COMBOBOX":
        ident, x, y, w, h = (args + [""] * 6)[:5]
        on, off = styles(args[5] if len(args) > 5 else "")
        st = ["wxCB_SORT"] if "CBS_SORT" in on else []
        # the template's height includes the drop-down list
        if "CBS_DROPDOWNLIST" in on:
            return ('<object class="wxChoice"%s>%s%s%s</object>'
                    % (name_attr(ident), geom(x, y, w, "-1"), wx_style(st), common(on, off)))
        return ('<object class="wxComboBox"%s>%s%s%s</object>'
                % (name_attr(ident), geom(x, y, w, "-1"), wx_style(st), common(on, off)))
    if kw == "LISTBOX":
        ident, x, y, w, h = (args + [""] * 6)[:5]
        on, off = styles(args[5] if len(args) > 5 else "")
        st = []
        if "LBS_EXTENDEDSEL" in on:
            st.append("wxLB_EXTENDED")
        elif "LBS_MULTIPLESEL" in on:
            st.append("wxLB_MULTIPLE")
        if "LBS_SORT" in on or "LBS_STANDARD" in on:
            st.append("wxLB_SORT")
        if "LBS_OWNERDRAWFIXED" in on or "LBS_OWNERDRAWVARIABLE" in on:
            return unknown(ident, x, y, w, h, on, off)
        return ('<object class="wxListBox"%s>%s%s%s</object>'
                % (name_attr(ident), geom(x, y, w, h), wx_style(st), common(on, off)))
    if kw == "SCROLLBAR":
        ident, x, y, w, h = (args + [""] * 6)[:5]
        on, off = styles(args[5] if len(args) > 5 else "")
        st = ["wxSB_VERTICAL" if "SBS_VERT" in on else "wxSB_HORIZONTAL"]
        return ('<object class="wxScrollBar"%s>%s%s%s</object>'
                % (name_attr(ident), geom(x, y, w, h), wx_style(st), common(on, off)))
    if kw == "ICON":
        icon, ident, x, y = (args + [""] * 5)[:4]
        return ('<object class="wxStaticBitmap"%s>%s<bitmap stock_id="wxART_INFORMATION"/></object>'
                % (name_attr(ident), geom(x, y)))
    if kw in ("CHECKBOX", "AUTOCHECKBOX", "STATE3", "AUTO3STATE", "RADIOBUTTON", "AUTORADIOBUTTON"):
        text, ident, x, y, w, h = (args + [""] * 7)[:6]
        on, off = styles(args[6] if len(args) > 6 else "")
        return button_kind(kw, text, ident, x, y, w, h, on, off)
    if kw == "CONTROL":
        text, ident, cls, style, x, y, w, h = (args + [""] * 9)[:8]
        cls = unquote(cls).lower()
        on, off = styles(style)
        if cls == "button":
            for k in ("BS_AUTOCHECKBOX", "BS_CHECKBOX", "BS_AUTO3STATE", "BS_3STATE",
                      "BS_AUTORADIOBUTTON", "BS_RADIOBUTTON"):
                if k in on:
                    return button_kind(k[3:], text, ident, x, y, w, h, on, off)
            if "BS_GROUPBOX" in on:
                return control("GROUPBOX", [text, ident, x, y, w, h, style])
            kw2 = "DEFPUSHBUTTON" if "BS_DEFPUSHBUTTON" in on else "PUSHBUTTON"
            return control(kw2, [text, ident, x, y, w, h, style])
        if cls == "static":
            if "SS_BITMAP" in on or "SS_ICON" in on:
                return ('<object class="wxStaticBitmap"%s>%s<bitmap stock_id="wxART_MISSING_IMAGE"/></object>'
                        % (name_attr(ident), geom(x, y, w, h)))
            if any(s in on for s in ("SS_BLACKFRAME", "SS_GRAYFRAME", "SS_WHITEFRAME",
                                     "SS_BLACKRECT", "SS_GRAYRECT", "SS_WHITERECT",
                                     "SS_OWNERDRAW", "SS_ETCHEDFRAME")):
                return unknown(ident, x, y, w, h, on, off)
            kw2 = "CTEXT" if "SS_CENTER" in on else "RTEXT" if "SS_RIGHT" in on else "LTEXT"
            return control(kw2, [text, ident, x, y, w, h, style])
        if cls == "edit":
            return control("EDITTEXT", [ident, x, y, w, h, style])
        if cls == "combobox":
            return control("COMBOBOX", [ident, x, y, w, h, style])
        if cls == "listbox":
            return control("LISTBOX", [ident, x, y, w, h, style])
        if cls == "scrollbar":
            return control("SCROLLBAR", [ident, x, y, w, h, style])
        if cls == "msctls_trackbar32":
            st = ["wxSL_VERTICAL" if "TBS_VERT" in on else "wxSL_HORIZONTAL"]
            if "TBS_AUTOTICKS" in on:
                st.append("wxSL_AUTOTICKS")
            return ('<object class="wxSlider"%s>%s%s<min>0</min><max>100</max>%s</object>'
                    % (name_attr(ident), geom(x, y, w, h), wx_style(st), common(on, off)))
        if cls == "msctls_updown32":
            st = ["wxSP_VERTICAL" if "UDS_HORZ" not in on else "wxSP_HORIZONTAL", "wxSP_ARROW_KEYS"]
            return ('<object class="wxSpinButton"%s>%s%s%s</object>'
                    % (name_attr(ident), geom(x, y, w, h), wx_style(st), common(on, off)))
        if cls == "msctls_progress32":
            return ('<object class="wxGauge"%s>%s<range>100</range>%s</object>'
                    % (name_attr(ident), geom(x, y, w, h), common(on, off)))
        if cls == "systreeview32":
            st = []
            if "TVS_HASBUTTONS" in on:
                st.append("wxTR_HAS_BUTTONS")
            if "TVS_LINESATROOT" in on:
                st.append("wxTR_LINES_AT_ROOT")
            if "TVS_HASLINES" not in on:
                st.append("wxTR_NO_LINES")
            if "TVS_EDITLABELS" in on:
                st.append("wxTR_EDIT_LABELS")
            st.append("wxTR_HIDE_ROOT")
            return ('<object class="wxTreeCtrl"%s>%s%s%s</object>'
                    % (name_attr(ident), geom(x, y, w, h), wx_style(st), common(on, off)))
        if cls == "syslistview32":
            st = ["wxLC_REPORT" if "LVS_REPORT" in on else "wxLC_ICON" if "LVS_ICON" in on else "wxLC_LIST"]
            if "LVS_SINGLESEL" in on:
                st.append("wxLC_SINGLE_SEL")
            if "LVS_NOCOLUMNHEADER" in on:
                st.append("wxLC_NO_HEADER")
            if "LVS_EDITLABELS" in on:
                st.append("wxLC_EDIT_LABELS")
            return ('<object class="wxListCtrl"%s>%s%s%s</object>'
                    % (name_attr(ident), geom(x, y, w, h), wx_style(st), common(on, off)))
        if cls == "systabcontrol32":
            return ('<object class="wxNotebook"%s>%s%s</object>'
                    % (name_attr(ident), geom(x, y, w, h), common(on, off)))
        # anything else: a placeholder the code fills in
        return unknown(ident, x, y, w, h, on, off)
    return None


def button_kind(kind, text, ident, x, y, w, h, on, off):
    if "RADIO" in kind:
        g = "<style>wxRB_GROUP</style>" if "WS_GROUP" in on else ""
        return ('<object class="wxRadioButton"%s><label>%s</label>%s%s%s</object>'
                % (name_attr(ident), label(unquote(text)), geom(x, y, w, h), g, common(on, off)))
    st = "<style>wxCHK_3STATE|wxCHK_ALLOW_3RD_STATE_FOR_USER</style>" if "3STATE" in kind else ""
    if "BS_LEFTTEXT" in on or "BS_RIGHTBUTTON" in on:
        st = st.replace("</style>", "|wxALIGN_RIGHT</style>") if st else "<style>wxALIGN_RIGHT</style>"
    return ('<object class="wxCheckBox"%s><label>%s</label>%s%s%s</object>'
            % (name_attr(ident), label(unquote(text)), geom(x, y, w, h), st, common(on, off)))


def unknown(ident, x, y, w, h, on, off):
    n = name_attr(ident) or ' name="unnamed"'
    return '<object class="unknown"%s>%s%s</object>' % (n, geom(x, y, w, h), common(on, off))


def statements(body):
    """The statements of a BEGIN/END block, continuation lines joined."""
    out = []
    for line in body.split("\n"):
        s = line.strip()
        if not s:
            continue
        first = re.match(r"[A-Z0-9_]+", s)
        if out and (not first or (first.group(0) not in CONTROL_KEYWORDS)):
            out[-1] += " " + s
        else:
            out.append(s)
    return out


def dialogs(text, only):
    res = []
    for m in re.finditer(
            r"^(\w+)\s+DIALOG(EX)?\b[^\n]*?(-?\d+)\s*,\s*(-?\d+)\s*,\s*(\d+)\s*,\s*(\d+)[^\n]*\n(.*?)^BEGIN\n(.*?)^END",
            text, re.M | re.S):
        name, _, _x, _y, w, h, head, body = m.groups()
        if only and name not in only:
            continue
        # header lines (STYLE may continue on the next line)
        hd = re.sub(r"\|\s*\n\s*", "| ", head)
        style = re.search(r"^STYLE\s+(.*)$", hd, re.M)
        on, _ = styles(style.group(1) if style else "")
        cap = re.search(r'^CAPTION\s+(".*")', hd, re.M)
        child = "WS_CHILD" in on
        objs = []
        for st in statements(body):
            kw = st.split(None, 1)[0]
            args = split_args(st[len(kw):])
            o = control(kw, args)
            if o is None:
                print("%s: skipped: %s" % (name, st), file=sys.stderr)
            else:
                objs.append("    " + o)
        # group boxes first, so they lie behind the controls they frame
        objs.sort(key=lambda o: 0 if 'class="wxStaticBox"' in o else 1)
        if child:
            xml = '  <object class="wxPanel" name="%s">\n' % name
            # a property page's caption is its tab's label (CEdPropertyPage reads it)
            if cap:
                xml += "    <title>%s</title>\n" % escape(unquote(cap.group(1)))
            xml += "    <size>%s,%sd</size>\n" % (w, h)
        else:
            dst = ["wxDEFAULT_DIALOG_STYLE"]
            if "WS_THICKFRAME" in on:
                dst.append("wxRESIZE_BORDER")
            if "WS_MINIMIZEBOX" in on:
                dst.append("wxMINIMIZE_BOX")
            if "WS_MAXIMIZEBOX" in on:
                dst.append("wxMAXIMIZE_BOX")
            xml = '  <object class="wxDialog" name="%s">\n' % name
            if cap:
                xml += "    <title>%s</title>\n" % escape(unquote(cap.group(1)))
            xml += "    <size>%s,%sd</size>\n    <style>%s</style>\n" % (w, h, "|".join(dst))
        xml += "\n".join(objs) + "\n  </object>\n"
        res.append(xml)
    return res


def string_table(text):
    strings = {}
    for m in re.finditer(r"^STRINGTABLE\b[^\n]*\n(?:[^\n]*\n)*?BEGIN\n(.*?)^END", text, re.M | re.S):
        for s in re.finditer(r'^\s*(\w+)\s+("(?:[^"]|"")*")', m.group(1), re.M):
            strings[s.group(1)] = unquote(s.group(2))
    return strings


def menus(text, only, strings):
    res = []
    for m in re.finditer(r"^(\w+)\s+MENU\b[^\n]*\n(?:[^\n]*\n)*?^BEGIN\n", text, re.M):
        name = m.group(1)
        if only and name not in only:
            continue
        # walk the nested BEGIN/END blocks from here
        lines = text[m.end():].split("\n")
        out, depth = ['  <object class="wxMenuBar" name="%s">' % name], 1
        ind = lambda: "  " * (depth + 1)
        for line in lines:
            s = line.strip()
            if not s:
                continue
            if s == "BEGIN":
                continue
            if s == "END":
                depth -= 1
                if depth == 0:
                    break
                out.append(ind() + "</object>")
                continue
            if s.startswith("POPUP"):
                a = split_args(s[5:])
                out.append(ind() + '<object class="wxMenu"><label>%s</label>' % label(unquote(a[0])))
                depth += 1
                continue
            if s.startswith("MENUITEM"):
                rest = s[8:].strip()
                if rest.startswith("SEPARATOR"):
                    out.append(ind() + '<object class="separator"/>')
                    continue
                a = split_args(rest)
                txt = unquote(a[0])
                ident = a[1] if len(a) > 1 else ""
                flags = set(f.strip() for f in ",".join(a[2:]).replace("|", ",").split(","))
                accel = ""
                if "\t" in txt:
                    txt, accel = txt.split("\t", 1)
                x = '<object class="wxMenuItem"%s><label>%s</label>' % (name_attr(ident), label(txt))
                if accel:
                    # the old labels' own spellings
                    accel = accel.strip().replace("Ctr+", "Ctrl+")
                    accel = re.sub(r"Num\s*\+", "KP_ADD", accel)
                    accel = re.sub(r"Num\s*-", "KP_SUBTRACT", accel)
                    x += "<accel>%s</accel>" % escape(accel)
                hlp = strings.get(ident.strip(), "").split("\n")[0]
                if hlp:
                    x += "<help>%s</help>" % escape(hlp)
                if "CHECKED" in flags:
                    x += "<checkable>1</checkable><checked>1</checked>"
                if "GRAYED" in flags or "INACTIVE" in flags:
                    x += "<enabled>0</enabled>"
                if depth == 1:
                    # an item right on the menu bar: wx needs a menu around it
                    x = '<object class="wxMenu"><label>%s</label>%s</object>' % (label(txt), x + "</object>")
                    out.append(ind() + x)
                    continue
                out.append(ind() + x + "</object>")
        out.append("  </object>\n")
        res.append("\n".join(out))
    return res


VK_NAMES = {
    "VK_DELETE": "Delete", "VK_INSERT": "Insert", "VK_RETURN": "Enter", "VK_ESCAPE": "Esc",
    "VK_SPACE": "Space", "VK_TAB": "Tab", "VK_BACK": "Back", "VK_HOME": "Home", "VK_END": "End",
    "VK_PRIOR": "PgUp", "VK_NEXT": "PgDn", "VK_LEFT": "Left", "VK_RIGHT": "Right", "VK_UP": "Up",
    "VK_DOWN": "Down", "VK_ADD": "KP_ADD", "VK_SUBTRACT": "KP_SUBTRACT", "VK_MULTIPLY": "KP_MULTIPLY",
    "VK_DIVIDE": "KP_DIVIDE", "VK_DECIMAL": "KP_DECIMAL",
}


def accel_key(key, flags):
    """An .rc accelerator key as a wx accelerator string."""
    mods = []
    if "CONTROL" in flags:
        mods.append("Ctrl")
    if "ALT" in flags:
        mods.append("Alt")
    if "SHIFT" in flags:
        mods.append("Shift")
    key = key.strip()
    if key.startswith('"'):
        k = unquote(key)
        if k.startswith("^") and len(k) == 2:
            mods.insert(0, "Ctrl")
            k = k[1]
        name = k.upper() if "VIRTKEY" in flags else k
    elif key in VK_NAMES:
        name = VK_NAMES[key]
    elif re.fullmatch(r"VK_F\d+", key):
        name = key[3:]
    elif re.fullmatch(r"VK_NUMPAD\d", key):
        name = "KP_" + key[-1]
    else:
        name = key
    return "+".join(mods + [name])


def accelerators(text, only):
    res = []
    for m in re.finditer(r"^(\w+)\s+ACCELERATORS\b[^\n]*\n(?:[^\n]*\n)*?^BEGIN\n(.*?)^END", text, re.M | re.S):
        name, body = m.groups()
        if only and name not in only:
            continue
        out = ['  <object class="se1Accelerators" name="%s_ACCEL">' % name]
        for st in re.sub(r",\s*\n\s*", ", ", body).split("\n"):
            a = split_args(st.strip())
            if len(a) < 2:
                continue
            flags = set(f.strip() for f in a[2:])
            ident = STOCK.get(a[1], a[1])
            out.append('    <accel key="%s">%s</accel>' % (escape(accel_key(a[0], flags), {'"': "&quot;"}), ident))
        out.append("  </object>\n")
        res.append("\n".join(out))
    return res


def toolbars(text, only, strings, rc_dir, images):
    res = []
    bitmaps = dict(re.findall(r'^(\w+)\s+BITMAP\b[^"\n]*"([^"]+)"', text, re.M))
    for m in re.finditer(r"^(\w+)\s+TOOLBAR\b[^\n]*?(\d+)\s*,\s*(\d+)\s*\n(?:[^\n]*\n)*?^BEGIN\n(.*?)^END", text, re.M | re.S):
        name, w, h, body = m.groups()
        if only and name not in only:
            continue
        out = ['  <object class="wxAuiToolBar" name="%s_TOOLBAR">' % name,
               "    <style>wxAUI_TB_DEFAULT_STYLE|wxAUI_TB_HORZ_LAYOUT</style>"]
        n = 0
        for st in body.split("\n"):
            st = st.strip()
            if st.startswith("SEPARATOR"):
                out.append('    <object class="separator"/>')
            elif st.startswith("BUTTON"):
                ident = st.split()[1]
                tip = strings.get(ident, "").split("\n")
                x = '    <object class="tool"%s>' % name_attr(ident)
                x += "<label>%s</label>" % escape(tip[-1] if tip[-1] else ident)
                if images:
                    x += "<bitmap>%s%s_%d.png</bitmap>" % (images[1], name, n)
                if tip[-1]:
                    x += "<tooltip>%s</tooltip>" % escape(tip[-1])
                if tip[0] and len(tip) > 1:
                    x += "<longhelp>%s</longhelp>" % escape(tip[0])
                out.append(x + "</object>")
                n += 1
        out.append("  </object>\n")
        res.append("\n".join(out))
        if images and name in bitmaps:
            bmp = os.path.join(rc_dir, bitmaps[name].replace("\\\\", "/").replace("\\", "/"))
            os.makedirs(images[0], exist_ok=True)
            # every image of the strip: some code shows one a button doesn't start with
            width = int(subprocess.run(["magick", "identify", "-format", "%w", bmp], check=True,
                                       capture_output=True, text=True).stdout.split()[0])
            for i in range(max(n, width // int(w))):
                png = os.path.join(images[0], "%s_%d.png" % (name, i))
                subprocess.run(["magick", bmp, "-crop", "%sx%s+%d+0" % (w, h, i * int(w)), "+repage",
                                "-transparent", "rgb(192,192,192)", "PNG32:" + png], check=True)
    return res


def main():
    if len(sys.argv) < 3:
        print(__doc__, file=sys.stderr)
        sys.exit(2)
    text = read_rc(sys.argv[1])
    args = sys.argv[3:]
    images = None
    if len(args) >= 3 and args[0] == "--images":
        images = (args[1], args[2])
        args = args[3:]
    only = set(args)
    strings = string_table(text)
    parts = (dialogs(text, only) + menus(text, only, strings)
             + toolbars(text, only, strings, os.path.dirname(sys.argv[1]), images)
             + accelerators(text, only))
    with open(sys.argv[2], "w", encoding="utf-8") as f:
        f.write('<?xml version="1.0" encoding="UTF-8"?>\n')
        f.write("<!-- converted from %s by tools/rc2xrc.py, then edited by hand -->\n"
                % sys.argv[1].replace("\\", "/").split("Sources/")[-1])
        f.write('<resource xmlns="http://www.wxwidgets.org/wxxrc" version="2.5.3.0">\n')
        f.write("\n".join(parts))
        f.write("</resource>\n")
    print("%s: %d resources" % (sys.argv[2], len(parts)), file=sys.stderr)


if __name__ == "__main__":
    main()
