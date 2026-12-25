"""
gen_load.py - Writes the code that reads the structures of a fastfile.

    python tools/gen_load.py <cod4 or cod5> <folder with the source of linker_pc for this game> [--src <source folder of the unlinker>]

linker_pc writes a fastfile with the functions of db_save.cpp and its *_save_*.h headers. This script turns every one of them around:

  src/<game>/load/load_common.h        types, variables and declarations of the readers
  src/<game>/load/load_vars.cpp        the variables
  src/<game>/load/load_<module>.cpp    the readers, one file for each header

The special cases written by hand are in src/core/load_custom.cpp; the script names them. A statement, a function or a
pointer that it cannot translate is an error.
"""

from __future__ import annotations

import argparse
from dataclasses import dataclass
import json
from pathlib import Path
import re
import sys

DB_SAVE = Path("src/src/database/db_save.cpp")     # in the folder of linker_pc

# The source of the World at War linker has numbers instead of names for many members of WeaponDef and flameTable. These are the real
# names, from the debug information of the version for the Wii
WEAPON_MEMBER_NAMES = json.loads(Path(__file__).with_name("weapon_member_names.json").read_text(encoding="utf-8"))

HANDWRITTEN_SAVE_FUNCS = {
    "Save_TempString",
    "Save_XString",
}

# Bytes that the linker leaves undefined or fills with an address in its own memory, marked for the comparison
UNDEFINED_BYTES = {
    "cod4": {
        "Save_AILSOUNDINFO": [
            "\tDB_MarkUndefinedBytes( &varAILSOUNDINFO->data_ptr, sizeof( varAILSOUNDINFO->data_ptr ) );",
            "\tDB_MarkUndefinedBytes( &varAILSOUNDINFO->initial_ptr, sizeof( varAILSOUNDINFO->initial_ptr ) );",
        ],
        "Save_GfxWorldVertexLayerData": [
            "\tif ( varGfxWorld->vertexLayerDataSize == 4 && varGfxWorldVertexLayerData->data )",
            "\t\tDB_MarkUndefinedBytes( varGfxWorldVertexLayerData->data, 4 );",
        ],
        "Save_itemDef_t": [
            "\tDB_MarkUndefinedBytes( &varitemDef_t->parent, sizeof( varitemDef_t->parent ) );",
        ],
        "Save_itemDefData_t": [
            "\telse if ( varitemDefData_t->data )",
            "\t\tDB_MarkUndefinedBytes( varitemDefData_t, sizeof( *varitemDefData_t ) );",
        ],
        "Save_water_t": [
            "\tDB_MarkUndefinedBytes( &varwater_t->writable, sizeof( varwater_t->writable ) );",
            "\tDB_MarkUndefinedBytes( varwater_t->codeConstant, sizeof( varwater_t->codeConstant ) );",
        ],
    },
    "cod5": {
        "Save_itemDef_t": [
            "\tDB_MarkUndefinedBytes( &varitemDef_t->parent, sizeof( varitemDef_t->parent ) );",
        ],
        "Save_itemDefData_t": [
            "\telse if ( varitemDefData_t->data )",
            "\t\tDB_MarkUndefinedBytes( varitemDefData_t, sizeof( *varitemDefData_t ) );",
        ],
        "Save_water_t": [
            "\tDB_MarkUndefinedBytes( &varwater_t->writable, sizeof( varwater_t->writable ) );",
            "\tDB_MarkUndefinedBytes( varwater_t->codeConstant, sizeof( varwater_t->codeConstant ) );",
        ],
    },
}

# Pointers into an array of the clip map: how many of its elements belong to this object
SHARED_ARRAY_COUNTS = {
    "varCollisionPartition->borders": "varCollisionPartition->borderCount",
    "varcbrush_t->baseAdjacentSide": "DB_CountBrushEdges( varcbrush_t )",
}

# Assets whose Save_ function does not name their type
EXTRA_ASSET_TYPES = {
    "Save_XModelPieces": ("ASSET_TYPE_XMODELPIECES", "varXModelPieces"),
    "Save_StringTable": ("ASSET_TYPE_STRINGTABLE", "varStringTable"),
}

BANNER = """/*
===========================================================================
unlinker_pc (Call of Duty 4 / Call of Duty: World at War)
===========================================================================
*/
"""

