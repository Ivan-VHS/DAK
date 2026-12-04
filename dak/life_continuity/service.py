"""Local-first LCO observation ledger and protocol-scoped SASV evaluator.

Only environmental and non-human research observations are accepted. SASV
PASS/FAIL/INDETERMINATE applies solely to a declared research-sample protocol;
it never authorizes medical use, cryogenic equipment, or human-subject work.
"""
from __future__ import annotations
import hashlib
import json
import math
import re
import sqlite3
from datetime import datetime, timezone
from pathlib import Path
from typing import Any, Mapping

OBS_SCHEMA = "lco-observation.v1"
SASV_SCHEMA = "crystalline-pact-sasv.v1"
SASV_PROTOCOL = "crystalline-pact.alpha-genesis.v1"
ZERO = "0" * 64
_ID = re.compile(r"^[A-Za-z0-9][A-Za-z0-9._:-]{1,127}$")
_HASH = re.compile(r"^[0-9a-fA-F]{64}$")
_DOMAINS = {"climate","thermal","water","phase_transition","material_integrity","low_light",
            "infrared","environmental_acoustics","cell_growth","organism_population",
            "ecological_population","cryogenic_equipment"}
_SOURCE_TYPES = {"sensor","laboratory","operator_supplied","model","external_dataset","simulation"}
_MEASUREMENT_KINDS = {"measured","derived","forecast","experimental","hypothesis","unknown","not_applicable"}
_QUALITY = {"valid","qualified","invalid","stale","unknown"}
_BLOCKED_LOCATION_KEYS = {"latitude","longitude","lat","lon","lng","gps","coordinates","geolocation"}

class LifeContinuityError(ValueError):
    """Invalid observation, protocol, or research-sample assessment."""

def _text(value: Any, field: str, limit: int = 256) -> str:
    if not isinstance(value,str):
        raise LifeContinuityError(f"{field} must be text")
    value=value.strip()
    if not value or len(value)>limit or "\x00" in value:
        raise LifeContinuityError(f"{field} is empty or exceeds {limit} characters")
    return value

def _id(value: Any, field: str) -> str:
    value=_text(value,field,128)
    if not _ID.fullmatch(value):
        raise LifeContinuityError(f"{field} must be a bounded identifier")
    return value

def _time(value: Any, field: str) -> str:
    value=_text(value,field,64)
    try:
        parsed=datetime.fromisoformat(value[:-1]+"+00:00" if value.endswith("Z") else value)
    except ValueError as error:
        raise LifeContinuityError(f"{field} must be an ISO-8601 timestamp") from error
    if parsed.tzinfo is None or parsed.utcoffset() is None:
        raise LifeContinuityError(f"{field} must include a timezone")
    return parsed.astimezone(timezone.utc).isoformat().replace("+00:00","Z")

def _finite(value: Any, field: str, minimum: float | None = None) -> float:
    if isinstance(value,bool) or not isinstance(value,(int,float)) or not math.isfinite(float(value)):
        raise LifeContinuityError(f"{field} must be finite numeric data")
    result=float(value)
    if minimum is not None and result<minimum:
        raise LifeContinuityError(f"{field} must be at least {minimum}")
    return result

def _canonical(value: Any) -> str:
    try:
        return json.dumps(value,ensure_ascii=False,sort_keys=True,separators=(",",":"),allow_nan=False)
    except (TypeError,ValueError) as error:
        raise LifeContinuityError("record must contain finite JSON-compatible values") from error

def _reject_precise_locations(value: Any) -> None:
    if isinstance(value,dict):
        for key,item in value.items():
            if str(key).lower() in _BLOCKED_LOCATION_KEYS:
                raise LifeContinuityError("precise coordinates and geolocation are not accepted in LCO v1")
            _reject_precise_locations(item)
    elif isinstance(value,list):
        for item in value:
            _reject_precise_locations(item)

