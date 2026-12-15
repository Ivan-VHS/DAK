-- IVHS Cloud Core schema v1. All tenant-facing queries MUST bind tenant_id.
PRAGMA foreign_keys = ON;
CREATE TABLE IF NOT EXISTS records (
    tenant_id TEXT NOT NULL,
    collection TEXT NOT NULL,
    record_id TEXT NOT NULL,
    document TEXT NOT NULL CHECK (json_valid(document)),
    version INTEGER NOT NULL DEFAULT 1,
    created_at TEXT NOT NULL DEFAULT (strftime('%Y-%m-%dT%H:%M:%fZ','now')),
    updated_at TEXT NOT NULL DEFAULT (strftime('%Y-%m-%dT%H:%M:%fZ','now')),
    PRIMARY KEY (tenant_id, collection, record_id)
);
CREATE INDEX IF NOT EXISTS records_tenant_collection_updated
    ON records(tenant_id, collection, updated_at DESC);
CREATE TABLE IF NOT EXISTS objects (
    tenant_id TEXT NOT NULL,
    bucket TEXT NOT NULL,
    object_key TEXT NOT NULL,
    content_type TEXT NOT NULL,
    body BLOB NOT NULL,
    byte_length INTEGER NOT NULL,
    digest64 TEXT NOT NULL,
    updated_at TEXT NOT NULL DEFAULT (strftime('%Y-%m-%dT%H:%M:%fZ','now')),
    PRIMARY KEY (tenant_id, bucket, object_key)
);
CREATE TABLE IF NOT EXISTS event_log (
    sequence INTEGER PRIMARY KEY AUTOINCREMENT,
    tenant_id TEXT NOT NULL,
    event_type TEXT NOT NULL,
    collection TEXT,
    resource_id TEXT,
    payload TEXT NOT NULL DEFAULT '{}',
    created_at TEXT NOT NULL DEFAULT (strftime('%Y-%m-%dT%H:%M:%fZ','now'))
);
CREATE INDEX IF NOT EXISTS event_log_tenant_sequence
    ON event_log(tenant_id, sequence);