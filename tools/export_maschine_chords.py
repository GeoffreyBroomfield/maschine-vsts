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


def make_sets(banks, start_index):
    sets = []
    index = start_index
    for bank in banks:
        chunks = [bank["chords"][i:i + 12] for i in range(0, len(bank["chords"]), 12)]
        labels = ["A", "B", "C", "D"]
        for chunk_index, chunk in enumerate(chunks):
            chords = []
            for i in range(12):
                if i < len(chunk):
                    chords.append(chunk[i])
                else:
                    chords.append({"name": f"Chd {i + 1}", "notes": []})
            set_name = f"{bank['name']} {labels[chunk_index]}"
            sets.append({
                "filename": f"user_chord_set_{index:02d}.json",
                "json": {
                    "chords": chords,
                    "name": set_name[:10],
                    "typeId": "native-instruments-chord-set",
                    "uuid": str(uuid.uuid4()),
                    "version": "1.0.0",
                },
            })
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
    parser.add_argument("--start-index", type=int, default=2)
    parser.add_argument("--upload", action="store_true")
    parser.add_argument("--host", default="root@192.168.199.1")
    parser.add_argument("--remote-dir", default=DEFAULT_REMOTE)
    args = parser.parse_args()

    banks = parse_banks(args.data)
    sets = make_sets(banks, args.start_index)
    args.out.mkdir(parents=True, exist_ok=True)
    for entry in sets:
        (args.out / entry["filename"]).write_text(json.dumps(entry["json"], indent=4) + "\n", encoding="utf-8")
        print(entry["filename"], entry["json"]["name"], sum(1 for c in entry["json"]["chords"] if c["notes"]), "chords")
    if args.upload:
        upload(sets, args.out, args.host, args.remote_dir)
        print(f"uploaded {len(sets)} sets to {args.remote_dir}")


if __name__ == "__main__":
    main()
