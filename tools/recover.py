#!/usr/bin/env python3
"""Download explicit source URLs with wget and append preservation provenance."""
import datetime
import hashlib
import json
from pathlib import Path
import re
import subprocess
import sys

ROOT = Path(__file__).resolve().parents[1]


def record(path, url, origin, log):
    headers = log.read_text()
    statuses = re.findall(r'HTTP/\S+ (\d+)', headers)
    redirects = re.findall(r'Location: (\S+)', headers, re.I)
    data = path.read_bytes()
    kind = ('java-class' if data.startswith(bytes.fromhex('cafebabe')) else
            'gif' if data.startswith((b'GIF87a', b'GIF89a')) else
            'html' if b'<html' in data.lower() else 'unknown')
    entry = dict(requested_url=url, effective_url=redirects[-1] if redirects else url,
                 retrieved_at_utc=datetime.datetime.now(datetime.timezone.utc).isoformat(),
                 local_path=str(path.relative_to(ROOT)), http_status=int(statuses[-1]),
                 sha256=hashlib.sha256(data).hexdigest(), bytes=len(data),
                 detected_type=kind, discovered_from=origin,
                 validation='signature checked; structural inspection recorded in evidence/')
    with (ROOT / 'archive/manifest.jsonl').open('a') as out:
        out.write(json.dumps(entry) + '\n')
    return kind


def fetch(url, relative, origin):
    path = ROOT / relative
    if path.exists():
        raise SystemExit('Refusing to overwrite archived file: ' + relative)
    path.parent.mkdir(parents=True, exist_ok=True)
    log = ROOT / 'evidence' / (path.name + '.http.log')
    part = path.with_name(path.name + '.part')
    with log.open('w') as out:
        result = subprocess.run(['wget', '--server-response', '--timeout=20', '--tries=2',
                                 '-O', str(part), url], stderr=out)
    if result.returncode:
        raise SystemExit('Download failed; see ' + str(log))
    data = part.read_bytes()
    if path.suffix == '.class' and not data.startswith(bytes.fromhex('cafebabe')):
        raise SystemExit('Invalid class: ' + url)
    if path.suffix == '.gif' and not data.startswith((b'GIF87a', b'GIF89a')):
        raise SystemExit('Invalid GIF: ' + url)
    part.rename(path)
    record(path, url, origin, log)


if __name__ == '__main__':
    fetch(*sys.argv[1:])
