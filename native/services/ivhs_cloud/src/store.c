#include "ivhs_cloud.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
#include <dirent.h>
#include <errno.h>
#include <ctype.h>
#include <limits.h>

#define MIGRATION_LIMIT (1024u * 1024u)

typedef struct { char name[256]; } migration_name;

static void set_error(char *dst, size_t cap, const char *message) {
    if (dst != NULL && cap > 0u) (void)snprintf(dst, cap, "%s", message);
}

static int compare_migrations(const void *a, const void *b) {
    const migration_name *ma = (const migration_name *)a;
    const migration_name *mb = (const migration_name *)b;
    return strcmp(ma->name, mb->name);
}

static int read_file(const char *path, char **data, size_t *length) {
    FILE *f = fopen(path, "rb");
    long end;
    char *buffer;
    if (f == NULL) return -1;
    if (fseek(f, 0, SEEK_END) != 0 || (end = ftell(f)) < 0 || (unsigned long)end > MIGRATION_LIMIT || fseek(f, 0, SEEK_SET) != 0) {
        (void)fclose(f); return -1;
    }
    buffer = (char *)malloc((size_t)end + 1u);
    if (buffer == NULL) { (void)fclose(f); return -1; }
    if (fread(buffer, 1u, (size_t)end, f) != (size_t)end) { free(buffer); (void)fclose(f); return -1; }
    buffer[end] = '\0'; (void)fclose(f); *data = buffer; *length = (size_t)end; return 0;
}

static int apply_migrations(sqlite3 *db, const char *directory, char *error, size_t error_cap) {
    DIR *dir = opendir(directory);
    struct dirent *entry;
    migration_name names[256];
    size_t count = 0u, i;
    char *errmsg = NULL;
    if (dir == NULL) { set_error(error, error_cap, "cannot open migration directory"); return -1; }
    while ((entry = readdir(dir)) != NULL) {
        size_t n = strlen(entry->d_name);
        size_t j;
        size_t prefix = 0u;
        int valid = n > 8u && strcmp(entry->d_name + n - 4u, ".sql") == 0;
        if (!valid) continue;
        while (prefix < n - 4u && isdigit((unsigned char)entry->d_name[prefix])) ++prefix;
        if (prefix < 4u || prefix >= n - 4u || entry->d_name[prefix] != '_') continue;
        for (j = prefix + 1u; j < n - 4u; ++j) {
            unsigned char c = (unsigned char)entry->d_name[j];
            if (!(isalnum(c) || c == '_' || c == '-')) { valid = 0; break; }
        }
        if (!valid) continue;
        if (count >= sizeof(names) / sizeof(names[0]) || n >= sizeof(names[0].name)) {
            (void)closedir(dir); set_error(error, error_cap, "too many or oversized migration filenames"); return -1;
        }
        (void)snprintf(names[count++].name, sizeof(names[0].name), "%s", entry->d_name);
    }
    (void)closedir(dir);
    if (count == 0u) { set_error(error, error_cap, "no versioned SQL migrations found"); return -1; }
    qsort(names, count, sizeof(names[0]), compare_migrations);
    for (i = 0u; i < count; ++i) {
        char path[1024], *sql = NULL, migration_id[256], checksum[32];
        size_t sql_len = 0u;
        uint64_t hash;
        sqlite3_stmt *stmt = NULL;
        int rc;
        if (snprintf(path, sizeof(path), "%s/%s", directory, names[i].name) >= (int)sizeof(path)) {
            set_error(error, error_cap, "migration path too long"); return -1;
        }
        if (read_file(path, &sql, &sql_len) != 0) { set_error(error, error_cap, "cannot read migration"); return -1; }
        hash = ivhs_hash64((const uint8_t *)sql, sql_len);
        (void)snprintf(checksum, sizeof(checksum), "%016llx", (unsigned long long)hash);
        (void)snprintf(migration_id, sizeof(migration_id), "%s", names[i].name);
        rc = sqlite3_prepare_v2(db, "SELECT checksum FROM _ivhs_migrations WHERE migration_id=?1", -1, &stmt, NULL);
        if (rc != SQLITE_OK) { free(sql); set_error(error, error_cap, sqlite3_errmsg(db)); return -1; }
        sqlite3_bind_text(stmt, 1, migration_id, -1, SQLITE_TRANSIENT);
        rc = sqlite3_step(stmt);
        if (rc == SQLITE_ROW) {
            const unsigned char *stored = sqlite3_column_text(stmt, 0);
            int same = stored != NULL && strcmp((const char *)stored, checksum) == 0;
            sqlite3_finalize(stmt); free(sql);
            if (!same) { set_error(error, error_cap, "applied migration checksum changed; refusing startup"); return -1; }
            continue;
        }
        sqlite3_finalize(stmt);
        if (sqlite3_exec(db, "BEGIN IMMEDIATE", NULL, NULL, &errmsg) != SQLITE_OK) {
            free(sql); set_error(error, error_cap, errmsg != NULL ? errmsg : sqlite3_errmsg(db)); sqlite3_free(errmsg); return -1;
        }
        rc = sqlite3_exec(db, sql, NULL, NULL, &errmsg);
        free(sql);
        if (rc != SQLITE_OK) {
            (void)sqlite3_exec(db, "ROLLBACK", NULL, NULL, NULL);
            set_error(error, error_cap, errmsg != NULL ? errmsg : sqlite3_errmsg(db)); sqlite3_free(errmsg); return -1;
        }
        rc = sqlite3_prepare_v2(db, "INSERT INTO _ivhs_migrations(migration_id,checksum) VALUES(?1,?2)", -1, &stmt, NULL);
        if (rc == SQLITE_OK) {
            sqlite3_bind_text(stmt, 1, migration_id, -1, SQLITE_TRANSIENT);
            sqlite3_bind_text(stmt, 2, checksum, -1, SQLITE_TRANSIENT);
            rc = sqlite3_step(stmt);
        }
        sqlite3_finalize(stmt);
        if (rc != SQLITE_DONE || sqlite3_exec(db, "COMMIT", NULL, NULL, &errmsg) != SQLITE_OK) {
            (void)sqlite3_exec(db, "ROLLBACK", NULL, NULL, NULL);
            set_error(error, error_cap, errmsg != NULL ? errmsg : sqlite3_errmsg(db)); sqlite3_free(errmsg); return -1;
        }
    }
    return 0;
}

