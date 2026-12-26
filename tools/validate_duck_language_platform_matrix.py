#!/usr/bin/env python3
"""Validate the Duck subsystem language matrix; do not infer support from labels."""
from __future__ import annotations
import argparse, json, sys
from pathlib import Path
LANGUAGES={"Reaper","Assembly","C","Rust","C++","Pytyliki","Python","TypeScript","QML","C#","Lua","GLSL","Odin","Dart","Zig"}
ALIASES={"C11":"C","C17":"C","C++17":"C++","C++20":"C++"}
ZONES={"boot","kernel","driver","userspace","desktop","host-tooling"}
PROMOTIONS={"architecture_mapping_only":set(),"source_present":{"source"},"build_verified":{"source","build"},"adapter_conformant":{"source","build","tests"},"target_tested":{"source","build","tests"},"release_verified":{"source","build","tests"}}
def confined_file(root:Path,value:str)->Path:
 p=Path(value)
 if not value or p.is_absolute() or ".." in p.parts: raise ValueError(f"unsafe evidence path: {value!r}")
 base=root.resolve();candidate=(base/p).resolve()
 try:candidate.relative_to(base)
 except ValueError as exc:raise ValueError(f"path escapes repository: {value!r}") from exc
 if not candidate.is_file():raise ValueError(f"evidence file does not exist: {value}")
 return candidate
def validate(root:Path)->list[str]:
 errors=[];path=root/"catalogs/duck-language-platform.v1.json"
 try:data=json.loads(path.read_text(encoding="utf-8"))
 except (OSError,UnicodeError,json.JSONDecodeError) as exc:return [f"cannot read catalog: {exc}"]
 if data.get("schema")!="duck.language-platform-matrix.v1":errors.append("unexpected schema")
 if (data.get("operating_system"),data.get("desktop"))!=("Duck","Mora"):errors.append("product identity must remain Duck / Mora")
 if data.get("canonical_policy_language")!="Reaper":errors.append("Reaper must remain canonical policy language")
 if data.get("native_mechanism_owner")!="Pytyliki":errors.append("Pytyliki must remain native mechanism owner")
 if data.get("matrix_maturity")!="architecture_mapping_only":errors.append("catalog maturity cannot be promoted by mapping alone")
 names={x.get("name") for x in data.get("languages",[]) if isinstance(x,dict)}
 if names!=LANGUAGES:errors.append("language inventory mismatch")
 rows=data.get("subsystems",[])
 if len(rows)!=44:errors.append(f"expected 44 mappings, got {len(rows)}")
 seen=set()
 for i,row in enumerate(rows):
  pfx=f"subsystems[{i}]"
  if not isinstance(row,dict):errors.append(f"{pfx} must be an object");continue
  rid=row.get("id")
  if not isinstance(rid,str) or not rid or rid in seen:errors.append(f"{pfx} has missing/duplicate id")
  seen.add(rid)
  if row.get("execution_zone") not in ZONES:errors.append(f"{pfx} has unknown zone")
  values=[row.get("primary_language"),*row.get("secondary_languages",[])]
  if any(ALIASES.get(x,x) not in LANGUAGES for x in values):errors.append(f"{pfx} references unknown language")
  maturity=row.get("maturity");required=PROMOTIONS.get(maturity)
  if required is None:errors.append(f"{pfx} has unknown maturity");continue
  ev=row.get("evidence",{})
  for kind in ("source","build","tests"):
   if not isinstance(ev.get(kind,[]),list):errors.append(f"{pfx} evidence {kind} must be a list")
  for kind in required:
   paths=ev.get(kind,[])
   if not isinstance(paths,list) or not paths:errors.append(f"{pfx} promoted without {kind} evidence");continue
   for item in paths:
    try:confined_file(root,item)
    except ValueError as exc:errors.append(f"{pfx}: {exc}")
 policy=data.get("support_policy",{})
 if policy.get("default_mode")!="inspect_only":errors.append("default admission must be inspect_only")
 if policy.get("firmware_dynamic_execution") is not False:errors.append("firmware dynamic execution must stay disabled")
 if policy.get("catalogue_entry_is_support_evidence") is not False:errors.append("catalog entry is not support evidence")
 if policy.get("hardware_claim_requires_target_specific_boot_and_device_tests") is not True:errors.append("hardware claim evidence gate missing")
 return errors
def main()->int:
 parser=argparse.ArgumentParser(description=__doc__);parser.add_argument("--root",type=Path,default=Path(__file__).resolve().parents[1]);parser.add_argument("--check",action="store_true");args=parser.parse_args()
 errors=validate(args.root.resolve())
 if errors:
  for item in errors:print("ERROR: "+item,file=sys.stderr)
  return 1
 print("DUCK LANGUAGE PLATFORM MATRIX PASS (44 mappings; 15 languages; no support claims promoted)");return 0
if __name__=="__main__":raise SystemExit(main())
