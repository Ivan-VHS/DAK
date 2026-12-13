#!/usr/bin/env python3
"""Validate the shared GitHub Actions orchestration contract (stdlib only)."""
from __future__ import annotations
import json, re, sys
from pathlib import Path
ROOT=Path(__file__).resolve().parents[2]; GITHUB=ROOT/".github"
POLICY_PATH=GITHUB/"auto-merge-omega-policy.v1.json"; CONTRACT_PATH=GITHUB/"orchestration-contract.v1.json"
MERGE_PATH=GITHUB/"workflows"/"merge-conveyor.yml"; UPDATER_PATH=GITHUB/"workflows"/"update-behind-pr-branches.yml"
VALIDATOR_WORKFLOW_PATH=GITHUB/"workflows"/"orchestration-contract.yml"; MERGE_SCRIPT_PATH=GITHUB/"auto-merge-omega.sh"
class ContractError(Exception): pass
def fail(message): raise ContractError(message)
def require(condition,message):
    if not condition: fail(message)
def read_text(path):
    if not path.is_file(): fail(f"required file is missing: {path.relative_to(ROOT)}")
    return path.read_text(encoding="utf-8")
def load_json(path):
    try: value=json.loads(read_text(path))
    except json.JSONDecodeError as exc: fail(f"invalid JSON in {path.relative_to(ROOT)}: {exc}")
    if not isinstance(value,dict): fail(f"{path.relative_to(ROOT)} must contain a JSON object")
    return value
def unquote(value):
    value=value.strip()
    return value[1:-1] if len(value)>=2 and value[0]==value[-1] and value[0] in "\"'" else value
def on_block(text):
    lines=text.splitlines()
    try: start=next(i for i,line in enumerate(lines) if line=="on:")
    except StopIteration: fail("workflow has no top-level on: block")
    end=len(lines)
    for i in range(start+1,len(lines)):
        if lines[i] and not lines[i].startswith((" ","\t","#")): end=i; break
    return "\n".join(lines[start+1:end])+"\n"
def event_names(text): return re.findall(r"(?m)^  ([A-Za-z0-9_-]+):[ \t]*$",on_block(text))
def event_block(text,event):
    lines=on_block(text).splitlines()
    start=next((i for i,line in enumerate(lines) if re.fullmatch(rf"  {re.escape(event)}:[ \t]*",line)),None)
    if start is None:return ""
    end=next((i for i in range(start+1,len(lines)) if re.match(r"^  [A-Za-z0-9_-]+:[ \t]*$",lines[i])),len(lines))
    return "\n".join(lines[start:end])+"\n"
def workflow_run_names(text):
    names=[]
    for line in event_block(text,"workflow_run").splitlines():
        m=re.match(r"^      -[ \t]+(?:\"([^\"]+)\"|'([^']+)'|(.+?))[ \t]*$",line)
        if m:names.append(next(x for x in m.groups() if x is not None).strip())
    return names
def workflow_name(text):
    m=re.search(r"(?m)^name:[ \t]*(.*?)\s*$",text)
    return unquote(m.group(1)) if m else ""
def check_policy(policy,contract):
    require(policy.get("schema_version")==1,"policy schema_version must be 1")
    require(policy.get("base_branch")==contract["default_branch"]=="main","policy and contract must target main")
    require(policy.get("merge_method")=="squash","merge_method must remain squash")
    fields=["require_human_approval","require_copilot_approval","require_branch_protection","allow_branch_protection_bypass","require_current_head_approval","require_resolved_review_threads","include_all_current_head_actions_runs","include_all_current_head_check_runs","include_all_current_head_commit_statuses","allow_fork_prs"]
    for field in fields:require(isinstance(policy.get(field),bool),f"policy field {field} must be explicit boolean")
    require(policy["require_human_approval"] or policy["require_copilot_approval"],"at least one independent review mode is required")
    require(policy["require_current_head_approval"],"approval must cover current head")
    require(policy["require_resolved_review_threads"],"review threads must be resolved")
    require(not policy["allow_branch_protection_bypass"],"branch protection bypass forbidden")
    require(not policy["allow_fork_prs"],"fork PRs forbidden")
    for field in ["include_all_current_head_actions_runs","include_all_current_head_check_runs","include_all_current_head_commit_statuses"]:require(policy[field],f"{field} must remain enabled")
    required=policy.get("required_workflows")
    require(isinstance(required,list) and required,"required_workflows must be nonempty")
    require(all(isinstance(x,str) and x.strip() for x in required),"required workflow names must be strings")
    require(len(required)==len(set(required)),"required_workflows contains duplicates")
    script=read_text(MERGE_SCRIPT_PATH)
    require("--match-head-commit" in script,"merge script must enforce exact-head merge")
    require("HEAD_SHA" in script and "final_" in script,"merge script must recheck final PR state")
    require("head_repo" in script.lower() or "head.repo.full_name" in script,"merge script must exclude forks")
    require("draft PRs are never eligible for auto-merge" in script,"merge script must refuse drafts")
    if policy["require_human_approval"]:require("missing-current-head-human-approval" in script,"human-review policy is not enforced")
    if policy["require_copilot_approval"]:require("missing-current-head-copilot-approval" in script,"Copilot-review policy is not enforced")
    if policy["require_branch_protection"]:require("branch protection" in script.lower(),"branch-protection guard missing")
    return required