int ivhs_store_open(ivhs_store *store, const char *path, const char *migration_dir, char *error, size_t error_cap) {
    if (store == NULL || path == NULL || migration_dir == NULL) return -1;
    memset(store, 0, sizeof(*store));
    if (strlen(path) >= sizeof(store->db_path)) { set_error(error, error_cap, "database path too long"); return -1; }
    (void)snprintf(store->db_path, sizeof(store->db_path), "%s", path);
    if (sqlite3_open_v2(path, &store->db, SQLITE_OPEN_READWRITE | SQLITE_OPEN_CREATE | SQLITE_OPEN_FULLMUTEX, NULL) != SQLITE_OK) {
        set_error(error, error_cap, store->db != NULL ? sqlite3_errmsg(store->db) : "cannot open database");
        ivhs_store_close(store); return -1;
    }
    (void)sqlite3_busy_timeout(store->db, 5000);
    if (sqlite3_exec(store->db, "PRAGMA journal_mode=WAL; PRAGMA synchronous=FULL; PRAGMA foreign_keys=ON; PRAGMA trusted_schema=OFF; CREATE TABLE IF NOT EXISTS _ivhs_migrations(migration_id TEXT PRIMARY KEY, checksum TEXT NOT NULL, applied_at TEXT NOT NULL DEFAULT (strftime('%Y-%m-%dT%H:%M:%fZ','now')));", NULL, NULL, NULL) != SQLITE_OK) {
        set_error(error, error_cap, sqlite3_errmsg(store->db)); ivhs_store_close(store); return -1;
    }
    if (apply_migrations(store->db, migration_dir, error, error_cap) != 0) { ivhs_store_close(store); return -1; }
    return 0;
}

void ivhs_store_close(ivhs_store *store) {
    if (store == NULL) return;
    if (store->db != NULL) sqlite3_close_v2(store->db);
    store->db = NULL;
}

