#!/usr/bin/env python3
"""Finds calls that only worked because of leftovers in PS1 registers: too few arguments, or using the result of a
function that returns nothing. Every C file declares things its own way, so the compiler can't see these."""
import glob, json, os, re, subprocess, sys, collections, concurrent.futures as cf
ROOT = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
def ast(f):
    r = subprocess.run(['clang', '-m32', '-std=gnu89', '-w', '-ferror-limit=0', '-fno-builtin', '-I' + ROOT + '/include', '-Xclang', '-ast-dump=json', '-fsyntax-only', f], capture_output=True, text=True)
    t = json.loads(r.stdout)
    defs, calls = {}, []
    line = [0]
    def ret(t): return t.split('(')[0].strip()
    def walk(n, parent, fn, used):
        if not isinstance(n, dict): return
        l = (n.get('range', {}).get('begin', {}) or {}).get('line') or (n.get('loc') or {}).get('line')
        if l: line[0] = l
        k = n.get('kind')
        inner = [x for x in n.get('inner', []) if isinstance(x, dict)]
        if k == 'FunctionDecl' and any(x.get('kind') == 'CompoundStmt' for x in inner):
            ps = [x['type']['qualType'] for x in inner if x.get('kind') == 'ParmVarDecl']
            hasret = '"ReturnStmt"' in json.dumps(n) and any(x.get('inner') for x in find(n, 'ReturnStmt'))
            defs[n['name']] = (ret(n['type']['qualType']), ps, hasret, n.get('storageClass') == 'static')
            fn = n['name']
        if k == 'CallExpr':
            c = inner[0]
            while c.get('inner') and c.get('kind') != 'DeclRefExpr': c = c['inner'][0]
            nm = c.get('referencedDecl', {}).get('name') if c.get('kind') == 'DeclRefExpr' else None
            if nm: calls.append((nm, [x.get('type', {}).get('qualType') for x in inner[1:]], used, n['type']['qualType'], fn, line[0]))
        for i, x in enumerate(inner):
            u = True
            if k == 'CompoundStmt': u = False
            elif k in ('IfStmt', 'WhileStmt'): u = i == 0
            elif k in ('ForStmt',): u = False
            elif k == 'DoStmt': u = i == 1
            elif k in ('LabelStmt', 'CaseStmt', 'DefaultStmt'): u = False
            elif k == 'BinaryOperator' and n.get('opcode') == ',' and i == 0: u = False
            elif k in ('ParenExpr', 'ConditionalOperator') or (k == 'BinaryOperator' and n.get('opcode') == ','): u = used
            elif k == 'CStyleCastExpr' and n['type']['qualType'] == 'void': u = False
            walk(x, n, fn, u)
    def find(n, kind):
        for x in n.get('inner', []):
            if isinstance(x, dict):
                if x.get('kind') == kind: yield x
                yield from find(x, kind)
    walk(t, None, None, False)
    return f, defs, calls
if __name__ == '__main__':
    sets = {'main': glob.glob(ROOT + '/src/matched/*.c'), 'memory': glob.glob(ROOT + '/src/ovl_memory/*.c'), 'fmv': glob.glob(ROOT + '/src/ovl_fmv/*.c')}
    names = {}
    for f in ('names.txt', 'names_memory.txt', 'names_fmv.txt'):
        for l in open(os.path.join(ROOT, f)):
            p = l.split()
            if l[0] != '#' and len(p) > 1: names.setdefault(p[0], p[1])
    res = {}
    with cf.ThreadPoolExecutor(2) as ex:
        for k, v in sets.items(): res[k] = list(ex.map(ast, sorted(v)))
    maind = {}
    lib = collections.defaultdict(collections.Counter)
    for k in res:
        d = dict(maind)
        for f, defs, calls in res[k]:
            for n, x in defs.items(): d[n] = x
        if k == 'main': maind = d
        for f, defs, calls in res[k]:
            for nm, args, used, rt, fn, line in calls:
                x = defs.get(nm) or d.get(nm)
                w = '%s:%s (%s) %s' % (os.path.relpath(f, ROOT), line, names.get(fn, fn), names.get(nm, nm))
                if not x:
                    lib[nm][(len(args), used, rt)] += 1; continue
                r, ps, hr, st = x
                if len(args) != len(ps) and not (ps == [] and args == []): print('ARGS', w, 'passes', len(args), 'takes', len(ps))
                if used and not hr: print('RETURN', w, 'used but', names.get(nm, nm), 'returns nothing')
                for a, p in zip(args, ps):
                    if ('*' in p) == False and ('long long' in p or 'double' in p) != ('long long' in str(a) or 'double' in str(a)): print('TYPE', w, a, p)
    if '-l' in sys.argv:
        for n, c in sorted(lib.items()): print(n, names.get(n, ''), dict(c))