# Types with the same layout. A pointer may lead to data that was registered with another name of the same type
CANON_TYPE_MAP = {
    "byte": "u8",
    "unsigned char": "u8",
    "raw_byte": "u8",
    "raw_byte16": "u8",
    "uint8_t": "u8",
    "BYTE": "u8",
    "cbrushedge_t": "u8",
    "byte4": "u8",
    "byte16": "u8",
    "byte32": "u8",
    "byte128": "u8",
    "byte4096": "u8",
    "char_align_2048": "u8",
    "short": "u16",
    "int16_t": "u16",
    "ushort": "u16",
    "unsigned short": "u16",
    "uint16_t": "u16",
    "UnsignedShort": "u16",
    "ScriptString": "u16",
    "XBlendInfo": "u16",
    "r_index16_t": "u16",
    "r_index_t": "u16",
    "StaticModelIndex": "u16",
    "LeafBrush": "u16",
    "raw_ushort": "u16",
    "int": "u32",
    "int32_t": "u32",
    "uint": "u32",
    "unsigned": "u32",
    "unsigned int": "u32",
    "uint32_t": "u32",
    "DWORD": "u32",
    "raw_uint": "u32",
    "raw_uint128": "u32",
    "raw_DWORD": "u32",
    "qboolean": "u32",
    "float": "f32",
    "vec_t": "f32",
    "raw_float": "f32",
    "shared_vec3_t": "vec3_t",
    "GfxWorldVertex0": "GfxWorldVertex",
    "GfxPackedVertex0": "GfxPackedVertex",
    "ConstChar": "string",
}


def canon_tag(name: str) -> str:
    name = name.strip()
    return CANON_TYPE_MAP.get(name, name)


class TranslateError(Exception):
    pass


def write_if_changed(path: Path, text: str) -> None:
    if path.is_file():
        try:
            if path.read_text(encoding="utf-8") == text:
                return
        except OSError:
            pass
    path.write_text(text, encoding="utf-8", newline="\n")


@dataclass
class RawFunc:
    header: Path
    ret_type: str
    name: str
    params: str
    body: str


def strip_comments_and_lines(text: str) -> str:
    text = text.replace("\r\n", "\n")
    text = re.sub(r"/\*.*?\*/", "", text, flags=re.S)
    text = re.sub(r"//[^\n]*", "", text)
    text = re.sub(r"^\s*#line\s+.*$", "", text, flags=re.M)
    return text


def parse_db_save_includes(db_save_cpp: Path) -> list[Path]:
    txt = strip_comments_and_lines(db_save_cpp.read_text(encoding="utf-8", errors="replace"))
    headers: list[Path] = []
    for m in re.finditer(r'^\s*#\s*include\s+"([^"]+_save_[^"]+\.h)"', txt, re.M):
        p = (db_save_cpp.parent / m.group(1)).resolve()
        if not p.is_file():
            raise TranslateError(f"Missing save header: {p}")
        headers.append(p)
    return headers


def module_stem(header: Path) -> str:
    name = header.stem
    name = re.sub(r"_save_(pc|xenon)(_db)?$", "", name)
    name = re.sub(r"^db_", "", name)
    return f"load_{name}"


def extract_top_level(game: str, header: Path) -> tuple[list[str], list[tuple[str, str]], list[RawFunc]]:
    """Extract typedef lines, global var* declarations (type_and_ptr, varname), and Save_/AllocSave_ functions."""
    txt = strip_comments_and_lines(header.read_text(encoding="utf-8", errors="replace"))
    if game == "cod5" and header.name.startswith("bg_weapons_save_"):
        txt = re.sub(r"\b\w+\b", lambda word: WEAPON_MEMBER_NAMES.get(word[0], word[0]), txt)
    typedefs: list[str] = []
    var_decls: list[tuple[str, str]] = []
    funcs: list[RawFunc] = []

    # First locate all top-level function definitions and record their spans
    func_pat = re.compile(
        r"^[ \t]*(?:static\s+)?([A-Za-z_][\w\s\*]*?)\b((?:Save|AllocSave|Mark|DB_Validate)_\w+)\s*\(([^)]*)\)\s*\{",
        re.M,
    )
    func_spans: list[tuple[int, int]] = []
    for m in func_pat.finditer(txt):
        ret_type = " ".join(m.group(1).split())
        name = m.group(2)
        params = " ".join(m.group(3).split())
        pos = m.end()
        depth = 1
        while pos < len(txt) and depth > 0:
            c = txt[pos]
            if c == "{":
                depth += 1
            elif c == "}":
                depth -= 1
            pos += 1
        if depth != 0:
            raise TranslateError(f"{header.name}: unmatched braces in {name}")
        body = txt[m.end() : pos - 1]
        func_spans.append((m.start(), pos))
        if name.startswith("Save_") or name.startswith("AllocSave_"):
            funcs.append(RawFunc(header=header, ret_type=ret_type, name=name, params=params, body=body))

    # Build text outside function bodies to scan typedefs and global var* definitions
    outside_parts: list[str] = []
    cur = 0
    for s, e in func_spans:
        outside_parts.append(txt[cur:s])
        cur = e
    outside_parts.append(txt[cur:])
    outside = "".join(outside_parts)

    for raw_line in outside.splitlines():
        line = raw_line.strip()
        if not line or line.startswith("#"):
            continue
        if line.startswith("typedef "):
            typedefs.append(line)
            continue
        # Match global var* definition (non-extern): e.g. `XModel * *varXModelPtr;` or `unsigned __int64 *varuint64_t;`
        if line.startswith("extern "):
            continue
        m_var = re.match(r"^(.+?)\b(var[A-Za-z0-9_]+)\s*;$", line)
        if m_var and "(" not in line:
            tpart = " ".join(m_var.group(1).split())
            vname = m_var.group(2)
            var_decls.append((tpart, vname))

    return typedefs, var_decls, funcs


