#!/usr/bin/env python3
"""Valide un fichier d'evenements b42ui (voir PROTOCOL.md) et en donne un resume.

    python3 ui/check_events.py build/events.log [--quiet]

Sortie 0 si le fichier est valide, 1 sinon (erreurs sur stderr).
"""
import re
import sys
from collections import OrderedDict

# nom : (nombre minimal de champs apres le nom, nombre maximal)
SPEC = {
    "hello": (5, 5),
    "group": (1, 1),
    "fn": (1, 1),
    "layout": (1, 40),
    "phase": (1, 1),
    "pre": (2, 2),
    "start": (1, 1),
    "check": (9, 9),
    "inject": (4, 4),
    "fin": (3, 3),
    "ok": (2, 2),
    "ko": (11, 11),
    "cov": (3, 3),
    "skip": (2, 2),
    "done": (3, 3),
}
UNIT = {"start", "check", "inject", "fin", "ok", "ko", "cov", "skip"}
NUMERIC = {
    "check": [1, 2, 4],
    "inject": [2, 3],
    "fin": [1, 2],
    "ok": [1],
    "ko": [2, 8, 9],
    "done": [0, 1, 2],
}
KINDS = {"value", "sanitizer", "crash", "timeout", "compile", "file"}
INJECT = {"malloc", "read", "write"}


def main():
    args = [a for a in sys.argv[1:] if not a.startswith("--")]
    quiet = "--quiet" in sys.argv
    if len(args) != 1:
        print(__doc__, file=sys.stderr)
        return 2
    errors = []
    units = OrderedDict()
    seen = {k: 0 for k in SPEC}
    first = None
    done = None
    layout = "grid"
    with open(args[0], "rb") as f:
        raw = f.read()
    if raw and not raw.endswith(b"\n"):
        errors.append("le fichier ne se termine pas par un saut de ligne (ligne coupee ?)")
    for no, line in enumerate(raw.decode("utf-8", "replace").split("\n"), 1):
        if not line:
            continue
        if len(line.encode()) > 1000:
            errors.append(f"{no}: ligne de plus de 1000 octets")
        fields = line.split("\t")
        name, rest = fields[0], fields[1:]
        if name not in SPEC:
            errors.append(f"{no}: evenement inconnu {name!r}")
            continue
        seen[name] += 1
        lo, hi = SPEC[name]
        if not (lo <= len(rest) <= hi):
            errors.append(f"{no}: {name} attend {lo if lo == hi else f'{lo} a {hi}'} champ(s), {len(rest)} recu(s)")
            continue
        for i in NUMERIC.get(name, []):
            if not re.fullmatch(r"-?\d+", rest[i]):
                errors.append(f"{no}: {name} champ {i + 1} doit etre un nombre, recu {rest[i]!r}")
        for i, v in enumerate(rest):
            if len(v.encode()) > 160 and name not in ("cov",):
                errors.append(f"{no}: {name} champ {i + 1} depasse 160 octets")
        if first is None:
            first = name
            if name != "hello":
                errors.append(f"{no}: le premier evenement doit etre hello, pas {name}")
        if name == "layout":
            if rest[0] not in ("grid", "matrix"):
                errors.append(f"{no}: layout doit etre grid ou matrix")
            layout = rest[0]
        if name == "fn":
            if rest[0] in units:
                errors.append(f"{no}: unite {rest[0]!r} declaree deux fois")
            else:
                units[rest[0]] = {"state": None, "checks": 0, "kind": None, "n": 0}
            if layout == "matrix" and "@" not in rest[0]:
                errors.append(f"{no}: en layout matrix, le nom doit etre ligne@colonne ({rest[0]!r})")
        if name in UNIT:
            u = units.get(rest[0])
            if u is None:
                errors.append(f"{no}: {name} sur l'unite non declaree {rest[0]!r}")
                continue
            if name == "start":
                u["state"] = "run"
            elif name == "check":
                u["checks"] += 1
                if u["state"] is None:
                    errors.append(f"{no}: check avant start pour {rest[0]!r}")
                if int(rest[1]) < 1:
                    errors.append(f"{no}: check n doit etre >= 1")
            elif name == "inject":
                if rest[1] not in INJECT:
                    errors.append(f"{no}: inject kind inconnu {rest[1]!r}")
            elif name == "ok":
                u["state"] = "ok"
            elif name == "skip":
                u["state"] = "skip"
            elif name == "ko":
                u["state"] = "ko"
                u["kind"] = rest[6]
                if rest[6] not in KINDS:
                    errors.append(f"{no}: ko kind inconnu {rest[6]!r}")
                if rest[6] == "sanitizer" and (rest[7] in ("-", "") or int(rest[8]) <= 0):
                    errors.append(f"{no}: ko sanitizer sans ufile / uline")
                if rest[10].count("|") > 1:
                    errors.append(f"{no}: ko msg : une seule barre verticale (titre|explication)")
            elif name == "cov":
                for part in rest[2].split(","):
                    if part and not re.fullmatch(r"\d+=\d+", part):
                        errors.append(f"{no}: cov spec invalide {part!r}")
                        break
        if name == "done":
            done = tuple(int(x) for x in rest)
    if first is None:
        errors.append("fichier vide")
    if done is None:
        errors.append("pas d'evenement done")
    count = {s: sum(1 for u in units.values() if u["state"] == s) for s in ("ok", "ko", "skip", "run", None)}
    undecided = [n for n, u in units.items() if u["state"] in ("run", None)]
    if done is not None and undecided:
        errors.append(f"unites sans resultat definitif a la fin : {', '.join(undecided[:8])}")
    if done is not None and (count["ok"], count["ko"], count["skip"]) != done:
        errors.append(f"done {done} ne correspond pas aux unites : ok {count['ok']}, ko {count['ko']}, skip {count['skip']}")
    if not quiet:
        print(f"{sum(seen.values())} evenements, {len(units)} unites : " + ", ".join(f"{k} {v}" for k, v in seen.items() if v))
        print(f"resultat : ok {count['ok']}, ko {count['ko']}, skip {count['skip']}, sans resultat {len(undecided)}")
        for n, u in units.items():
            if u["state"] == "ko":
                print(f"  KO {n} ({u['kind']})")
    for e in errors:
        print("ERREUR " + e, file=sys.stderr)
    return 1 if errors else 0


if __name__ == "__main__":
    sys.exit(main())
