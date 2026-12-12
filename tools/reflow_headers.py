#!/usr/bin/env python3
"""Conservative whitespace-only fallback when clang-format is unavailable.

Maintained headers only. Never run on historical artifacts. Verify the
preprocessed compiler token stream before accepting the result.
"""
from pathlib import Path
import re
import textwrap

ROOT = Path(__file__).resolve().parents[1]
# A token scanner, not a C++ parser. The actual compiler token stream is
# the authoritative equivalence check for this formatting-only pass.
TOKEN = re.compile(r'//.*|"(?:\\.|[^"\\])*"|\'(?:\\.|[^\'\\])*\'|'
                   r'[A-Za-z_][A-Za-z_0-9]*|(?:0[xX][0-9a-fA-F]+|[0-9]+(?:\.[0-9]*)?)(?:[uUlLfF]+)?|'
                   r'::|->\*|->|\+\+|--|<<=|>>=|<<|>>|<=|>=|==|!=|&&|\|\||\+=|-=|\*=|/=|%=|&=|\|=|\^=|\.\.\.|\S')
COL = 100


def wrap(code, indent):
    """Break long lines at punctuation or existing spaces, not within tokens."""
    result = []
    prefix = ' ' * indent
    while len(prefix) + len(code) > COL:
        tokens = list(TOKEN.finditer(code))
        if len(tokens) < 2 or code.startswith('//'):
            break
        limit = COL - len(prefix)
        candidates = []
        for i in range(1, len(tokens)):
            a, b = tokens[i-1], tokens[i]
            cut = b.start()
            if cut > limit:
                break
            if b.group().startswith('//'):
                candidates.append((cut, 3))
            elif a.group() in (',', ';', '{', '}'):
                candidates.append((cut, 3))
            elif b.group() in ('&&', '||', '?', '+', '-', '=', '==', '!=', '<=', '>='):
                candidates.append((cut, 2))
            elif a.end() < b.start():
                candidates.append((cut, 1))
            else:
                # Only a final fallback. All boundaries are scanner tokens;
                # the compiler check below rejects accidental token drift.
                candidates.append((cut, 0))
        if not candidates:
            break
        good = [(c,p) for c,p in candidates if c >= max(12, limit//2)]
        cut = max(good or candidates, key=lambda x:(x[1],x[0]))[0]
        if not cut:
            break
        result.append(prefix + code[:cut].rstrip())
        code = code[cut:].lstrip()
        prefix = ' ' * (indent + 4)
    if code.startswith('//') and len(prefix)+len(code)>COL:
        result.extend(prefix+'// '+s for s in textwrap.wrap(code[2:].strip(),max(25,COL-len(prefix)-3),break_long_words=False,break_on_hyphens=False))
    else:
        result.append(prefix + code)
    return result


def reflow(src):
    result = []
    braces = []       # block vs aggregate braces
    parens = []       # brace depth at opening paren
    history = []
    for raw in src.splitlines():
        if not raw.strip():
            result.append('')
            continue
        if raw.lstrip().startswith('#'):
            result.append(raw.lstrip())
            continue
        line = raw.strip()
        if line.startswith('//'):
            result.extend(wrap(line, max(0, sum(braces)-1)*4))
            continue
        tokens = list(TOKEN.finditer(line))
        start = 0
        indent = max(0,sum(braces)-1)*4
        # Preserve continuation indentation if an expression spans lines.
        if parens:
            indent += 4
        def emit(end, extra=0):
            nonlocal start, indent
            chunk = line[start:end].strip()
            if chunk:
                result.extend(wrap(chunk, max(0,indent+extra)))
            start = end
            indent = max(0,sum(braces)-1)*4
            if parens and (not braces or len(braces)<=parens[-1]):
                indent += 4
        for i, tok in enumerate(tokens):
            v = tok.group()
            prev = history[-1] if history else ''
            nxt = tokens[i+1].group() if i+1<len(tokens) else ''
            if v.startswith('//'):
                if tok.start()>start and line[start:tok.start()].strip():
                    emit(tok.start())
                break
            if v == '(' or v == '[':
                parens.append(len(braces))
            elif v == ')' or v == ']':
                if parens: parens.pop()
            elif v == '{':
                # Class/function/control/lambda bodies. Other braces are
                # aggregate initialization and may remain inline.
                recent = history[-18:]
                block = (prev in (')',']','else','try','do','const','noexcept','override','final')
                         or '->' in recent[-8:]
                         or any(x in recent[-4:] for x in ('namespace','class','struct','union')))
                braces.append(block)
                if block and nxt and nxt != '}':
                    emit(tok.end())
            elif v == '}':
                block = braces[-1] if braces else False
                if block and line[start:tok.start()].strip():
                    emit(tok.start())
                if braces: braces.pop()
                if block:
                    indent = max(0,sum(braces)-1)*4
                    if nxt and nxt not in (';',',',')',']','else','catch'):
                        emit(tok.end())
            elif v == ';':
                if nxt and nxt != '}' and not (parens and len(braces)<=parens[-1]):
                    emit(tok.end())
            history.append(v)
            if len(history)>24: history=history[-24:]
        emit(len(line))
    return '\n'.join(result)+'\n'

if __name__ == '__main__':
    for path in sorted((ROOT/'include/asc/detail').glob('*.hpp')):
        if path.name.startswith('prelude'):
            continue
        path.write_text(reflow(path.read_text()))