# --- Recursive-descent statement parser for Save_ function bodies ---

def skip_ws(s: str, i: int) -> int:
    n = len(s)
    while i < n and s[i] in " \t\r\n":
        i += 1
    return i


def match_delim(s: str, i: int, open_ch: str, close_ch: str) -> int:
    assert s[i] == open_ch
    depth = 1
    i += 1
    n = len(s)
    while i < n and depth > 0:
        c = s[i]
        if c == open_ch:
            depth += 1
        elif c == close_ch:
            depth -= 1
        i += 1
    if depth != 0:
        raise TranslateError(f"Unmatched {open_ch}...{close_ch}")
    return i


def parse_stmts(s: str) -> list[tuple]:
    stmts: list[tuple] = []
    i = 0
    n = len(s)
    while True:
        i = skip_ws(s, i)
        if i >= n:
            break

        # Block { ... }
        if s[i] == "{":
            end = match_delim(s, i, "{", "}")
            stmts.append(("block", parse_stmts(s[i + 1 : end - 1])))
            i = end
            continue

        # if (...) { ... } [else if (...) { ... }]* [else { ... }]
        m_if = re.match(r"if\s*\(", s[i:])
        if m_if:
            branches: list[tuple[str | None, list[tuple], str]] = []
            while True:
                p_open = i + m_if.end() - 1
                p_close = match_delim(s, p_open, "(", ")")
                cond = " ".join(s[p_open + 1 : p_close - 1].split())
                j = skip_ws(s, p_close)
                if j >= n:
                    raise TranslateError(f"Unexpected EOF after if ({cond})")
                if s[j] == "{":
                    b_end = match_delim(s, j, "{", "}")
                    raw_body = s[j + 1 : b_end - 1]
                    branches.append((cond, parse_stmts(raw_body), raw_body))
                    i = b_end
                else:
                    semi = s.find(";", j)
                    if semi == -1:
                        raise TranslateError(f"Missing ';' in single-stmt if ({cond})")
                    raw_body = s[j : semi + 1]
                    branches.append((cond, [("stmt", raw_body.strip())], raw_body))
                    i = semi + 1

                k = skip_ws(s, i)
                m_elif = re.match(r"else\s+if\s*\(", s[k:])
                if m_elif:
                    i = k
                    m_if = m_elif
                    continue
                m_else = re.match(r"else\b", s[k:])
                if m_else:
                    j = skip_ws(s, k + m_else.end())
                    if j < n and s[j] == "{":
                        b_end = match_delim(s, j, "{", "}")
                        raw_body = s[j + 1 : b_end - 1]
                        branches.append((None, parse_stmts(raw_body), raw_body))
                        i = b_end
                    else:
                        semi = s.find(";", j)
                        if semi == -1:
                            raise TranslateError("Missing ';' in single-stmt else")
                        raw_body = s[j : semi + 1]
                        branches.append((None, [("stmt", raw_body.strip())], raw_body))
                        i = semi + 1
                break
            stmts.append(("if", branches))
            continue

        # for (...) { ... }
        m_for = re.match(r"for\s*\(", s[i:])
        if m_for:
            p_open = i + m_for.end() - 1
            p_close = match_delim(s, p_open, "(", ")")
            header = " ".join(s[p_open + 1 : p_close - 1].split())
            j = skip_ws(s, p_close)
            if j >= n or s[j] != "{":
                raise TranslateError(f"Expected '{{' after for ({header})")
            b_end = match_delim(s, j, "{", "}")
            stmts.append(("for", header, parse_stmts(s[j + 1 : b_end - 1])))
            i = b_end
            continue

        # Simple statement ending in ';'
        semi = s.find(";", i)
        if semi == -1:
            raise TranslateError(f"Expected ';' near: {s[i:i+80]!r}")
        stmt_text = " ".join(s[i : semi + 1].split())
        stmts.append(("stmt", stmt_text))
        i = semi + 1

    return stmts


def has_stray_stream_or_out(expr: str) -> bool:
    # Check for standalone stream*/out* variables (not struct member names like ->outdoorLookupMatrix or ->streamSnd)
    cleaned = re.sub(r"(?:->|\.)[A-Za-z_][A-Za-z0-9_]*", "", expr)
    return bool(re.search(r"\b(?:stream|out)[A-Za-z0-9_]*\b", cleaned))


