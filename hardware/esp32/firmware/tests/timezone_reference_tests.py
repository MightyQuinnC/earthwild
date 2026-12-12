"""Independent timezone offset check against the host's IANA zoneinfo database."""
from datetime import datetime, timezone
from pathlib import Path
import random
import subprocess
import sys
from zoneinfo import ZoneInfo

zones=["Etc/UTC","America/Los_Angeles","America/Denver","America/Chicago","America/New_York","America/Phoenix","Pacific/Honolulu","Europe/London","Europe/Paris","Asia/Kolkata","Asia/Shanghai","Asia/Tokyo","Australia/Sydney","Pacific/Auckland","America/Anchorage","America/Halifax"]
rng=random.Random(5411)
rows=[]
for _ in range(6000):
    year=rng.randrange(2000,2100)
    utc=int(datetime(year,rng.randrange(1,13),rng.randrange(1,29),rng.randrange(24),rng.randrange(60),rng.randrange(60),tzinfo=timezone.utc).timestamp())
    zone=rng.randrange(len(zones));rows.append((utc,zone))
for zone in range(len(zones)):
    for month,day,hour in [(3,8,10),(11,1,9),(3,29,1),(10,25,1),(10,3,16),(4,4,16),(9,26,14),(4,4,14)]:
        edge=int(datetime(2026,month,day,hour,tzinfo=timezone.utc).timestamp())
        for delta in [-60,-1,0,1,60]:rows.append((edge+delta,zone))
result=subprocess.run([sys.argv[1],"--offsets"],input="".join(f"{utc} {zone}\n" for utc,zone in rows),text=True,capture_output=True,check=True)
values=[int(line) for line in result.stdout.splitlines()]
assert len(values)==len(rows)
for (utc,zone),value in zip(rows,values):
    expected=int(datetime.fromtimestamp(utc,timezone.utc).astimezone(ZoneInfo(zones[zone])).utcoffset().total_seconds()//60)
    assert value==expected,(utc,zones[zone],value,expected)
print(f"Timezone reference: {len(rows)} IANA offset samples passed")