static int event_insert(ivhs_store *store, const char *tenant, const char *type, const char *collection, const char *id, const char *payload) {
    sqlite3_stmt *stmt = NULL;
    int rc = sqlite3_prepare_v2(store->db, "INSERT INTO event_log(tenant_id,event_type,collection,resource_id,payload) VALUES(?1,?2,?3,?4,?5)", -1, &stmt, NULL);
    if (rc != SQLITE_OK) return -1;
    sqlite3_bind_text(stmt, 1, tenant, -1, SQLITE_TRANSIENT);
    sqlite3_bind_text(stmt, 2, type, -1, SQLITE_TRANSIENT);
    if (collection != NULL) sqlite3_bind_text(stmt, 3, collection, -1, SQLITE_TRANSIENT); else sqlite3_bind_null(stmt, 3);
    if (id != NULL) sqlite3_bind_text(stmt, 4, id, -1, SQLITE_TRANSIENT); else sqlite3_bind_null(stmt, 4);
    sqlite3_bind_text(stmt, 5, payload != NULL ? payload : "{}", -1, SQLITE_TRANSIENT);
    rc = sqlite3_step(stmt); sqlite3_finalize(stmt); return rc == SQLITE_DONE ? 0 : -1;
}


int ivhs_store_validate_json(ivhs_store *store, const uint8_t *json, size_t length) {
    sqlite3_stmt *stmt = NULL;
    int rc, valid;
    if (store == NULL || store->db == NULL || json == NULL || length == 0u || length > IVHS_CLOUD_MAX_BODY || length > (size_t)INT_MAX) return 0;
    if (sqlite3_prepare_v2(store->db, "SELECT json_valid(?1)", -1, &stmt, NULL) != SQLITE_OK) return 0;
    sqlite3_bind_text(stmt, 1, (const char *)json, (int)length, SQLITE_TRANSIENT);
    rc = sqlite3_step(stmt);
    valid = rc == SQLITE_ROW && sqlite3_column_int(stmt, 0) == 1;
    sqlite3_finalize(stmt);
    return valid;
}

int ivhs_store_put_record(ivhs_store *store, const char *tenant, const char *collection,
                          const char *id, const char *json, int64_t *version_out) {
    sqlite3_stmt *stmt = NULL;
    int rc;
    if (store == NULL || store->db == NULL || !ivhs_valid_name(tenant, 64u) ||
        !ivhs_valid_name(collection, 96u) || !ivhs_valid_name(id, 128u) || json == NULL) return -1;
    if (sqlite3_exec(store->db, "BEGIN IMMEDIATE", NULL, NULL, NULL) != SQLITE_OK) return -1;
    rc = sqlite3_prepare_v2(store->db,
        "INSERT INTO records(tenant_id,collection,record_id,document) VALUES(?1,?2,?3,?4) "
        "ON CONFLICT(tenant_id,collection,record_id) DO UPDATE SET document=excluded.document,version=records.version+1,updated_at=strftime('%Y-%m-%dT%H:%M:%fZ','now') RETURNING version",
        -1, &stmt, NULL);
    if (rc != SQLITE_OK) { (void)sqlite3_exec(store->db, "ROLLBACK", NULL, NULL, NULL); return -1; }
    sqlite3_bind_text(stmt, 1, tenant, -1, SQLITE_TRANSIENT);
    sqlite3_bind_text(stmt, 2, collection, -1, SQLITE_TRANSIENT);
    sqlite3_bind_text(stmt, 3, id, -1, SQLITE_TRANSIENT);
    sqlite3_bind_text(stmt, 4, json, -1, SQLITE_TRANSIENT);
    rc = sqlite3_step(stmt);
    if (rc == SQLITE_ROW && version_out != NULL) *version_out = sqlite3_column_int64(stmt, 0);
    sqlite3_finalize(stmt);
    if (rc != SQLITE_ROW || event_insert(store, tenant, "record.upsert", collection, id, "{}") != 0 ||
        sqlite3_exec(store->db, "COMMIT", NULL, NULL, NULL) != SQLITE_OK) {
        (void)sqlite3_exec(store->db, "ROLLBACK", NULL, NULL, NULL);
        return -1;
    }
    return 0;
}

