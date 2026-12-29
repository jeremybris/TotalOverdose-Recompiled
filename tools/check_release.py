"""Checks a Windows release zip: every Visual C++ runtime DLL that a program in it imports, directly or through another
DLL, must be in that program's own folder. A PC with Visual Studio hides a missing one.
usage: python tools/check_release.py <zip>"""
import re, struct, sys, zipfile

RUNTIME = re.compile(r'(msvcp|vcruntime|concrt|vccorlib|vcomp|vcamp)\d+\w*\.dll$', re.I)


def imports(d):
    pe = struct.unpack_from('<I', d, 60)[0]
    count, opt_size = struct.unpack_from('<H', d, pe + 6)[0], struct.unpack_from('<H', d, pe + 20)[0]
    opt = pe + 24
    dirs = opt + (112 if struct.unpack_from('<H', d, opt)[0] == 0x20B else 96)
    sections = [struct.unpack_from('<4I', d, opt + opt_size + 40 * i + 8) for i in range(count)]

    def at(rva):
        return next(rva - va + raw for size, va, raw_size, raw in sections if va <= rva < va + max(size, raw_size))

    names = []
    for index, step, field in ((1, 20, 12), (13, 32, 4)):  # imports, delayed imports
        rva = struct.unpack_from('<I', d, dirs + 8 * index)[0]
        if not rva:
            continue
        entry = at(rva)
        while name := struct.unpack_from('<I', d, entry + field)[0]:
            start = at(name)
            names.append(d[start:d.index(b'\0', start)].decode())
            entry += step
    return names


def main():
    missing, programs = [], 0
    with zipfile.ZipFile(sys.argv[1]) as z:
        files = {n.lower(): n for n in z.namelist()}
        needs = {n: [i.lower() for i in imports(z.read(real))] for n, real in files.items() if n.endswith(('.exe', '.dll'))}
    for program in (n for n in needs if n.endswith('.exe')):
        programs += 1
        folder = program.rpartition('/')[0]
        todo, seen = [program], set()
        while todo:
            user = todo.pop()
            for dll in needs[user]:
                path = f'{folder}/{dll}' if folder else dll
                if path in seen:
                    continue
                seen.add(path)
                if path in needs:
                    todo.append(path)
                elif RUNTIME.match(dll):
                    missing.append(f'{path} is missing: {user} needs it')
    print('\n'.join(missing) or f'runtime DLLs: all there for {programs} programs')
    sys.exit(bool(missing) or not programs)


main()
