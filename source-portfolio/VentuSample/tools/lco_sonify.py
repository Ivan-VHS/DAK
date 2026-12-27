"""Deterministic offline sonification of non-identifying LCO time series.

This produces an audio representation for review, never a substitute for the
source measurements or a claim that the generated waveform is the signal.
"""
from __future__ import annotations
import argparse
import hashlib
import json
import math
import os
import tempfile
import wave
from datetime import datetime
from pathlib import Path
from typing import Any

SCHEMA="ventusample.lco-sonification.v1"
BLOCKED_KEYS={"patient_id","person_id","subject_name","full_name","latitude","longitude","gps","coordinates"}
QUALITY={"valid","qualified","invalid","stale","unknown","not_measured"}

class SonificationError(ValueError):
    """Invalid time-series input or output profile."""

def _canonical(value: Any) -> bytes:
    return json.dumps(value,ensure_ascii=False,sort_keys=True,separators=(",",":"),allow_nan=False).encode("utf-8")

def _privacy_check(value: Any) -> None:
    if isinstance(value,dict):
        for key,item in value.items():
            if str(key).lower() in BLOCKED_KEYS:
                raise SonificationError("personal identifiers and precise geolocation are not accepted")
            _privacy_check(item)
    elif isinstance(value,list):
        for item in value: _privacy_check(item)

def _timestamp(value: Any) -> datetime:
    if not isinstance(value,str): raise SonificationError("observed_at must be ISO-8601 text")
    try: parsed=datetime.fromisoformat(value[:-1]+"+00:00" if value.endswith("Z") else value)
    except ValueError as error: raise SonificationError("observed_at must be ISO-8601") from error
    if parsed.tzinfo is None or parsed.utcoffset() is None:
        raise SonificationError("observed_at must include timezone")
    return parsed

def _write_atomic(destination: Path, content: bytes) -> None:
    destination=destination.expanduser()
    destination.parent.mkdir(parents=True,exist_ok=True)
    fd,name=tempfile.mkstemp(prefix=destination.name+".",dir=destination.parent)
    temp=Path(name)
    try:
        with os.fdopen(fd,"wb") as output:
            output.write(content); output.flush(); os.fsync(output.fileno())
        os.replace(temp,destination)
    finally:
        temp.unlink(missing_ok=True)

