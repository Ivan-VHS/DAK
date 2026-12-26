"""Command-line interface for LCO and Crystalline Pact research records."""
from __future__ import annotations
import argparse
import json
from pathlib import Path
from .service import LifeContinuityService

def main(argv: list[str] | None = None) -> int:
    parser=argparse.ArgumentParser(prog="dak-lco")
    parser.add_argument("--root",required=True,type=Path,help="local LCO database directory")
    commands=parser.add_subparsers(dest="command",required=True)
    commands.add_parser("init")
    commands.add_parser("summary")
    commands.add_parser("verify-chain")
    ingest=commands.add_parser("ingest-observation")
    ingest.add_argument("input",type=Path)
    assess=commands.add_parser("assess-sasv")
    assess.add_argument("input",type=Path,help="JSON object of explicit assay criteria and measurements")
    args=parser.parse_args(argv)
    service=LifeContinuityService(args.root)
    if args.command=="init":
        result={"initialized":True,"schema":"lco-observation.v1","root":str(service.root)}
    elif args.command=="summary":
        result=service.dashboard_summary()
    elif args.command=="verify-chain":
        result=service.verify_audit_chain()
    elif args.command=="ingest-observation":
        result=service.record_observation(json.loads(args.input.read_text(encoding="utf-8")))
    else:
        payload=json.loads(args.input.read_text(encoding="utf-8"))
        if not isinstance(payload,dict):
            parser.error("SASV input must be a JSON object")
        result=service.assess_sasv(**payload)
    print(json.dumps(result,ensure_ascii=False,sort_keys=True))
    return 0 if result.get("valid",True) else 2

if __name__=="__main__":
    raise SystemExit(main())
