# Ivan-VHS observability stack

This optional local stack provides metrics, logs and dashboards. It is not required for compilation, desktop operation, offline work or DAK boot.

1. Copy `.env.example` to `.env` and set a unique random Grafana password.
2. Run `docker compose up -d` here.
3. Open Grafana at `http://127.0.0.1:3000`; Prometheus at `http://127.0.0.1:9090`.
4. Send OTLP to `http://127.0.0.1:4318` or gRPC `127.0.0.1:4317`.

Images are pinned to verified releases: Collector 0.166.0, Prometheus 3.13.6, Loki 3.7.8 and Grafana 13.3.2. Update these only through a reviewed change. Host ports bind to loopback; this is a development stack, not an Internet-facing deployment.

Telemetry is disabled by default. Crash reports are not uploaded automatically. User/admin action and local review are required. Redact credentials, tokens, private paths, device IDs, serial numbers, network addresses, session content and audio data before export. Collector privacy processors delete common identifying attributes as defense in depth, not as a replacement for client-side redaction. Loki and Prometheus keep 30 days; production backup/retention must be separately designed.

The Compose deployment is single-node and filesystem-backed. The Kubernetes Collector template is a two-replica gateway with resource limits, hardened security context, PDB and CPU autoscaling; it expects a separately operated Loki service at the configured cluster DNS endpoint. Production requires authenticated OTLP ingress, TLS/mTLS, durable replicated storage, backups, alerting and a tested restore plan.
