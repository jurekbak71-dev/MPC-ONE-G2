#!/usr/bin/env python3
"""Download only selected licensed one-shot recordings; verify each Git blob."""
import concurrent.futures, hashlib, json, pathlib, sys, urllib.request, time
root=pathlib.Path(sys.argv[1])
rows=json.loads((pathlib.Path(__file__).parent/'extra_samples.json').read_text())
def fetch(row):
    if row['folder']!='blue': return
    dst=root/row['path']; dst.parent.mkdir(parents=True,exist_ok=True)
    def verified(data): return hashlib.sha1(f'blob {len(data)}\0'.encode()+data).hexdigest()==row['sha']
    if dst.exists() and verified(dst.read_bytes()): return
    url=f"https://raw.githubusercontent.com/{row['repo']}/{row['ref']}/{row['path']}"
    for i in range(3):
        try:
            with urllib.request.urlopen(url,timeout=60) as r: data=r.read()
            if not verified(data): raise ValueError(f'SHA mismatch {row["path"]}')
            dst.write_bytes(data); return
        except Exception:
            if i==2: raise
            time.sleep(i+1)
with concurrent.futures.ThreadPoolExecutor(max_workers=8) as pool:
    list(pool.map(fetch,rows))
print('Selected Blue/Black source recordings verified')