def extract_alloc_and_tag(alloc_rhs: str, save_call_name: str) -> tuple[str, str]:
    """Translate AllocSave_X() or reinterpret_cast<T>(DB_AllocStreamPos(N)) and derive type tag."""
    m_alloc = re.match(r"^AllocSave_([A-Za-z0-9_]+)\(\)$", alloc_rhs)
    if m_alloc:
        tname = m_alloc.group(1)
        return f"AllocLoad_{tname}()", canon_tag(tname)

    m_cast_alloc = re.match(r"^reinterpret_cast<\s*([^>]+?)\s*>\s*\(\s*AllocSave_([A-Za-z0-9_]+)\(\)\s*\)$", alloc_rhs)
    if m_cast_alloc:
        cast_type = " ".join(m_cast_alloc.group(1).split())
        tname = m_cast_alloc.group(2)
        return f"reinterpret_cast< {cast_type} >( AllocLoad_{tname}() )", canon_tag(tname)

    m_raw = re.match(r"^reinterpret_cast<\s*([^>]+?)\s*>\s*\(\s*DB_AllocStreamPos\s*\(\s*(\d+)\s*\)\s*\)$", alloc_rhs)
    if m_raw:
        cast_type = " ".join(m_raw.group(1).split())
        align = m_raw.group(2)
        base = re.sub(r"\s*\*$", "", cast_type).strip()
        return f"reinterpret_cast< {cast_type} >( DB_AllocStreamPos( {align} ) )", canon_tag(base)

    raise TranslateError(f"Unrecognized allocation expression: {alloc_rhs!r} (call={save_call_name})")


def translate_save_call(stmt: str, ctx: str) -> tuple[str, str]:
    """Translate Save_Foo(args); -> (Load_Foo(args);, Foo)."""
    m = re.match(r"^Save_([A-Za-z0-9_]+)\s*\((.*)\)\s*;$", stmt)
    if not m:
        raise TranslateError(f"{ctx}: expected Save_ call, got: {stmt}")
    name = m.group(1)
    args = m.group(2).strip()
    if "strlen(" in args:
        raise TranslateError(f"{ctx}: strlen() call cannot be auto-translated (mark function handwritten): {stmt}")
    if has_stray_stream_or_out(args):
        raise TranslateError(f"{ctx}: unexpected stream/out ref in Save_ call: {stmt}")
    return f"Load_{name}( {args} );", name