static int append_text(char *out, size_t cap, size_t *used, const char *s) {
    size_t n = strlen(s);
    if (*used >= cap || n >= cap - *used) return -1;
    memcpy(out + *used, s, n); *used += n; out[*used] = '\0'; return 0;
}

int ivhs_store_get_records(ivhs_store *store, const char *tenant, const char *collection, const char *id, size_t limit, char *output, size_t output_cap, size_t *output_len) {
    sqlite3_stmt *stmt = NULL;
    size_t used = 0u;
    int rc, first = 1;
    const char *sql = id != NULL
      ? "SELECT record_id,document,version,updated_at FROM records WHERE tenant_id=?1 AND collection=?2 AND record_id=?3 LIMIT 1"
      : "SELECT record_id,document,version,updated_at FROM records WHERE tenant_id=?1 AND collection=?2 ORDER BY updated_at DESC LIMIT ?3";
    if (store == NULL || store->db == NULL || output == NULL || output_cap < 3u || !ivhs_valid_name(tenant, 64u) || !ivhs_valid_name(collection, 96u)) return -1;
    if (limit == 0u || limit > 200u) limit = 100u;
    if (sqlite3_prepare_v2(store->db, sql, -1, &stmt, NULL) != SQLITE_OK) return -1;
    sqlite3_bind_text(stmt, 1, tenant, -1, SQLITE_TRANSIENT); sqlite3_bind_text(stmt, 2, collection, -1, SQLITE_TRANSIENT);
    if (id != NULL) sqlite3_bind_text(stmt, 3, id, -1, SQLITE_TRANSIENT); else sqlite3_bind_int64(stmt, 3, (sqlite3_int64)limit);
    output[used++] = '['; output[used] = '\0';
    while ((rc = sqlite3_step(stmt)) == SQLITE_ROW) {
        const unsigned char *rid = sqlite3_column_text(stmt, 0), *doc = sqlite3_column_text(stmt, 1), *updated = sqlite3_column_text(stmt, 3);
        char prefix[256];
        int n;
        if (!first && append_text(output, output_cap, &used, ",") != 0) { sqlite3_finalize(stmt); return -1; }
        n = snprintf(prefix, sizeof(prefix), "{\"id\":\"%s\",\"version\":%lld,\"updated_at\":\"%s\",\"document\":", rid != NULL ? (const char *)rid : "", (long long)sqlite3_column_int64(stmt, 2), updated != NULL ? (const char *)updated : "");
        if (n < 0 || (size_t)n >= sizeof(prefix) || append_text(output, output_cap, &used, prefix) != 0 || append_text(output, output_cap, &used, doc != NULL ? (const char *)doc : "null") != 0 || append_text(output, output_cap, &used, "}") != 0) { sqlite3_finalize(stmt); return -1; }
        first = 0;
    }
    sqlite3_finalize(stmt);
    if (rc != SQLITE_DONE || append_text(output, output_cap, &used, "]") != 0) return -1;
    if (output_len != NULL) *output_len = used;
    return 0;
}

int ivhs_store_delete_record(ivhs_store *store, const char *tenant, const char *collection,
                             const char *id, int *deleted) {
    sqlite3_stmt *stmt = NULL;
    int rc, changed = 0;
    if (store == NULL || store->db == NULL || !ivhs_valid_name(tenant, 64u) ||
        !ivhs_valid_name(collection, 96u) || !ivhs_valid_name(id, 128u)) return -1;
    if (sqlite3_exec(store->db, "BEGIN IMMEDIATE", NULL, NULL, NULL) != SQLITE_OK) return -1;
    if (sqlite3_prepare_v2(store->db, "DELETE FROM records WHERE tenant_id=?1 AND collection=?2 AND record_id=?3", -1, &stmt, NULL) != SQLITE_OK) {
        (void)sqlite3_exec(store->db, "ROLLBACK", NULL, NULL, NULL); return -1;
    }
    sqlite3_bind_text(stmt, 1, tenant, -1, SQLITE_TRANSIENT);
    sqlite3_bind_text(stmt, 2, collection, -1, SQLITE_TRANSIENT);
    sqlite3_bind_text(stmt, 3, id, -1, SQLITE_TRANSIENT);
    rc = sqlite3_step(stmt);
    changed = sqlite3_changes(store->db);
    sqlite3_finalize(stmt);
    if (rc != SQLITE_DONE || (changed > 0 && event_insert(store, tenant, "record.delete", collection, id, "{}") != 0) ||
        sqlite3_exec(store->db, "COMMIT", NULL, NULL, NULL) != SQLITE_OK) {
        (void)sqlite3_exec(store->db, "ROLLBACK", NULL, NULL, NULL); return -1;
    }
    if (deleted != NULL) *deleted = changed;
    return 0;
}

