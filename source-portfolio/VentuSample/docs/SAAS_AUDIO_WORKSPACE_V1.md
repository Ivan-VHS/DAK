# VentuSample tenant audio workspace v1

Contract: rforge.saas-control-plane.v1
Execution mode: local, deterministic and offline

The adapter binds a project and render job to the same tenant/workspace, validates bounded sample-rate/channel/frame/seed inputs, requires user approval and limits active offline render jobs. Every accepted render is directed to a local destination and an offline worker.

This does not make VentuSample a DAW, live audio host, VST/AU host, cloud renderer or audio driver. Network streaming, remote workers and audio-callback work remain denied. The native DSP engine retains execution ownership; the Reaper module only validates admission policy.