def try_translate_pointer_if(
    cond: str, inner_stmts: list[tuple], raw_body: str, ctx: str
) -> list[str] | None:
    """Translate a pointer. The linker saves one in three ways: to data that several objects can share ("dedup"), to data of its own
    ("unique"), or to another asset ("alias"). None when the condition is about something else."""
    has_find = "DB_FindStreamData" in raw_body
    has_add_ptr = "DB_AddStreamPointer" in raw_body
    has_alias = "DB_ConvertPointerToAlias" in raw_body

    if not (has_find or has_add_ptr or has_alias):
        return None

    # Validate pointer condition has no stream/out
    if has_stray_stream_or_out(cond):
        raise TranslateError(f"{ctx}: unexpected stream/out in pointer cond: {cond}")

    # The statements that save the data: for "unique" the block itself, otherwise the block of `if ( !outExpr )`
    mode = ""
    work_stmts: list[tuple] = []

    if has_alias:
        mode = "alias"
        # Expect: out = FindStreamData; assert(!= 0xFFFFFFFF); if (!out) { ... }
        if len(inner_stmts) != 3 or inner_stmts[2][0] != "if":
            raise TranslateError(f"{ctx}: unexpected alias block structure:\n{raw_body}")
        if_branches = inner_stmts[2][1]
        if len(if_branches) != 1 or not if_branches[0][0].startswith("!"):
            raise TranslateError(f"{ctx}: unexpected alias inner if:\n{raw_body}")
        work_stmts = if_branches[0][1]
    elif has_add_ptr and has_find and inner_stmts and inner_stmts[0][0] == "stmt" and inner_stmts[0][1].startswith("assert( !DB_FindStreamData"):
        mode = "unique"
        work_stmts = inner_stmts[1:]
    elif has_add_ptr and has_find:
        mode = "dedup"
        if len(inner_stmts) != 3 or inner_stmts[2][0] != "if":
            raise TranslateError(f"{ctx}: unexpected dedup block structure:\n{raw_body}")
        if_branches = inner_stmts[2][1]
        if len(if_branches) != 1 or not if_branches[0][0].startswith("!"):
            raise TranslateError(f"{ctx}: unexpected dedup inner if:\n{raw_body}")
        work_stmts = if_branches[0][1]
    else:
        raise TranslateError(f"{ctx}: unrecognized pointer block pattern:\n{raw_body}")

    # Parse work_stmts:
    # 1) outExpr = AllocSave_...() / reinterpret_cast<...>(DB_AllocStreamPos(...));
    # 2) varTarget = ...;
    # 3) streamTarget = ...; (discard)
    # 4) DB_AddStreamPointer(...) OR DB_AddStreamData(..., DB_ConvertPointerToAlias(...))
    # 5) [not for "alias"] outExpr = reinterpret_cast<...>( 0xFFFFFFFF );
    # 6) Save_Target( true[, count] );
    # 7) [optional] Save_GfxTextureLoadCustom(...);
    alloc_rhs: str | None = None
    var_assign: str | None = None
    save_call: str | None = None

    for kind, *rest in work_stmts:
        if kind != "stmt":
            raise TranslateError(f"{ctx}: nested compound statement inside pointer alloc block:\n{raw_body}")
        st = rest[0]
        if re.match(r"^(?:\*)?out[A-Za-z0-9_.\->\[\]]+\s*=\s*(?:AllocSave_|reinterpret_cast<[^>]+>\s*\(\s*(?:DB_AllocStreamPos|AllocSave_))", st):
            alloc_rhs = st.split("=", 1)[1].strip().rstrip(";").strip()
        elif re.match(r"^var[A-Za-z0-9_]+\s*=", st):
            if has_stray_stream_or_out(st):
                raise TranslateError(f"{ctx}: var assignment references stream/out: {st}")
            var_assign = st
        elif re.match(r"^stream[A-Za-z0-9_]+\s*=", st):
            continue
        elif st.startswith("DB_AddStreamPointer(") or st.startswith("DB_AddStreamData("):
            continue
        elif re.match(r"^(?:\*)?out[A-Za-z0-9_.\->\[\]]+\s*=\s*reinterpret_cast<[^>]+>\s*\(\s*0xFFFFFFFF\s*\)\s*;$", st):
            continue
        elif st.startswith("Save_GfxTextureLoadCustom("):
            continue
        elif st.startswith("Save_"):
            if save_call is not None:
                raise TranslateError(f"{ctx}: multiple Save_ calls in pointer block:\n{raw_body}")
            save_call = st
        else:
            raise TranslateError(f"{ctx}: unrecognized statement inside pointer block: {st}")

    if not alloc_rhs or not var_assign or not save_call:
        raise TranslateError(f"{ctx}: incomplete pointer block (alloc={alloc_rhs}, var={var_assign}, call={save_call})")

    load_call, call_name = translate_save_call(save_call, ctx)
    load_alloc, type_tag = extract_alloc_and_tag(alloc_rhs, call_name)

    ptr_expr = cond
    m_count = re.match(r"^Load_\w+\( true, (.+) \);$", load_call)
    count = m_count.group(1) if m_count else SHARED_ARRAY_COUNTS.get(ptr_expr)
    count_arg = f", {count}" if count else ""
    lines: list[str] = []
    # A count that takes an array index from the file: maxs[varGrid->rowAxis]
    for array, index in dict.fromkeys(re.findall(r"(\w+->\w+)\[(\w+->\w+)\]", count or "")):
        lines.append(f"DB_CheckIndex( {index}, std::size( {array} ) );")
    if mode == "alias":
        lines.append(f"if ( {ptr_expr} )")
        lines.append("{")
        lines.append(f"\tif ( DB_IsFollowingPtr( {ptr_expr} ) || DB_IsInsertedPtr( {ptr_expr} ) )")
        lines.append("\t{")
        lines.append(f"\t\tconst bool isInserted = DB_IsInsertedPtr( {ptr_expr} );")
        lines.append(f"\t\t{ptr_expr} = {load_alloc};")
        lines.append(f"\t\t{var_assign}")
        lines.append("\t\tif ( isInserted )")
        lines.append("\t\t{")
        lines.append("\t\t\tvoid **insertSlot = DB_InsertPointer();")
        lines.append(f"\t\t\t*insertSlot = const_cast< void * >( reinterpret_cast< const void * >( {ptr_expr} ) );")
        lines.append(f'\t\t\tDB_RegisterAliasSlot( insertSlot, "{type_tag}" );')
        lines.append("\t\t}")
        lines.append("\t\telse")
        lines.append("\t\t{")
        lines.append(f'\t\t\tDB_RegisterAliasSlot( const_cast< void ** >( reinterpret_cast< const void *const * >( &{ptr_expr} ) ), "{type_tag}" );')
        lines.append("\t\t}")
        lines.append(f"\t\t{load_call}")
        lines.append("\t}")
        lines.append("\telse")
        lines.append("\t{")
        lines.append(f'\t\tDB_ConvertOffsetToAliasT( {ptr_expr}, "{type_tag}" );')
        lines.append("\t}")
        lines.append("}")
    else:
        # Both 'dedup' and 'unique' share the exact same Load_ structure:
        # 0xFFFFFFFF -> allocate, register target, load; otherwise convert offset to pointer.
        lines.append(f"if ( {ptr_expr} )")
        lines.append("{")
        lines.append(f"\tif ( DB_IsFollowingPtr( {ptr_expr} ) )")
        lines.append("\t{")
        lines.append(f"\t\t{ptr_expr} = {load_alloc};")
        lines.append(f'\t\tDB_RegisterPointerTarget( {ptr_expr}, "{type_tag}" );')
        lines.append(f"\t\t{var_assign}")
        lines.append(f"\t\t{load_call}")
        lines.append("\t}")
        lines.append("\telse")
        lines.append("\t{")
        lines.append(f'\t\tDB_ConvertOffsetToPointerT( {ptr_expr}, "{type_tag}"{count_arg} );')
        lines.append("\t}")
        lines.append("}")
        # Without elements there is no table, also when it has one more entry than its count says. Those of a fixed size are optional.
        if m_count and not re.fullmatch(r"\w+", count):
            elements = count[: -len(" + 1")] if re.fullmatch(r"\w+->\w+ \+ 1", count) else count
            lines.append(f"else if ( {elements} )")
            lines.append("{")
            lines.append(f'\tDB_Fail( "{ptr_expr[3:]} is missing" );')
            lines.append("}")

    return lines