def _exact_object(value: Any, required: set[str], allowed: set[str], field: str) -> dict[str,Any]:
    if not isinstance(value,dict) or not required.issubset(value) or set(value)-allowed:
        raise LifeContinuityError(f"{field} has missing or unknown fields")
    return value

class LifeContinuityService:
    """SQLite-backed observations and research-only SASV protocol results."""
    def __init__(self, root: str | Path) -> None:
        self.root=Path(root).expanduser().resolve()
        self.root.mkdir(parents=True,exist_ok=True)
        self.database=self.root/"lco.sqlite3"
        self._initialize()

    def _connect(self):
        db=sqlite3.connect(self.database,timeout=10.0)
        db.row_factory=sqlite3.Row
        db.execute("PRAGMA foreign_keys=ON")
        db.execute("PRAGMA busy_timeout=10000")
        return db

    def _initialize(self) -> None:
        with self._connect() as db:
            db.execute("PRAGMA journal_mode=WAL")
            db.executescript("""
            CREATE TABLE IF NOT EXISTS observations(
              observation_id TEXT PRIMARY KEY, observed_at TEXT NOT NULL,
              domain TEXT NOT NULL, body_json TEXT NOT NULL, content_sha256 TEXT NOT NULL
            );
            CREATE TABLE IF NOT EXISTS sasv_results(
              sample_id TEXT PRIMARY KEY, protocol_id TEXT NOT NULL,
              verdict TEXT NOT NULL CHECK(verdict IN ('PASS','FAIL','INDETERMINATE')),
              body_json TEXT NOT NULL, content_sha256 TEXT NOT NULL
            );
            CREATE TABLE IF NOT EXISTS audit_events(
              sequence INTEGER PRIMARY KEY AUTOINCREMENT, event_type TEXT NOT NULL,
              payload_json TEXT NOT NULL, previous_sha256 TEXT NOT NULL, event_sha256 TEXT NOT NULL
            );
            """)

    def _append(self, db: sqlite3.Connection, kind: str, payload: Mapping[str,Any]) -> None:
        last=db.execute("SELECT event_sha256 FROM audit_events ORDER BY sequence DESC LIMIT 1").fetchone()
        previous=last["event_sha256"] if last else ZERO
        body=_canonical(dict(payload))
        digest=hashlib.sha256(f"{previous}\n{kind}\n{body}".encode()).hexdigest()
        db.execute("INSERT INTO audit_events(event_type,payload_json,previous_sha256,event_sha256) VALUES(?,?,?,?)",
                   (kind,body,previous,digest))

    def record_observation(self, payload: Mapping[str,Any]) -> dict[str,Any]:
        if not isinstance(payload,Mapping):
            raise LifeContinuityError("observation must be a mapping")
        record=dict(payload)
        _reject_precise_locations(record)
        required={"schema_version","observation_id","observed_at","domain","source","metric",
                  "measurement","quality","provenance"}
        allowed=required|{"received_at","synchronization_group_id","clock_uncertainty_ms","location","data_classification",
                          "sasv_assessment","crystalline_pact_annotations"}
        if not required.issubset(record) or set(record)-allowed:
            raise LifeContinuityError("observation envelope has missing or unknown fields")
        if record["schema_version"]!=OBS_SCHEMA:
            raise LifeContinuityError("unsupported LCO observation schema")
        observation_id=_id(record["observation_id"],"observation_id")
        observed_at=_time(record["observed_at"],"observed_at")
        domain=record["domain"]
        if domain not in _DOMAINS:
            raise LifeContinuityError("unsupported observation domain")
        source=_exact_object(record["source"],{"source_id","source_type","method"},
             {"source_id","source_type","method","device_model","firmware_or_package_version",
              "calibration_id","calibration_status"},"source")
        _id(source["source_id"],"source.source_id")
        if source["source_type"] not in _SOURCE_TYPES:
            raise LifeContinuityError("unsupported source type")
        _text(source["method"],"source.method",512)
        for field,limit in (("device_model",256),("firmware_or_package_version",128),
                            ("calibration_id",128)):
            if field in source: _text(source[field],f"source.{field}",limit)
        if "calibration_status" in source and source["calibration_status"] not in {
            "valid","due","expired","unknown","not_applicable"}:
            raise LifeContinuityError("unsupported source calibration status")
        metric=_exact_object(record["metric"],{"name","unit"},
             {"name","unit","material_id","sample_id","subject_class"},"metric")
        _id(metric["name"],"metric.name")
        _text(metric["unit"],"metric.unit",64)
        for field in ("material_id","sample_id"):
            if field in metric: _id(metric[field],f"metric.{field}")
        if "subject_class" in metric and metric["subject_class"] not in {
            "water_sample","material_specimen","cell_culture","organism",
            "ecological_population","environment","equipment"}:
            raise LifeContinuityError("unsupported subject_class")
        measurement=_exact_object(record["measurement"],{"value","kind"},
             {"value","kind","uncertainty","lower_detection_limit","upper_detection_limit","phase_label"},"measurement")
        if measurement["kind"] not in _MEASUREMENT_KINDS:
            raise LifeContinuityError("unsupported measurement kind")
        value=measurement["value"]
        if isinstance(value,float) and not math.isfinite(value):
            raise LifeContinuityError("measurement.value must be finite")
        if not isinstance(value,(str,int,float,bool)) and value is not None:
            raise LifeContinuityError("measurement.value must be scalar or null")
        for field in ("lower_detection_limit","upper_detection_limit"):
            if field in measurement: _finite(measurement[field],f"measurement.{field}")
        if "phase_label" in measurement and measurement["phase_label"] not in {
            "liquid_water","supercooled_water","ice_h2o","water_vapor",
            "biogenic_phase_candidate","other_material_phase","unknown"}:
            raise LifeContinuityError("unsupported physical phase label")
        if "uncertainty" in measurement:
            uncertainty=measurement["uncertainty"]
            if not isinstance(uncertainty,dict) or set(uncertainty)-{"value","unit","method","confidence_level"}:
                raise LifeContinuityError("measurement.uncertainty is malformed")
            if "value" in uncertainty: _finite(uncertainty["value"],"uncertainty.value",0)
            if "confidence_level" in uncertainty:
                confidence=_finite(uncertainty["confidence_level"],"confidence_level")
                if not 0 < confidence < 1: raise LifeContinuityError("confidence_level must be between 0 and 1")
        quality=_exact_object(record["quality"],{"status","flags"},
            {"status","flags","missing","duplicate","out_of_range"},"quality")
        if quality["status"] not in _QUALITY or not isinstance(quality["flags"],list) or len(quality["flags"])>128:
            raise LifeContinuityError("quality status or flags are invalid")
        if any(not isinstance(flag,str) or not flag or len(flag)>128 for flag in quality["flags"]):
            raise LifeContinuityError("quality flags must be bounded strings")
        if len(set(quality["flags"])) != len(quality["flags"]):
            raise LifeContinuityError("quality flags must be unique")
        provenance=_exact_object(record["provenance"],{"recorded_by","input_record_ids","model_version"},
            {"recorded_by","input_record_ids","model_version","source_uri","content_hash"},"provenance")
        _id(provenance["recorded_by"],"provenance.recorded_by")
        _text(provenance["model_version"],"provenance.model_version",128)
        if not isinstance(provenance["input_record_ids"],list) or len(provenance["input_record_ids"])>1024:
            raise LifeContinuityError("input_record_ids must be a bounded array")
        provenance["input_record_ids"]=[_id(item,"input_record_id") for item in provenance["input_record_ids"]]
        if len(set(provenance["input_record_ids"]))!=len(provenance["input_record_ids"]):
            raise LifeContinuityError("input_record_ids must be unique")
        if "content_hash" in provenance and not _HASH.fullmatch(str(provenance["content_hash"])):
            raise LifeContinuityError("provenance.content_hash must be a SHA-256 digest")
        if "location" in record:
            location=_exact_object(record["location"],set(),{"area_code","region"},"location")
            for key,item in location.items(): _text(item,f"location.{key}",128)
        if "clock_uncertainty_ms" in record: _finite(record["clock_uncertainty_ms"],"clock_uncertainty_ms",0)
        if "data_classification" in record and record["data_classification"] not in {"public","internal","sensitive"}:
            raise LifeContinuityError("unsupported data classification")
        if "crystalline_pact_annotations" in record:
            annotations=record["crystalline_pact_annotations"]
            if not isinstance(annotations,list) or len(annotations)>64:
                raise LifeContinuityError("crystalline_pact_annotations must be a bounded array")
            for annotation in annotations:
                item=_exact_object(annotation,{"concept","epistemic_status","not_a_physical_phase_assertion"},
                    {"concept","epistemic_status","not_a_physical_phase_assertion","claim_id","note"},"concept annotation")
                if item["concept"] not in {"TIM","TRUE_ICE","PPU_MATRIX","THERMATION","NIGHT_VISIBILITY","FLORAL_RESONANCE","ARCHIVAL_SUBJECT"}:
                    raise LifeContinuityError("unknown conceptual annotation")
                if item["epistemic_status"] not in {"established","supported","experimental","hypothesis","speculative"} or item["not_a_physical_phase_assertion"] is not True:
                    raise LifeContinuityError("concept annotation must preserve epistemic and physical-phase boundaries")
                if "claim_id" in item: _id(item["claim_id"],"annotation.claim_id")
                if "note" in item: _text(item["note"],"annotation.note",1024)
        if "sasv_assessment" in record:
            assessment=record["sasv_assessment"]
            if not isinstance(assessment,dict) or assessment.get("schema_version")!=SASV_SCHEMA:
                raise LifeContinuityError("sasv_assessment must use the canonical SASV v1 schema")
            verdict=assessment.get("verdict")
            if not isinstance(verdict,dict) or verdict.get("scope")!="research_sample_qualification_only" or verdict.get("status") not in {"PASS","FAIL","INDETERMINATE"}:
                raise LifeContinuityError("SASV verdict is outside the research-sample-only scope")
        record["received_at"]=datetime.now(timezone.utc).isoformat(timespec="seconds").replace("+00:00","Z")
        canonical=_canonical(record)
        digest=hashlib.sha256(canonical.encode()).hexdigest()
        with self._connect() as db:
            if db.execute("SELECT 1 FROM observations WHERE observation_id=?",(observation_id,)).fetchone():
                raise LifeContinuityError(f"duplicate observation_id: {observation_id}")
            db.execute("INSERT INTO observations VALUES(?,?,?,?,?)",
                (observation_id,observed_at,domain,canonical,digest))
            self._append(db,"observation.recorded",{"observation_id":observation_id,"content_sha256":digest,"domain":domain})
        return {"observation":record,"content_sha256":digest}

    def get_observation(self, observation_id: str) -> dict[str,Any]:
        key=_id(observation_id,"observation_id")
        with self._connect() as db:
            row=db.execute("SELECT body_json,content_sha256 FROM observations WHERE observation_id=?",(key,)).fetchone()
        if row is None: raise LifeContinuityError(f"unknown observation: {key}")
        return {"observation":json.loads(row["body_json"]),"content_sha256":row["content_sha256"]}

    def list_observations(self, *, domain: str | None = None, limit: int = 100) -> list[dict[str,Any]]:
        if isinstance(limit,bool) or not isinstance(limit,int) or not 1<=limit<=1000:
            raise LifeContinuityError("limit must be in 1..1000")
        with self._connect() as db:
            if domain is None:
                rows=db.execute("SELECT body_json,content_sha256 FROM observations ORDER BY observed_at DESC,observation_id LIMIT ?",(limit,)).fetchall()
            else:
                if domain not in _DOMAINS: raise LifeContinuityError("unsupported observation domain")
                rows=db.execute("SELECT body_json,content_sha256 FROM observations WHERE domain=? ORDER BY observed_at DESC,observation_id LIMIT ?",(domain,limit)).fetchall()
        return [{"observation":json.loads(row["body_json"]),"content_sha256":row["content_sha256"]} for row in rows]

    def assess_sasv(
        self, *, sample_id: str, sample_origin: str, collected_at: str, received_at: str,
        assays: list[Mapping[str,Any]], required_assay_ids: list[str],
        criteria: Mapping[str,Mapping[str,Any]], recorded_by: str,
        synchronization_status: str = "synchronized", allowed_skew_ms: float = 0,
        clock_uncertainty_ms: float = 0, max_observed_skew_ms: float = 0,
        aliquot_policy: str = "same_aliquot", criteria_version: str = "1",
        input_record_ids: list[str] | None = None,
    ) -> dict[str,Any]:
        sid=_id(sample_id,"sample_id")
        origin=sample_origin
        if origin not in {"environmental_water","laboratory_control_water","plant_associated_water",
                          "plant_extract","non_human_laboratory_material"}:
            raise LifeContinuityError("SASV accepts only the declared non-human research sample origins")
        collected=_time(collected_at,"collected_at"); received=_time(received_at,"received_at")
        if collected > received:
            raise LifeContinuityError("received_at cannot precede collected_at")
        if not isinstance(assays,list) or not assays or len(assays)>128:
            raise LifeContinuityError("assays must contain 1..128 entries")
        if not isinstance(required_assay_ids,list) or not required_assay_ids:
            raise LifeContinuityError("required_assay_ids must be a nonempty list")
        req={_id(x,"required_assay_id") for x in required_assay_ids}
        if len(req)!=len(required_assay_ids):
            raise LifeContinuityError("required_assay_ids must be unique")
        if not isinstance(criteria,Mapping) or set(criteria)!=req:
            raise LifeContinuityError("acceptance criteria must be supplied for every required assay")
        normalized=[]; ids=[]; reasons=[]; failures=[]
        for raw in assays:
            a=_exact_object(dict(raw),{"assay_id","analyte","value","unit","observed_at","method","calibration","quality"},
                {"assay_id","analyte","value","unit","observed_at","method","calibration","quality","aliquot_id","uncertainty","detection_limit","reference_control_id"},
                "assay")
            aid=_id(a["assay_id"],"assay_id")
            ids.append(aid)
            a["observed_at"]=_time(a["observed_at"],"assay.observed_at")
            if a["analyte"] not in {"temperature","pressure","density","viscosity","conductivity",
                "salinity","ion_composition","pH","turbidity","absorbance","transmittance",
                "fluorescence","dissolved_oxygen","total_organic_carbon","microbial_assay",
                "raman_spectrum","infrared_spectrum","diffraction","other"}:
                raise LifeContinuityError("unsupported assay analyte")
            _text(a["unit"],"assay.unit",64)
            _text(a["method"],"assay.method",512)
            calibration=_exact_object(a["calibration"],{"calibration_id","status"},{"calibration_id","status","last_calibrated_at"},"assay.calibration")
            _id(calibration["calibration_id"],"calibration_id")
            if calibration["status"] not in {"valid","due","expired","unknown","not_applicable"}:
                raise LifeContinuityError("invalid calibration status")
            quality=a["quality"]
            if quality not in {"valid","qualified","invalid","stale","below_detection_limit","not_measured"}:
                raise LifeContinuityError("invalid assay quality")
            if "aliquot_id" in a:
                a["aliquot_id"] = _id(a["aliquot_id"], "assay.aliquot_id")
            if "reference_control_id" in a:
                a["reference_control_id"] = _id(a["reference_control_id"], "assay.reference_control_id")
            if "detection_limit" in a:
                _finite(a["detection_limit"], "assay.detection_limit")
            if "uncertainty" in a:
                u = a["uncertainty"]
                if not isinstance(u, dict) or set(u) - {"value", "unit", "coverage_factor", "confidence_level"}:
                    raise LifeContinuityError("assay uncertainty is malformed")
                if "value" in u: _finite(u["value"], "assay.uncertainty.value", 0)
                if "coverage_factor" in u: _finite(u["coverage_factor"], "assay.uncertainty.coverage_factor", 0)
                if "confidence_level" in u:
                    confidence = _finite(u["confidence_level"], "assay.uncertainty.confidence_level")
                    if not 0 < confidence < 1: raise LifeContinuityError("assay confidence_level must be between 0 and 1")
                if "unit" in u: _text(u["unit"], "assay.uncertainty.unit", 64)
            if "last_calibrated_at" in calibration:
                calibration["last_calibrated_at"] = _time(calibration["last_calibrated_at"], "calibration.last_calibrated_at")
            normalized.append(a)
        if len(set(ids))!=len(ids): reasons.append("duplicate_assay_id")
        for missing in sorted(req-set(ids)): reasons.append("missing_required_assay:"+missing)
        if synchronization_status not in {"synchronized","out_of_tolerance","unknown"}:
            raise LifeContinuityError("unsupported synchronization status")
        if synchronization_status!="synchronized": reasons.append("synchronization_not_verified")
        if aliquot_policy not in {"same_aliquot","declared_equivalent_aliquots","incompatible_or_unknown"}:
            raise LifeContinuityError("unsupported aliquot policy")
        required_aliquots = [a.get("aliquot_id") for a in normalized if a["assay_id"] in req]
        if aliquot_policy == "same_aliquot":
            if len(required_aliquots) != len(req) or any(not item for item in required_aliquots):
                reasons.append("aliquot_identity_missing")
            elif len(set(required_aliquots)) != 1:
                reasons.append("assays_not_from_same_aliquot")
        elif aliquot_policy == "declared_equivalent_aliquots":
            # v1 has no validated equivalence-study object; don't silently trust labels.
            reasons.append("aliquot_equivalence_not_verified")
        else:
            reasons.append("aliquot_policy_incompatible")
        allowed=_finite(allowed_skew_ms,"allowed_skew_ms",0)
        uncertainty=_finite(clock_uncertainty_ms,"clock_uncertainty_ms",0)
        observed_skew=_finite(max_observed_skew_ms,"max_observed_skew_ms",0)
        if uncertainty>allowed or observed_skew>allowed: reasons.append("clock_skew_exceeds_tolerance")
        for assay in normalized:
            aid=assay["assay_id"]
            if aid not in req: continue
            rule=criteria[aid]
            _exact_object(dict(rule),{"unit","minimum","maximum"},{"unit","minimum","maximum"},"acceptance criterion")
            if assay["unit"]!=rule["unit"]:
                reasons.append("unit_mismatch:"+aid); continue
            if assay["quality"] not in {"valid","qualified"}:
                reasons.append("assay_quality_unacceptable:"+aid); continue
            if assay["calibration"]["status"] not in {"valid","not_applicable"}:
                reasons.append("calibration_unverified:"+aid); continue
            value=assay["value"]
            if isinstance(value,bool) or not isinstance(value,(int,float)) or not math.isfinite(float(value)):
                reasons.append("assay_value_not_numeric:"+aid); continue
            minimum=_finite(rule["minimum"],"criteria.minimum")
            maximum=_finite(rule["maximum"],"criteria.maximum")
            if minimum>maximum: raise LifeContinuityError("criterion minimum cannot exceed maximum")
            if float(value)<minimum or float(value)>maximum: failures.append("value_outside_protocol_range:"+aid)
        verdict="FAIL" if failures else ("INDETERMINATE" if reasons else "PASS")
        if reasons or failures:
            result_reasons=sorted(set(reasons+failures))
        else:
            result_reasons=["all_required_assays_within_declared_protocol_criteria"]
        recorded=_id(recorded_by,"recorded_by")
        normalized_criteria_version=_text(criteria_version,"criteria_version",32)
        records = input_record_ids or []
        if not isinstance(records,list):
            raise LifeContinuityError("input_record_ids must be a list")
        normalized_input_ids=[_id(item,"input_record_id") for item in records]
        if len(set(normalized_input_ids))!=len(normalized_input_ids):
            raise LifeContinuityError("input_record_ids must be unique")
        payload={
            "schema_version":SASV_SCHEMA,"protocol_id":SASV_PROTOCOL,"sample_id":sid,
            "sample_origin":origin,
            "sample_chain":{"collected_at":collected,"received_at":received},
            "synchronization":{"time_basis":"UTC","allowed_skew_ms":allowed,
                "clock_uncertainty_ms":uncertainty,"max_observed_skew_ms":observed_skew,
                "status":synchronization_status,"aliquot_policy":aliquot_policy},
            "analytical_profile":{"profile_id":"caller-declared-acceptance-profile",
                "version":normalized_criteria_version,
                "required_assay_ids":sorted(req)},
            "assays":normalized,
            "verdict":{"status":verdict,"scope":"research_sample_qualification_only",
                "reason_codes":result_reasons,"criteria_version":normalized_criteria_version},
            "provenance":{"recorded_by":recorded,
                "input_record_ids":sorted(normalized_input_ids),
                "content_hash":""},
        }
        digest=hashlib.sha256(_canonical(payload).encode()).hexdigest()
        payload["provenance"]["content_hash"]=digest
        canonical=_canonical(payload)
        with self._connect() as db:
            if db.execute("SELECT 1 FROM sasv_results WHERE sample_id=?",(sid,)).fetchone():
                raise LifeContinuityError(f"duplicate sample assessment: {sid}")
            db.execute("INSERT INTO sasv_results VALUES(?,?,?,?,?)",
                (sid,SASV_PROTOCOL,verdict,canonical,digest))
            self._append(db,"sasv.assessed",{"sample_id":sid,"verdict":verdict,"content_sha256":digest})
        return payload

    def get_sasv_result(self, sample_id: str) -> dict[str,Any]:
        key=_id(sample_id,"sample_id")
        with self._connect() as db:
            row=db.execute("SELECT body_json,content_sha256 FROM sasv_results WHERE sample_id=?",(key,)).fetchone()
        if row is None: raise LifeContinuityError(f"unknown SASV sample: {key}")
        return {"assessment":json.loads(row["body_json"]),"content_sha256":row["content_sha256"]}

    def verify_audit_chain(self) -> dict[str,Any]:
        with self._connect() as db:
            rows=db.execute("SELECT * FROM audit_events ORDER BY sequence").fetchall()
        previous=ZERO
        for sequence,row in enumerate(rows,1):
            if row["sequence"]!=sequence or row["previous_sha256"]!=previous:
                return {"valid":False,"events":len(rows),"failed_sequence":sequence}
            expected=hashlib.sha256(f"{previous}\n{row['event_type']}\n{row['payload_json']}".encode()).hexdigest()
            if expected!=row["event_sha256"]:
                return {"valid":False,"events":len(rows),"failed_sequence":sequence}
            previous=expected
        return {"valid":True,"events":len(rows),"head_sha256":previous}

    def dashboard_summary(self) -> dict[str,Any]:
        with self._connect() as db:
            observations=db.execute("SELECT domain,COUNT(*) AS n,MAX(observed_at) AS latest FROM observations GROUP BY domain ORDER BY domain").fetchall()
            assessments=db.execute("SELECT verdict,COUNT(*) AS n FROM sasv_results GROUP BY verdict ORDER BY verdict").fetchall()
        return {"schema":"lco.dashboard-summary.v1",
            "observations_by_domain":[dict(row) for row in observations],
            "sasv_assessments":{row["verdict"]:row["n"] for row in assessments},
            "unknown_telemetry_is_not_healthy":True,
            "human_preservation_enrollment":False}
