"""Prepare a private copy of an existing Fabric Loom cache for SnowAC. No accounts or mods."""
import argparse
import hashlib
from pathlib import Path
import shutil
import tempfile
import urllib.request
import json

ROOT = Path(__file__).resolve().parents[3]


def prepare(cache, dest):
    loom = cache / "fabric-loom"
    index = loom / "assets/indexes/1.21.11-29.json"
    files = {p.name: p for p in (cache / "modules-2/files-2.1").rglob("*.jar")}
    files["minecraft-1.21.11-client.jar"] = loom / "1.21.11/minecraft-client.jar"
    locks = ROOT / "SnowAC-Container/examples/minecraft/jars.sha256"
    rows = locks.read_text().splitlines()
    rows.extend(locks.with_name("loader-0.19.5.sha256").read_text().splitlines())
    for row in rows:
        expected, name = row.split()
        filename = Path(name).name
        for version in ("3.3.3", "1.0.37"):
            filename = filename.replace("-natives-linux-" + version, "-" + version + "-natives-linux")
        src = files.get(filename)
        if src:
            data = src.read_bytes()
        elif name.startswith("net/fabricmc/"):
            with urllib.request.urlopen("https://maven.fabricmc.net/" + name, timeout=30) as response:
                data = response.read()
        else:
            raise SystemExit("Biblioteca ausente no cache: " + filename)
        if hashlib.sha256(data).hexdigest() != expected:
            raise SystemExit("Biblioteca divergente: " + filename)
        target = dest / "libraries" / name
        target.parent.mkdir(exist_ok=True, parents=True)
        target.write_bytes(data)
    (dest / "assets/indexes").mkdir(parents=True)
    shutil.copyfile(index, dest / "assets/indexes/29.json")
    for item in json.loads(index.read_bytes())["objects"].values():
        digest = item["hash"]
        if len(digest) != 40 or not all(c in "0123456789abcdef" for c in digest):
            raise SystemExit("Hash de recurso inválido")
        path = Path("assets/objects") / digest[:2] / digest
        target = dest / path
        if target.exists():
            continue
        data = (loom / path).read_bytes()
        if hashlib.sha1(data).hexdigest() != digest:
            raise SystemExit("Recurso divergente: " + digest)
        target.parent.mkdir(exist_ok=True, parents=True)
        target.write_bytes(data)


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("caches", type=Path)
    parser.add_argument("dest", type=Path)
    args = parser.parse_args()
    if args.dest.exists():
        parser.error("Escolha uma pasta de destino nova.")
    args.dest.parent.mkdir(parents=True, exist_ok=True)
    with tempfile.TemporaryDirectory(dir=args.dest.parent) as tmp:
        stage = Path(tmp) / "cache"
        prepare(args.caches, stage)
        stage.rename(args.dest)
    print("Cache verificado em", args.dest)