def translate_stmt_list(
    stmts: list[tuple], indent: str, func_name: str, ctx: str, has_ptr_flag: list[bool]
) -> list[str]:
    out: list[str] = []
    for item in stmts:
        kind = item[0]
        if kind == "block":
            out.append(f"{indent}{{")
            out.extend(translate_stmt_list(item[1], indent + "\t", func_name, ctx, has_ptr_flag))
            out.append(f"{indent}}}")
            continue

        if kind == "for":
            header, body_stmts = item[1], item[2]
            out.append(f"{indent}for ( {header} )")
            out.append(f"{indent}{{")
            out.extend(translate_stmt_list(body_stmts, indent + "\t", func_name, ctx, has_ptr_flag))
            out.append(f"{indent}}}")
            continue

        if kind == "if":
            branches = item[1]
            # Check if single-branch pointer idiom
            if len(branches) == 1 and branches[0][0] is not None:
                cond, b_stmts, raw_body = branches[0]
                ptr_lines = try_translate_pointer_if(cond, b_stmts, raw_body, ctx)
                if ptr_lines is not None:
                    has_ptr_flag[0] = True
                    for ln in ptr_lines:
                        out.append(f"{indent}{ln}")
                    continue

            for idx, (cond, b_stmts, raw_body) in enumerate(branches):
                if cond is not None:
                    if has_stray_stream_or_out(cond):
                        raise TranslateError(f"{ctx}: unexpected stream/out in if cond: {cond}")
                    kw = "if" if idx == 0 else "else if"
                    out.append(f"{indent}{kw} ( {cond} )")
                else:
                    out.append(f"{indent}else")
                out.append(f"{indent}{{")
                out.extend(translate_stmt_list(b_stmts, indent + "\t", func_name, ctx, has_ptr_flag))
                out.append(f"{indent}}}")

            # Save_XAssetHeader does nothing for some asset types, so that only their address in the linker's memory is saved
            if func_name == "Save_XAssetHeader" and branches and branches[-1][0] is not None:
                out.append(f"{indent}else if ( !DB_LoadUnsavedAsset( varXAsset ) )")
                out.append(f"{indent}{{")
                out.append(f'{indent}\tDB_Fail( "unknown asset type %d", static_cast< int >( varXAsset->type ) );')
                out.append(f"{indent}}}")
            continue

        assert kind == "stmt"
        st: str = item[1]

        # Discarded save-only statements
        if st.startswith("DB_PushAssetSize(") or st == "DB_PopAssetSize();":
            continue
        if re.match(r"^Save_[A-Za-z0-9_]+Endian\s*\(.*\)\s*;$", st):
            continue
        if st.startswith("Save_GfxTextureLoadCustom("):
            continue
        if st == "assert( atStreamStart );":
            load_name = func_name.replace("Save_", "Load_", 1)
            out.append(f'{indent}if ( !atStreamStart )')
            out.append(f'{indent}\tDB_Fail( "expected atStreamStart in {load_name}" );')
            continue
        if st.startswith("assert( DB_GetSourcePos() ==") or st.startswith("assert( DB_GetStreamPos() =="):
            continue
        if re.match(r"^(?:stream|out)[A-Za-z0-9_]*\s*=", st):
            continue
        if st in ("++stream;", "++out;"):
            continue
        if re.match(r"^[A-Za-z_][A-Za-z0-9_\s\*]*\b(?:stream|out)\s*;$", st):
            continue

        # Kept local declarations (e.g. `XAsset *var;` or `int i;`)
        if re.match(r"^[A-Za-z_][A-Za-z0-9_\s\*]*\b(?:var|i)\s*;$", st):
            out.append(f"{indent}{st}")
            continue

        # Element-level pointer registration (e.g. cplane_t, cbrushside_t, GfxCell, pathnode_tree_t)
        m_addp = re.match(r"^DB_AddStreamPointer\s*\(\s*(&?var([A-Za-z0-9_]+)(?:\[i\])?)\s*,\s*&?stream\2(?:\[i\])?\s*\)\s*;$", st)
        if m_addp:
            ptr_arg = m_addp.group(1)
            tname = canon_tag(m_addp.group(2))
            out.append(f'{indent}DB_RegisterPointerTarget( {ptr_arg}, "{tname}" );')
            continue

        # Stream push/pop
        if re.match(r"^DB_PushStreamPos\s*\(\s*XFILE_BLOCK_[A-Z_]+\s*\)\s*;$", st) or st == "DB_PopStreamPos();":
            out.append(f"{indent}{st}")
            continue

        # Save_Stream(...)
        m_ss = re.match(r"^Save_Stream\s*\(\s*([^,]+?)\s*,\s*([^,]+?)\s*,\s*(.+?)\s*,\s*\(\s*void\s*\*\*\s*\)\s*&\s*out[A-Za-z0-9_]+\s*\)\s*;$", st)
        if m_ss:
            at_start = m_ss.group(1).strip()
            ptr = m_ss.group(2).strip()
            sz = m_ss.group(3).strip()
            m_arr = re.match(r"^(.+?)\s*\*\s*sizeof\s*\(\s*(.+?)\s*\)$", sz)
            if m_arr:
                cnt_expr = m_arr.group(1).strip()
                elem_type = m_arr.group(2).strip()
                out.append(f"{indent}Load_StreamArray( {at_start}, {ptr}, {cnt_expr}, sizeof( {elem_type} ) );")
            else:
                out.append(f"{indent}Load_Stream( {at_start}, {ptr}, {sz} );")
            continue

        # Custom hooks
        if re.match(r"^Save_ScriptStringCustom\s*\(\s*varScriptString\s*,\s*outScriptString\s*\)\s*;$", st):
            out.append(f"{indent}Load_ScriptStringCustom( varScriptString );")
            continue
        if re.match(r"^Save_snd_alias_list_nameCustom\s*\(\s*varsnd_alias_list_name\s*,\s*outsnd_alias_list_name\s*\)\s*;$", st):
            out.append(f"{indent}Load_snd_alias_list_nameCustom( varsnd_alias_list_name );")
            continue

        # var* assignment or ++var
        if re.match(r"^var[A-Za-z0-9_]*\s*=", st) or st == "++var;":
            if has_stray_stream_or_out(st):
                raise TranslateError(f"{ctx}: assignment references stream/out: {st}")
            out.append(f"{indent}{st}")
            continue

        # Save_Foo(...)
        if st.startswith("Save_"):
            load_call, _ = translate_save_call(st, ctx)
            out.append(f"{indent}{load_call}")
            continue

        raise TranslateError(f"{ctx}: unrecognized statement: {st}")

    return out