static int valid_content_type(const char *value) {
    size_t i, n;
    if (value == NULL) return 0;
    n = strlen(value);
    if (n == 0u || n > 63u) return 0;
    for (i = 0u; i < n; ++i) {
        unsigned char c = (unsigned char)value[i];
        if (c < 0x20u || c > 0x7eu) return 0;
    }
    return 1;
}

int ivhs_store_put_object(ivhs_store *store, const char *tenant, const char *bucket,
                          const char *key, const char *content_type,
                          const uint8_t *data, size_t len) {
    sqlite3_stmt *stmt = NULL;
    char digest[32];
    int rc;
    if (store == NULL || store->db == NULL || !ivhs_valid_name(tenant, 64u) ||
        !ivhs_valid_name(bucket, 64u) || !ivhs_valid_name(key, 200u) ||
        !valid_content_type(content_type) || (len > 0u && data == NULL) || len > IVHS_CLOUD_MAX_BODY) return -1;
    (void)snprintf(digest, sizeof(digest), "%016llx", (unsigned long long)ivhs_hash64(data, len));
    if (sqlite3_exec(store->db, "BEGIN IMMEDIATE", NULL, NULL, NULL) != SQLITE_OK) return -1;
    rc = sqlite3_prepare_v2(store->db,
        "INSERT INTO objects(tenant_id,bucket,object_key,content_type,body,byte_length,digest64) VALUES(?1,?2,?3,?4,?5,?6,?7) "
        "ON CONFLICT(tenant_id,bucket,object_key) DO UPDATE SET content_type=excluded.content_type,body=excluded.body,byte_length=excluded.byte_length,digest64=excluded.digest64,updated_at=strftime('%Y-%m-%dT%H:%M:%fZ','now')",
        -1, &stmt, NULL);
    if (rc != SQLITE_OK) { (void)sqlite3_exec(store->db, "ROLLBACK", NULL, NULL, NULL); return -1; }
    sqlite3_bind_text(stmt, 1, tenant, -1, SQLITE_TRANSIENT);
    sqlite3_bind_text(stmt, 2, bucket, -1, SQLITE_TRANSIENT);
    sqlite3_bind_text(stmt, 3, key, -1, SQLITE_TRANSIENT);
    sqlite3_bind_text(stmt, 4, content_type, -1, SQLITE_TRANSIENT);
    if (len == 0u) sqlite3_bind_zeroblob64(stmt, 5, 0u);
    else sqlite3_bind_blob64(stmt, 5, data, (sqlite3_uint64)len, SQLITE_TRANSIENT);
    sqlite3_bind_int64(stmt, 6, (sqlite3_int64)len);
    sqlite3_bind_text(stmt, 7, digest, -1, SQLITE_TRANSIENT);
    rc = sqlite3_step(stmt);
    sqlite3_finalize(stmt);
    if (rc != SQLITE_DONE || event_insert(store, tenant, "storage.put", bucket, key, "{}") != 0 ||
        sqlite3_exec(store->db, "COMMIT", NULL, NULL, NULL) != SQLITE_OK) {
        (void)sqlite3_exec(store->db, "ROLLBACK", NULL, NULL, NULL); return -1;
    }
    return 0;
}

