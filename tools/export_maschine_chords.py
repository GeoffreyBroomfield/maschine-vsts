#!/usr/bin/env python3
"""Export SoulChords banks as Maschine+ User Chords sets (12 chords per JSON)."""

import argparse
import json
import os
import re
import shutil
import subprocess
import uuid
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
DATA = ROOT / "plugins" / "soulchords" / "SoulChordsData.h"
DEFAULT_REMOTE = "/run/media/mmcblk0p1/Native Instruments/Maschine 3/User Chords"


def parse_banks(path: Path):
    banks = []
    bank = None
    chord_re = re.compile(r"\{\s*(\d+)\s*,\s*\{([^}]*)\}\s*\},?\s*(?://\s*(.*))?$")
    for raw in path.read_text(encoding="utf-8", errors="replace").splitlines():
        line = raw.strip()
        if line.startswith("//") and "{" not in line:
            name = line.lstrip("/").strip()
            if name and not name.startswith("kChords"):
                bank = {"name": name, "chords": []}
                banks.append(bank)
            continue
        if bank is None:
            continue
        m = chord_re.search(line)
        if not m or "{" not in line:
            continue
        count = int(m.group(1))
        offsets = [int(x.strip()) for x in m.group(2).split(",") if x.strip()]
        if count > len(offsets):
            raise ValueError(f"chord count {count} exceeds offsets {offsets}")
        name = (m.group(3) or "").strip() or f"Chd {len(bank['chords']) + 1}"
        bank["chords"].append({"name": name, "notes": offsets[:count]})
    return banks


PROGRESSIONS = {
    "Neo Soul": ("Neo Prog", [
        "Cmaj9", "Am9", "Dm9", "G13",
        "Fmaj9", "Em9", "Dm11", "G7#9",
        "Cmaj7#11", "Am11", "Dm9", "G13",
    ]),
    "RnB": ("RnB Prog", [
        "Cmaj9", "Am7", "Dm7", "G11",
        "Fmaj9", "Em7", "Dm7", "G7b9",
        "Cmaj7", "Am9", "Dm9", "G7b9",
    ]),
    "J-Pop": ("JPop Prog", [
        "Fmaj7", "G13", "Em7", "Am7",
        "Fmaj9", "G7sus4", "Em9", "Am9",
        "Dm9", "G13", "Cmaj9", "C6/9",
    ]),
    "Dark": ("Dark Prog", [
        "Cm9", "Abmaj7", "Ebmaj7#11", "Bbmaj7#11",
        "Cm9", "Dm7b5", "G7b9", "Cm11",
        "Cm6", "Fm9", "Abmaj9", "G7#9",
    ]),
}


def set_entry(filename, name, chords):
    while len(chords) < 12:
        chords.append({"name": f"Chd {len(chords) + 1}", "notes": []})
    return {
        "filename": filename,
        "json": {
            "chords": chords[:12],
            "name": name[:10],
            "typeId": "native-instruments-chord-set",
            "uuid": str(uuid.uuid4()),
            "version": "1.0.0",
        },
    }


def make_sets(banks, start_index):
    sets = []
    index = start_index
    for bank in banks:
        chunks = [bank["chords"][i:i + 12] for i in range(0, len(bank["chords"]), 12)]
        labels = ["A", "B", "C", "D"]
        for chunk_index, chunk in enumerate(chunks):
            sets.append(set_entry(f"user_chord_set_{index:02d}.json",
                                  f"{bank['name']} {labels[chunk_index]}", list(chunk)))
            index += 1
    return sets


def make_progression_sets(banks, start_index):
    by_name = {bank["name"]: {c["name"]: c for c in bank["chords"]} for bank in banks}
    sets = []
    index = start_index
    for bank_name, (set_name, names) in PROGRESSIONS.items():
        chords_by_name = by_name.get(bank_name, {})
        chords = []
        for name in names:
            chord = chords_by_name.get(name)
            if chord is None:
                raise ValueError(f"progression chord {name!r} not found in bank {bank_name!r}")
            chords.append(dict(chord))
        sets.append(set_entry(f"user_chord_set_{index:02d}.json", set_name, chords))
        index += 1
    return sets


def executable(name: str):
    found = shutil.which(name)
    if found:
        return found
    if os.name == "nt":
        win_root = Path(os.environ.get("SystemRoot", r"C:\Windows"))
        for sub in ("Sysnative", "System32"):
            win = win_root / sub / "OpenSSH" / f"{name}.exe"
            if win.exists():
                return str(win)
    return name


def upload(sets, out_dir: Path, host: str, remote_dir: str):
    stage = "/tmp/maschine-user-chords"
    ssh = executable("ssh")
    scp = executable("scp")
    subprocess.run([ssh, "-o", "BatchMode=yes", host, f"mkdir -p {stage} && mkdir -p '{remote_dir}'"], check=True)
    for entry in sets:
        local = out_dir / entry["filename"]
        subprocess.run([scp, "-q", "-o", "BatchMode=yes", str(local), f"{host}:{stage}/{entry['filename']}"], check=True)
        remote = f"{remote_dir}/{entry['filename']}"
        subprocess.run([
            ssh, "-o", "BatchMode=yes", host,
            f"mv -f {stage}/{entry['filename']} '{remote}'"
        ], check=True)


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument("--data", type=Path, default=DATA)
    parser.add_argument("--out", type=Path, required=True)
    parser.add_argument("--start-index", type=int, default=None)
    parser.add_argument("--progressions", action="store_true")
    parser.add_argument("--upload", action="store_true")
    parser.add_argument("--host", default="root@192.168.199.1")
    parser.add_argument("--remote-dir", default=DEFAULT_REMOTE)
    args = parser.parse_args()

    banks = parse_banks(args.data)
    if args.progressions:
        start = args.start_index if args.start_index is not None else 10
        sets = make_progression_sets(banks, start)
    else:
        start = args.start_index if args.start_index is not None else 2
        sets = make_sets(banks, start)
    args.out.mkdir(parents=True, exist_ok=True)
    for entry in sets:
        (args.out / entry["filename"]).write_text(json.dumps(entry["json"], indent=4) + "\n", encoding="utf-8")
        print(entry["filename"], entry["json"]["name"], sum(1 for c in entry["json"]["chords"] if c["notes"]), "chords")
    if args.upload:
        upload(sets, args.out, args.host, args.remote_dir)
        print(f"uploaded {len(sets)} sets to {args.remote_dir}")


if __name__ == "__main__":
    main()