def translate_func(fn: RawFunc, game: str) -> tuple[str, str]:
    """Return (declaration, definition) for a Save_ or AllocSave_ function."""
    if fn.name.startswith("AllocSave_"):
        load_name = fn.name.replace("AllocSave_", "AllocLoad_", 1)
        m = re.search(r"return\s+reinterpret_cast<\s*([^>]+?)\s*>\s*\(\s*DB_AllocStreamPos\s*\(\s*(\d+)\s*\)\s*\)\s*;", fn.body)
        if not m:
            raise TranslateError(f"{fn.header.name}::{fn.name}: unrecognized AllocSave body: {fn.body.strip()}")
        cast_t = " ".join(m.group(1).split())
        align = m.group(2)
        decl = f"{fn.ret_type} {load_name}();"
        defn = (
            f"{fn.ret_type} {load_name}()\n"
            "{\n"
            f"\treturn reinterpret_cast< {cast_t} >( DB_AllocStreamPos( {align} ) );\n"
            "}\n"
        )
        return decl, defn

    load_name = fn.name.replace("Save_", "Load_", 1)
    decl = f"void {load_name}( {fn.params} );"
    if fn.name in HANDWRITTEN_SAVE_FUNCS:
        return decl, ""

    ctx = f"{fn.header.name}::{fn.name}"
    stmts = parse_stmts(fn.body)

    # The load function of an asset opens a scope, so that the reader knows every asset and the assets it uses
    asset: tuple[str, str] | None = EXTRA_ASSET_TYPES.get(fn.name)
    if asset is None:
        for item in stmts:
            if item[0] == "stmt":
                m_push = re.match(r"^DB_PushAssetSize\s*\(\s*(ASSET_TYPE_[A-Z0-9_]+)\s*,\s*(var[A-Za-z0-9_]+)\s*\)\s*;$", item[1])
                if m_push and m_push.group(1) not in ("ASSET_TYPE_ASSETLIST", "ASSET_TYPE_STRING"):
                    asset = (m_push.group(1), m_push.group(2))
                    break

    has_ptr = [False]
    body_lines = translate_stmt_list(stmts, "\t", fn.name, ctx, has_ptr)
    if asset is not None:
        asset_enum, var_name = asset
        body_lines.insert(0, f"\tDB_AssetScope assetScope( {asset_enum}, {var_name} );")
    if has_ptr[0] or fn.name in ("Save_XAssetHeader", "Save_ItemKeyHandler", "Save_ItemKeyHandlerNext"):
        body_lines.insert(0, "\tDB_RecursionGuard recursionGuard;")
    for mark_line in UNDEFINED_BYTES.get(game, {}).get(fn.name, []):
        body_lines.append(mark_line)
    defn = f"void {load_name}( {fn.params} )\n{{\n" + "\n".join(body_lines) + "\n}\n"
    return decl, defn