int ivhs_store_get_object(ivhs_store *store, const char *tenant, const char *bucket, const char *key, uint8_t *data, size_t cap, size_t *len, char *content_type, size_t content_type_cap) {
    sqlite3_stmt *stmt = NULL;
    int rc;
    if (store == NULL || store->db == NULL || !ivhs_valid_name(tenant, 64u) || !ivhs_valid_name(bucket, 64u) || !ivhs_valid_name(key, 200u)) return -1;
    if (sqlite3_prepare_v2(store->db, "SELECT content_type,body,byte_length FROM objects WHERE tenant_id=?1 AND bucket=?2 AND object_key=?3", -1, &stmt, NULL) != SQLITE_OK) return -1;
    sqlite3_bind_text(stmt, 1, tenant, -1, SQLITE_TRANSIENT); sqlite3_bind_text(stmt, 2, bucket, -1, SQLITE_TRANSIENT); sqlite3_bind_text(stmt, 3, key, -1, SQLITE_TRANSIENT);
    rc = sqlite3_step(stmt);
    if (rc != SQLITE_ROW) { sqlite3_finalize(stmt); return -1; }
    {
        const unsigned char *ct = sqlite3_column_text(stmt, 0);
        const void *blob = sqlite3_column_blob(stmt, 1);
        int bytes = sqlite3_column_bytes(stmt, 1);
        if (bytes < 0 || (size_t)bytes > cap || (size_t)bytes > IVHS_CLOUD_MAX_BODY || (ct == NULL ? 0 : strlen((const char *)ct)) >= content_type_cap) { sqlite3_finalize(stmt); return -2; }
        if (bytes > 0 && data != NULL) memcpy(data, blob, (size_t)bytes);
        if (content_type != NULL && content_type_cap > 0u) (void)snprintf(content_type, content_type_cap, "%s", ct != NULL ? (const char *)ct : "application/octet-stream");
        if (len != NULL) *len = (size_t)bytes;
    }
    sqlite3_finalize(stmt); return 0;
}

int ivhs_store_events(ivhs_store *store, const char *tenant, int64_t after, size_t limit, char *output, size_t output_cap, size_t *output_len) {
    sqlite3_stmt *stmt = NULL;
    size_t used = 0u;
    int rc, first = 1;
    if (store == NULL || store->db == NULL || output == NULL || output_cap < 3u || !ivhs_valid_name(tenant, 64u)) return -1;
    if (limit == 0u || limit > IVHS_CLOUD_MAX_EVENTS) limit = 100u;
    if (sqlite3_prepare_v2(store->db, "SELECT sequence,event_type,collection,resource_id,payload,created_at FROM event_log WHERE tenant_id=?1 AND sequence>?2 ORDER BY sequence LIMIT ?3", -1, &stmt, NULL) != SQLITE_OK) return -1;
    sqlite3_bind_text(stmt, 1, tenant, -1, SQLITE_TRANSIENT); sqlite3_bind_int64(stmt, 2, (sqlite3_int64)after); sqlite3_bind_int64(stmt, 3, (sqlite3_int64)limit);
    output[used++]='['; output[used]='\0';
    while ((rc = sqlite3_step(stmt)) == SQLITE_ROW) {
        char row[2048];
        const unsigned char *type=sqlite3_column_text(stmt,1), *collection=sqlite3_column_text(stmt,2), *rid=sqlite3_column_text(stmt,3), *payload=sqlite3_column_text(stmt,4), *created=sqlite3_column_text(stmt,5);
        int n = snprintf(row,sizeof(row),"%s{\"sequence\":%lld,\"type\":\"%s\",\"collection\":%s%s%s,\"id\":%s%s%s,\"payload\":%s,\"created_at\":\"%s\"}", first?"":",",(long long)sqlite3_column_int64(stmt,0),type?(const char*)type:"",collection?"\"":"null",collection?(const char*)collection:"",collection?"\"":"",rid?"\"":"null",rid?(const char*)rid:"",rid?"\"":"",payload?(const char*)payload:"{}",created?(const char*)created:"");
        if(n<0 || (size_t)n>=sizeof(row) || append_text(output,output_cap,&used,row)!=0){sqlite3_finalize(stmt);return -1;} first=0;
    }
    sqlite3_finalize(stmt);
    if(rc!=SQLITE_DONE || append_text(output,output_cap,&used,"]")!=0)return -1;
    if(output_len!=NULL)*output_len=used;
    return 0;
}