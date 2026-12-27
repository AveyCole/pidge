"""Prepare a new community install. No credentials are sent anywhere."""
from pathlib import Path
import argparse, re, secrets, zipfile
parser=argparse.ArgumentParser()
parser.add_argument("host",help="DNS name only. No scheme, paths or port.")
parser.add_argument("target",choices=["roku","vita","wii","3ds","dsi","kindle","apple"])
parser.add_argument("--out",type=Path,default=Path("dist"))
args=parser.parse_args()
if not re.fullmatch(r"[A-Za-z0-9-]+(?:[.][A-Za-z0-9-]+)+",args.host) or len(args.host)>120:
    parser.error("Enter a DNS name up to 120 characters.")
out=args.out/args.target
out.mkdir(parents=True,exist_ok=False)
if args.target=="roku":
    with zipfile.ZipFile(out/"Pidge-Roku.zip","x",8) as z:
        for p in Path("roku").rglob("*"):
            if p.is_file() and p.name!="host.txt" and p.suffix in (".brs",".xml",".png",""):
                z.write(p,p.relative_to("roku"))
        z.writestr("host.txt",args.host)
elif args.target in ("apple","kindle"):
    source=Path("Apple" if args.target=="apple" else "pidgepaper.koplugin")
    for p in source.rglob("*"):
        if not p.is_file() or any(x.startswith(".") for x in p.parts):continue
        f=out/p
        f.parent.mkdir(parents=True,exist_ok=True)
        f.write_bytes(p.read_bytes().replace(b"pidge.example.invalid",args.host.encode("ascii")))
else:
    cfg=out/{"wii":"apps/PidgeCommunity","3ds":"3ds/PidgeCommunity","vita":"PidgeCommunity","dsi":"."}[args.target]
    cfg.mkdir(parents=True,exist_ok=True)
    (cfg/("pidge-host.txt" if args.target=="dsi" else "host.txt")).write_text(args.host,encoding="ascii")
    if args.target=="wii":(cfg/"friends.dat").write_bytes(secrets.token_bytes(64))
    if args.target=="dsi":(cfg/"pidge-public.key").write_bytes(secrets.token_hex(32).encode()+secrets.token_bytes(64))
print("Prepared",out,"for",args.host)
print("Keep device files private. Keep existing device folders when updating.")