def generate_game(game: str, linker: Path, src: Path) -> None:
    out_dir = src / game / "load"
    out_dir.mkdir(parents=True, exist_ok=True)

    headers = parse_db_save_includes(linker / DB_SAVE)
    all_typedefs: list[str] = []
    seen_typedefs: set[str] = set()
    all_vars: list[tuple[str, str]] = []
    seen_vars: set[str] = set()
    all_decls: list[str] = []
    seen_decls: set[str] = set()

    module_outputs: list[tuple[str, list[str]]] = []
    handwritten_seen: list[str] = []
    total_save = 0
    total_alloc = 0

    for hdr in headers:
        typedefs, var_decls, funcs = extract_top_level(game, hdr)
        for td in typedefs:
            if td not in seen_typedefs:
                seen_typedefs.add(td)
                all_typedefs.append(td)
        for tpart, vname in var_decls:
            if vname not in seen_vars:
                seen_vars.add(vname)
                all_vars.append((tpart, vname))

        mod_defs: list[str] = []
        for fn in funcs:
            if fn.name in HANDWRITTEN_SAVE_FUNCS:
                handwritten_seen.append(fn.name)
            if fn.name.startswith("Save_"):
                total_save += 1
            else:
                total_alloc += 1

            decl, defn = translate_func(fn, game)
            if decl not in seen_decls:
                seen_decls.add(decl)
                all_decls.append(decl)
            if defn:
                mod_defs.append(defn)

        module_outputs.append((module_stem(hdr), mod_defs))

    # Write load_common.h
    common_lines = [
        BANNER,
        "#ifndef LOAD_COMMON_H",
        "#define LOAD_COMMON_H",
        "",
        '#include "core/zone_stream.h"',
        "",
        *all_typedefs,
        "",
        "// Stream cursor variables",
    ]
    for tpart, vname in all_vars:
        if tpart.endswith("*"):
            common_lines.append(f"extern {tpart}{vname};")
        else:
            common_lines.append(f"extern {tpart} {vname};")
    common_lines += [
        "",
        "// AllocLoad_ and Load_ declarations",
        *all_decls,
        "",
        "#endif",
        "",
    ]
    write_if_changed(out_dir / "load_common.h", "\n".join(common_lines))

    # Write load_vars.cpp
    vars_lines = [
        BANNER,
        '#include "load_common.h"',
        "",
    ]
    for tpart, vname in all_vars:
        if tpart.endswith("*"):
            vars_lines.append(f"{tpart}{vname} = nullptr;")
        else:
            vars_lines.append(f"{tpart} {vname} = nullptr;")
    vars_lines.append("")
    write_if_changed(out_dir / "load_vars.cpp", "\n".join(vars_lines))

    # Write one .cpp for each header
    for mod_name, defs in module_outputs:
        cpp_lines = [
            BANNER,
            '#include "load_common.h"',
            "",
            "\n".join(defs),
        ]
        write_if_changed(out_dir / f"{mod_name}.cpp", "\n".join(cpp_lines))

    print(
        f"[{game}] generated {len(module_outputs)} modules ({total_save} Load_, {total_alloc} AllocLoad_, "
        f"{len(all_vars)} vars) -> {out_dir}"
    )
    print(f"[{game}] hand-written special cases (in src/core/load_custom.cpp): {', '.join(sorted(set(handwritten_seen)))}")


def main(argv: list[str] | None = None) -> int:
    parser = argparse.ArgumentParser(description="Writes the code that reads the structures of a fastfile.")
    parser.add_argument("game", choices=["cod4", "cod5"])
    parser.add_argument("linker", type=Path, help="folder with the source of linker_pc for this game")
    parser.add_argument("--src", type=Path, default=Path(__file__).resolve().parents[1] / "src", help="source folder of the unlinker")
    args = parser.parse_args(argv)
    if not (args.linker / DB_SAVE).is_file():
        parser.error(f"{args.linker / DB_SAVE} does not exist")

    try:
        generate_game(args.game, args.linker, args.src)
    except TranslateError as exc:
        print(f"TRANSLATE ERROR: {exc}", file=sys.stderr)
        return 1
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