def sonify(payload: dict[str,Any], output_path: Path, *, sample_rate: int=22050,
           point_duration_ms: int=80, min_frequency_hz: float=220.0,
           max_frequency_hz: float=880.0, amplitude: float=0.12) -> dict[str,Any]:
    if not isinstance(payload,dict) or payload.get("schema")!="lco-sonification-series.v1":
        raise SonificationError("unsupported input schema")
    _privacy_check(payload)
    if sample_rate not in range(8000,48001): raise SonificationError("sample_rate must be 8000..48000")
    if isinstance(point_duration_ms,bool) or not isinstance(point_duration_ms,int) or not 20<=point_duration_ms<=1000:
        raise SonificationError("point_duration_ms must be 20..1000")
    if not math.isfinite(min_frequency_hz) or not math.isfinite(max_frequency_hz) or not 20<=min_frequency_hz<max_frequency_hz<sample_rate/2:
        raise SonificationError("frequency range must be valid and below Nyquist")
    if not math.isfinite(amplitude) or not 0<amplitude<=0.5: raise SonificationError("amplitude must be in (0, 0.5]")
    domain=payload.get("domain")
    if domain not in {"climate","thermal","water","phase_transition","material_integrity",
                      "low_light","infrared","environmental_acoustics","cell_growth",
                      "organism_population","ecological_population","cryogenic_equipment"}:
        raise SonificationError("unsupported LCO domain")
    metric=payload.get("metric")
    unit=payload.get("unit")
    if not isinstance(metric,str) or not metric.strip() or len(metric)>128:
        raise SonificationError("metric must be bounded text")
    if not isinstance(unit,str) or not unit.strip() or len(unit)>64:
        raise SonificationError("unit must be bounded text")
    points=payload.get("points")
    if not isinstance(points,list) or not 1<=len(points)<=4096:
        raise SonificationError("points must contain 1..4096 observations")
    if len(points)*point_duration_ms>300_000:
        raise SonificationError("sonification duration exceeds five minutes")
    normalized=[]
    previous=None
    values=[]
    for index,point in enumerate(points):
        if not isinstance(point,dict) or set(point)!={"observed_at","value","quality"}:
            raise SonificationError(f"point {index} has missing or unknown fields")
        timestamp=_timestamp(point["observed_at"])
        if previous is not None and timestamp<previous: raise SonificationError("points must be ordered by event time")
        previous=timestamp
        quality=point["quality"]
        if quality not in QUALITY: raise SonificationError(f"point {index} has unsupported quality")
        value=point["value"]
        if value is not None:
            if isinstance(value,bool) or not isinstance(value,(int,float)) or not math.isfinite(float(value)):
                raise SonificationError(f"point {index} value must be finite numeric data or null")
            value=float(value)
        normalized.append({"observed_at":timestamp.isoformat(),"value":value,"quality":quality})
        if value is not None and quality in {"valid","qualified"}: values.append(value)
    if not values: raise SonificationError("at least one valid or qualified numeric observation is required")
    low,high=min(values),max(values)
    frame_count=int(sample_rate*point_duration_ms/1000)
    output=bytearray()
    peak=0
    for item in normalized:
        value=item["value"]
        audible=value is not None and item["quality"] in {"valid","qualified"}
        if not audible:
            output.extend(bytes(2*frame_count))
            continue
        ratio=0.5 if high==low else (value-low)/(high-low)
        frequency=min_frequency_hz+ratio*(max_frequency_hz-min_frequency_hz)
        for sample_index in range(frame_count):
            edge=min(1.0,sample_index/max(1,int(sample_rate*0.005)),
                     (frame_count-1-sample_index)/max(1,int(sample_rate*0.005)))
            envelope=max(0.0,edge)
            sample=int(max(-1.0,min(1.0,amplitude*envelope*math.sin(2.0*math.pi*frequency*sample_index/sample_rate)))*32767)
            peak=max(peak,abs(sample))
            output.extend(int(sample).to_bytes(2,"little",signed=True))
    # Deterministic PCM WAV: mono, signed 16-bit little endian.
    output_path=Path(output_path)
    output_path.parent.mkdir(parents=True,exist_ok=True)
    fd,name=tempfile.mkstemp(prefix=output_path.name+".",dir=output_path.parent)
    temp=Path(name)
    try:
        with os.fdopen(fd,"wb") as raw:
            with wave.open(raw,"wb") as wav:
                wav.setnchannels(1); wav.setsampwidth(2); wav.setframerate(sample_rate)
                wav.writeframes(bytes(output))
            raw.flush(); os.fsync(raw.fileno())
        os.replace(temp,output_path)
    finally:
        temp.unlink(missing_ok=True)
    source_sha=hashlib.sha256(_canonical(payload)).hexdigest()
    audio_sha=hashlib.sha256(output_path.read_bytes()).hexdigest()
    valid_count=sum(1 for p in normalized if p["quality"] in {"valid","qualified"} and p["value"] is not None)
    return {
        "schema":SCHEMA,"audio_representation":"sonification_not_measurement",
        "source_schema":payload["schema"],"source_sha256":source_sha,
        "audio_sha256":audio_sha,"source_observation_count":len(points),
        "audible_observation_count":valid_count,"silent_observation_count":len(points)-valid_count,
        "domain":domain,"metric":metric,"unit":unit,"sample_rate_hz":sample_rate,
        "channels":1,"sample_format":"pcm_s16le","point_duration_ms":point_duration_ms,
        "duration_ms":len(points)*point_duration_ms,"frequency_range_hz":[min_frequency_hz,max_frequency_hz],
        "source_modified":False,"generated_peak_abs_s16":peak,
        "limitations":["Audio is a deterministic encoding of values, not the original physical signal.",
                       "Amplitude and pitch do not imply scientific importance, safety, or biological effect."]
    }

def main(argv: list[str] | None=None) -> int:
    parser=argparse.ArgumentParser(prog="ventusample-lco-sonify")
    parser.add_argument("--input",required=True,type=Path)
    parser.add_argument("--output",required=True,type=Path)
    parser.add_argument("--metadata",type=Path)
    parser.add_argument("--sample-rate",type=int,default=22050)
    parser.add_argument("--point-duration-ms",type=int,default=80)
    args=parser.parse_args(argv)
    try:
        payload=json.loads(args.input.read_text(encoding="utf-8"))
        report=sonify(payload,args.output,sample_rate=args.sample_rate,point_duration_ms=args.point_duration_ms)
        if args.metadata:
            _write_atomic(args.metadata,_canonical(report)+b"\n")
        print(json.dumps(report,ensure_ascii=False,sort_keys=True))
        return 0
    except (OSError,json.JSONDecodeError,SonificationError) as error:
        parser.exit(2,f"ventusample-lco-sonify: {error}\n")

if __name__=="__main__":
    raise SystemExit(main())
