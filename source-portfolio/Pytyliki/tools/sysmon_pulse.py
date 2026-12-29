"""Read-only Linux /proc telemetry for CPU, memory and interrupt activity."""
from __future__ import annotations
import argparse
import json
import sys
from pathlib import Path
from typing import Mapping

def parse_cpu_ticks(text: str) -> tuple[int, int]:
    for line in text.splitlines():
        fields=line.split()
        if fields and fields[0]=="cpu":
            if len(fields)<5: raise ValueError("aggregate CPU row must contain four counters")
            try: counters=[int(v,10) for v in fields[1:]]
            except ValueError as error: raise ValueError("CPU counters must be integers") from error
            if any(v<0 for v in counters): raise ValueError("CPU counters must be non-negative")
            total=sum(counters); idle=counters[3]+(counters[4] if len(counters)>4 else 0)
            if idle>total: raise ValueError("idle ticks exceed total ticks")
            return total,idle
    raise ValueError("aggregate CPU row 'cpu' was not found")

def cpu_usage_percent(before: tuple[int,int], after: tuple[int,int]) -> float | None:
    if len(before)!=2 or len(after)!=2: raise ValueError("CPU snapshots must be (total,idle)")
    total=after[0]-before[0]; idle=after[1]-before[1]
    if total<=0 or idle<0 or idle>total: return None
    return (total-idle)*100.0/total

def parse_meminfo(text: str) -> dict[str,int]:
    required=("MemTotal","MemAvailable","SwapTotal","SwapFree"); values={}
    for line in text.splitlines():
        if ":" not in line: continue
        key,raw=line.split(":",1)
        if key not in required: continue
        if key in values: raise ValueError(f"duplicate memory field: {key}")
        parts=raw.split()
        if not parts: raise ValueError(f"memory field has no value: {key}")
        try: amount=int(parts[0],10)
        except ValueError as error: raise ValueError(f"invalid memory value: {key}") from error
        if amount<0: raise ValueError(f"negative memory value: {key}")
        unit=parts[1] if len(parts)>1 else "B"
        if unit=="kB": amount*=1024
        elif unit not in {"B","bytes"}: raise ValueError(f"unsupported memory unit: {unit}")
        values[key]=amount
    missing=[key for key in required if key not in values]
    if missing: raise ValueError("missing memory fields: "+", ".join(missing))
    if values["MemAvailable"]>values["MemTotal"]: raise ValueError("MemAvailable exceeds MemTotal")
    if values["SwapFree"]>values["SwapTotal"]: raise ValueError("SwapFree exceeds SwapTotal")
    return values

def parse_interrupts(text: str) -> dict[str,int]:
    result={}
    for line in text.splitlines():
        if ":" not in line: continue
        key,payload=line.split(":",1); key=key.strip()
        if not key: continue
        total=0; seen=False
        for token in payload.split():
            try: value=int(token,10)
            except ValueError: break
            if value<0: raise ValueError(f"negative interrupt count: {key}")
            total+=value; seen=True
        if seen:
            if key in result: raise ValueError(f"duplicate interrupt row: {key}")
            result[key]=total
    return result

def collect_snapshot(proc_root: str | Path=Path("/proc")) -> dict[str,object]:
    root=Path(proc_root)
    cpu=parse_cpu_ticks((root/"stat").read_text(encoding="ascii"))
    memory=parse_meminfo((root/"meminfo").read_text(encoding="ascii"))
    interrupts=parse_interrupts((root/"interrupts").read_text(encoding="ascii"))
    return {"schema":"pytyliki.sysmon-pulse.v1","cpu_ticks":list(cpu),
            "memory_bytes":memory,"interrupts":interrupts,
            "interrupt_total":sum(interrupts.values())}

def _format_bytes(value: int) -> str:
    amount=float(value)
    for unit in ("B","KiB","MiB","GiB","TiB"):
        if amount<1024.0 or unit=="TiB": return f"{amount:.1f} {unit}"
        amount/=1024.0
    return f"{amount:.1f} TiB"

def render_snapshot(snapshot: Mapping[str,object], *, color: bool=False) -> str:
    memory=snapshot.get("memory_bytes")
    if not isinstance(memory,Mapping): raise ValueError("memory_bytes must be an object")
    total=int(memory["MemTotal"]); available=int(memory["MemAvailable"])
    swap_total=int(memory["SwapTotal"]); swap_free=int(memory["SwapFree"])
    if min(total,available,swap_total,swap_free)<0 or available>total or swap_free>swap_total:
        raise ValueError("memory counters are inconsistent")
    ticks=snapshot.get("cpu_ticks",[])
    if not isinstance(ticks,(list,tuple)) or len(ticks)!=2: raise ValueError("cpu_ticks must contain total and idle")
    return "\n".join([
        "Pytyliki Sysmon Pulse",
        "CPU usage: n/a (single snapshot; take a second sample to calculate a delta)",
        f"RAM used: {_format_bytes(total-available)} / {_format_bytes(total)}",
        f"Swap used: {_format_bytes(swap_total-swap_free)} / {_format_bytes(swap_total)}",
        f"Interrupts: {int(snapshot.get('interrupt_total',0)):,}",
        f"CPU ticks: total={int(ticks[0]):,} idle={int(ticks[1]):,}",
    ])

def main(argv: list[str] | None=None) -> int:
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--proc-root",type=Path,default=Path("/proc"))
    parser.add_argument("--json",action="store_true")
    parser.add_argument("--no-color",action="store_true")
    args=parser.parse_args(argv)
    try: snapshot=collect_snapshot(args.proc_root)
    except (OSError,UnicodeError,ValueError) as error:
        print(f"sysmon-pulse: {error}",file=sys.stderr); return 2
    print(json.dumps(snapshot,ensure_ascii=False,sort_keys=True,indent=2) if args.json
          else render_snapshot(snapshot,color=not args.no_color))
    return 0

if __name__=="__main__": raise SystemExit(main())
