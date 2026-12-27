"""apinames.py - list GUICy's public names and flag the ones that break the gy_noun_verb pattern.

    python -I tools/apinames.py            the flagged names, one a line, with the reason
    python -I tools/apinames.py --all      every public name
    python -I tools/apinames.py --aliases  the deprecated aliases (old -> new) and a check that each new name exists

The review itself (what is renamed, what is kept) is a person's call: see the 1.0 API review.
"""
import os
import re
import sys

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
VERBS_FIRST = ('get', 'set', 'push', 'pop', 'allow', 'is', 'has', 'make', 'do')
JOINED = ('menubar', 'splitn', 'textdoc', 'textbox')


def public(src):
    return src[:src.find('#ifdef GUICY_IMPLEMENTATION')]


def names(h):
    return sorted(set(re.findall(r'\b(gy_[a-z0-9_]+)\s*\(', h)))


def aliases(h):
    return dict(re.findall(r'^#define (gy_[a-z0-9_]+) (gy_[a-z0-9_]+)\s*$', h, re.M))


def flag(n):
    w = n[3:].split('_')
    if w[0] in VERBS_FIRST:
        return 'verb before noun'
    if any(j in w for j in JOINED):
        return 'words joined without _'
    if re.search(r'[a-z][0-9]$', w[-1]):
        return 'a number as a word'
    if w[-1] in ('owned', 'int', 'float'):
        return 'not a verb or the _i rule'
    return None


def main(argv):
    h = public(open(os.path.join(ROOT, 'guicy.h'), encoding='utf-8').read())
    ns, al = names(h), aliases(h)
    if '--all' in argv:
        print('\n'.join(ns)); print('%d names' % len(ns)); return 0
    if '--aliases' in argv:
        bad = 0
        for o, n in sorted(al.items()):
            ok = n in ns
            bad += not ok
            print('%-24s -> %s%s' % (o, n, '' if ok else '  (MISSING)'))
        return 1 if bad else 0
    k = 0
    for n in ns:
        r = flag(n)
        if r and n not in al:
            print('%-28s %s' % (n, r)); k += 1
    print('%d of %d names flagged' % (k, len(ns)))
    return 0


if __name__ == '__main__':
    sys.exit(main(sys.argv[1:]))