def check_workflow_names(required):
    d=GITHUB/"workflows"; files=sorted(list(d.glob("*.yml"))+list(d.glob("*.yaml")))
    names={workflow_name(p.read_text(encoding="utf-8")):p.name for p in files}
    missing=[x for x in required if x not in names]
    require(not missing,"required workflow missing or renamed: "+", ".join(missing))
def main():
    contract=load_json(CONTRACT_PATH); policy=load_json(POLICY_PATH)
    require(contract.get("schema_version")==1 and contract.get("default_branch")=="main","invalid orchestration contract header")
    required=check_policy(policy,contract)
    merge=read_text(MERGE_PATH); ev=event_names(merge)
    require(workflow_name(merge)=="Merge Conveyor","merge controller name changed")
    require(len(ev)==len(set(ev)),"merge controller duplicate event keys")
    for e in ("pull_request","pull_request_review","workflow_run","push","schedule","workflow_dispatch"):require(e in ev,f"merge controller missing {e}")
    require("types: [opened, synchronize, reopened, ready_for_review, converted_to_draft]" in event_block(merge,"pull_request"),"PR activity contract changed")
    require("types: [submitted, edited, dismissed]" in event_block(merge,"pull_request_review"),"review activity contract changed")
    require("types: [completed]" in event_block(merge,"workflow_run"),"workflow_run must process completed runs")
    require(workflow_run_names(merge)==required,"workflow_run list must exactly match policy.required_workflows")
    require("branches: [main]" in event_block(merge,"push"),"merge push must target main")
    require('cron: "*/15 * * * *"' in event_block(merge,"schedule"),"merge schedule must be */15")
    require("cancel-in-progress: false" in merge and "cancel-in-progress: true" not in merge,"Merge Conveyor must serialize decisions")
    require("bash .github/auto-merge-omega.sh" in merge,"Merge Conveyor must be sole merge-script execution point")
    require("contents: write" in merge and "pull-requests: write" in merge,"Merge Conveyor lacks merge permissions")
    updater=read_text(UPDATER_PATH); ue=event_names(updater)
    require(len(ue)==len(set(ue)) and ue.count("push")==1,"updater duplicate top-level events")
    require("schedule" in ue and "workflow_dispatch" in ue,"updater needs schedule and manual trigger")
    require("branches: [main]" in event_block(updater,"push"),"updater push must target main")
    require('cron: "*/10 * * * *"' in event_block(updater,"schedule"),"updater schedule must be */10")
    require("cancel-in-progress: false" in updater,"updater must serialize updates")
    require(all(x in updater for x in ("actions: write","contents: write","pull-requests: write")),"updater write permissions missing")
    require("GITHUB_REPOSITORY" in updater and "head_repo" in updater.lower(),"updater must restrict same-repository PRs")
    require("draft" in updater.lower() and "update-branch" in updater,"updater must exclude drafts and use update-branch")
    require("actions/checkout@" not in updater,"updater must not checkout PR source")
    val=read_text(VALIDATOR_WORKFLOW_PATH); ve=event_names(val)
    require(workflow_name(val)=="Orchestration Contract","contract workflow name changed")
    require(all(x in ve for x in ("pull_request","push","workflow_dispatch")),"contract workflow must run on PR, push and dispatch")
    require("python3 .github/scripts/validate_orchestration_contract.py" in val,"canonical validator invocation missing")
    require("cancel-in-progress: false" in val,"required contract check must not be cancelled")
    check_workflow_names(required)
    old=GITHUB/"workflows"/"verified-auto-merge.yml"
    if old.is_file():
        t=old.read_text(encoding="utf-8"); oe=event_names(t)
        require(not ("github.event.workflow_run" in t and "workflow_run" not in oe),"Verified Auto-Merge references undeclared workflow_run")
        for bad in ("bash .github/auto-merge-omega.sh","gh pr merge","enablePullRequestAutoMerge","contents: write","pull-requests: write","checks: write"):
            require(bad not in t,f"Verified Auto-Merge must be read-only: {bad}")
    print(f"[orchestration-contract] PASS required_workflows={len(required)} merge_controller=single exact_head=true forks=false updater=serialized")
if __name__=="__main__":
    try:main()
    except ContractError as exc:print(f"[orchestration-contract] FAIL: {exc}",file=sys.stderr);sys.exit(1)
