#include "dak/polyglot/intake.h"

#include <ctype.h>
#include <stdio.h>
#include <string.h>

#define TAG_LIMIT 128u

typedef struct parser {
    const uint8_t *s;
    size_t n;
    size_t p;
    uint32_t tokens;
    uint32_t depth;
    size_t error;
} parser;

static void message(dak_polyglot_result *r, const char *s)
{
    (void)snprintf(r->message, sizeof r->message, "%s", s);
}

static int eq(const uint8_t *s, size_t n, const char *word)
{
    size_t i;
    if (strlen(word) != n) return 0;
    for (i = 0; i < n; ++i)
        if (tolower((unsigned char)s[i]) != tolower((unsigned char)word[i])) return 0;
    return 1;
}

static int has(const uint8_t *s, size_t n, const char *word)
{
    size_t i, m = strlen(word);
    if (m > n) return 0;
    for (i = 0; i + m <= n; ++i) if (eq(s + i, m, word)) return 1;
    return 0;
}

static int utf8(const uint8_t *s, size_t n, size_t *bad)
{
    size_t i = 0;
    while (i < n) {
        uint8_t c = s[i];
        size_t count, j;
        uint32_t cp, min;
        if (c == 0) { *bad = i; return 0; }
        if (c < 0x80) { ++i; continue; }
        if ((c & 0xe0) == 0xc0) { count = 1; cp = c & 0x1f; min = 0x80; }
        else if ((c & 0xf0) == 0xe0) { count = 2; cp = c & 0x0f; min = 0x800; }
        else if ((c & 0xf8) == 0xf0) { count = 3; cp = c & 7; min = 0x10000; }
        else { *bad = i; return 0; }
        if (count > n - i - 1) { *bad = i; return 0; }
        for (j = 1; j <= count; ++j) {
            if ((s[i+j] & 0xc0) != 0x80) { *bad = i+j; return 0; }
            cp = (cp << 6) | (uint32_t)(s[i+j] & 0x3f);
        }
        if (cp < min || cp > 0x10ffff || (cp >= 0xd800 && cp <= 0xdfff)) { *bad = i; return 0; }
        i += count + 1;
    }
    return 1;
}

static int space(uint8_t c)
{
    return c == ' ' || c == '\t' || c == '\r' || c == '\n' || c == '\f';
}

static int namechar(uint8_t c)
{
    return isalnum((unsigned char)c) || c == '-' || c == '_' || c == ':';
}

static int blocked_tag(const uint8_t *s, size_t n)
{
    static const char *const words[] = {
        "script", "style", "iframe", "frame", "frameset", "object", "embed", "applet",
        "base", "portal", "form", "meta", "link", "svg", "math", "foreignobject",
        "audio", "video", "source", "track"
    };
    size_t i;
    for (i = 0; i < sizeof words / sizeof words[0]; ++i) if (eq(s, n, words[i])) return 1;
    return 0;
}

static int void_tag(const uint8_t *s, size_t n)
{
    static const char *const words[] = {"area", "basefont", "br", "col", "embed", "hr", "img", "input", "link", "meta", "param", "source", "track", "wbr"};
    size_t i;
    for (i = 0; i < sizeof words / sizeof words[0]; ++i) if (eq(s, n, words[i])) return 1;
    return 0;
}

static int unsafe_url(const uint8_t *s, size_t n)
{
    size_t i = 0;
    while (i < n && space(s[i])) ++i;
    if (i + 1 < n && ((s[i] == '/' && s[i+1] == '/') || (s[i] == '\\' && s[i+1] == '\\'))) return 1;
    for (; i < n; ++i) {
        if (s[i] == ':' || s[i] == '&' || s[i] == '\\' || s[i] < 0x20) return 1;
        if (s[i] == '/' || s[i] == '?' || s[i] == '#') break;
    }
    return has(s, n, "javascript:") || has(s, n, "data:") || has(s, n, "http:") || has(s, n, "https:") || has(s, n, "file:");
}

static dak_polyglot_status html(const uint8_t *s, size_t n, dak_polyglot_result *r)
{
    const uint8_t *stack[TAG_LIMIT];
    size_t lens[TAG_LIMIT], top = 0, p = 0;
    uint32_t tags = 0;
    while (p < n) {
        size_t start, len;
        int close = 0, self = 0;
        if (s[p] != '<') { ++p; continue; }
        if (p + 4 <= n && memcmp(s+p, "<!--", 4) == 0) {
            size_t q = p + 4;
            while (q + 3 <= n && memcmp(s+q, "-->", 3) != 0) ++q;
            if (q + 3 > n) { r->error_offset=p; message(r,"unterminated HTML comment"); return DAK_POLYGLOT_INVALID_SOURCE; }
            p = q + 3; continue;
        }
        if (p + 2 <= n && s[p+1] == '!') {
            while (p < n && s[p] != '>') ++p;
            if (p == n) { r->error_offset=p; message(r,"unterminated HTML declaration"); return DAK_POLYGLOT_INVALID_SOURCE; }
            ++p; continue;
        }
        ++p;
        if (p < n && s[p] == '/') { close = 1; ++p; }
        while (p < n && space(s[p])) ++p;
        start = p;
        while (p < n && namechar(s[p])) ++p;
        len = p - start;
        if (!len) { r->error_offset=p; message(r,"malformed HTML tag name"); return DAK_POLYGLOT_INVALID_SOURCE; }
        if (blocked_tag(s+start,len)) { r->error_offset=start; message(r,"active HTML element denied by static UI profile"); return DAK_POLYGLOT_POLICY_DENIED; }
        if (++tags > DAK_POLYGLOT_MAX_TOKENS) { r->error_offset=start; message(r,"HTML token budget exceeded"); return DAK_POLYGLOT_LIMIT_EXCEEDED; }
        if (close) {
            while (p < n && space(s[p])) ++p;
            if (p >= n || s[p] != '>') { r->error_offset=p; message(r,"malformed closing tag"); return DAK_POLYGLOT_INVALID_SOURCE; }
            if (!top || lens[top-1] != len) { r->error_offset=start; message(r,"closing tag mismatch"); return DAK_POLYGLOT_INVALID_SOURCE; }
            {
                size_t k;
                int same = 1;
                for (k=0;k<len;++k) {
                    if (tolower((unsigned char)stack[top-1][k]) != tolower((unsigned char)s[start+k])) same=0;
                }
                if (!same) { r->error_offset=start; message(r,"closing tag mismatch"); return DAK_POLYGLOT_INVALID_SOURCE; }
            }
            --top; ++p; continue;
        }
        while (p < n && s[p] != '>') {
            size_t a, alen, v, vlen;
            uint8_t quote = 0;
            while (p < n && space(s[p])) ++p;
            if (p >= n) break;
            if (s[p] == '/') { self = 1; ++p; while (p<n && space(s[p])) ++p; break; }
            a = p;
            while (p<n && !space(s[p]) && s[p]!='=' && s[p]!='>' && s[p]!='/') ++p;
            alen = p-a;
            if (!alen) { r->error_offset=p; message(r,"malformed HTML attribute"); return DAK_POLYGLOT_INVALID_SOURCE; }
            if ((alen>=2 && tolower((unsigned char)s[a])=='o' && tolower((unsigned char)s[a+1])=='n') || eq(s+a,alen,"srcdoc") || eq(s+a,alen,"formaction") || eq(s+a,alen,"xlink:href")) {
                r->error_offset=a; message(r,"active HTML attribute denied"); return DAK_POLYGLOT_POLICY_DENIED;
            }
            while (p<n && space(s[p])) ++p;
            if (p<n && s[p]=='=') {
                ++p; while (p<n && space(s[p])) ++p;
                v = p;
                if (p<n && (s[p]=='\'' || s[p]=='"')) {
                    quote = s[p++]; v=p;
                    while (p<n && s[p]!=quote) ++p;
                    if (p>=n) { r->error_offset=v; message(r,"unterminated attribute value"); return DAK_POLYGLOT_INVALID_SOURCE; }
                    vlen=p-v; ++p;
                } else {
                    while (p<n && !space(s[p]) && s[p]!='>') ++p;
                    vlen=p-v;
                }
                if ((eq(s+a,alen,"href") || eq(s+a,alen,"src") || eq(s+a,alen,"action") || eq(s+a,alen,"srcset") || eq(s+a,alen,"poster") || eq(s+a,alen,"data")) && unsafe_url(s+v,vlen)) {
                    r->error_offset=v; message(r,"remote or active URL denied"); return DAK_POLYGLOT_POLICY_DENIED;
                }
                if (eq(s+a,alen,"style") && (has(s+v,vlen,"url(") || has(s+v,vlen,"expression") || has(s+v,vlen,"@import"))) {
                    r->error_offset=v; message(r,"active CSS construct denied"); return DAK_POLYGLOT_POLICY_DENIED;
                }
            }
        }
        if (p>=n || s[p]!='>') { r->error_offset=p; message(r,"unterminated start tag"); return DAK_POLYGLOT_INVALID_SOURCE; }
        ++p;
        if (!self && !void_tag(s+start,len)) {
            if (top>=TAG_LIMIT) { r->error_offset=start; message(r,"HTML nesting limit exceeded"); return DAK_POLYGLOT_LIMIT_EXCEEDED; }
            stack[top]=s+start; lens[top++]=len;
            if (top>r->max_nesting) r->max_nesting=(uint32_t)top;
        }
    }
    if (!tags) { message(r,"HTML contains no markup element"); return DAK_POLYGLOT_INVALID_SOURCE; }
    if (top) { r->error_offset=n; message(r,"HTML document ends with unclosed elements"); return DAK_POLYGLOT_INVALID_SOURCE; }
    r->token_count=tags; message(r,"restricted static HTML structure validated; renderer sanitizer required before display");
    return DAK_POLYGLOT_OK;
}

static void skip_json(parser *p)
{
    while (p->p < p->n && (p->s[p->p]==' ' || p->s[p->p]=='\t' || p->s[p->p]=='\r' || p->s[p->p]=='\n')) ++p->p;
}

static int token(parser *p)
{
    if (p->tokens >= DAK_POLYGLOT_MAX_TOKENS) { p->error=p->p; return 0; }
    ++p->tokens; return 1;
}

static int hex4(parser *p, uint32_t *v)
{
    unsigned i; uint32_t x=0;
    if (p->n-p->p<4) { p->error=p->p; return 0; }
    for(i=0;i<4;++i) {
        uint8_t c=p->s[p->p++];
        if(c>='0'&&c<='9') x=(x<<4)|(uint32_t)(c-'0');
        else if(c>='a'&&c<='f') x=(x<<4)|(uint32_t)(c-'a'+10);
        else if(c>='A'&&c<='F') x=(x<<4)|(uint32_t)(c-'A'+10);
        else { p->error=p->p-1; return 0; }
    }
    *v=x; return 1;
}

static int jstring(parser *p)
{
    if (p->p >= p->n || p->s[p->p] != '"') { p->error = p->p; return 0; }
    ++p->p;
    while (p->p < p->n) {
        uint8_t c = p->s[p->p++];
        if (c == '"') return token(p);
        if (c < 0x20) { p->error = p->p - 1; return 0; }
        if (c == '\\') {
            uint8_t e;
            uint32_t cp;
            if (p->p >= p->n) { p->error = p->p; return 0; }
            e = p->s[p->p++];
            if (e == '"' || e == '\\' || e == '/' || e == 'b' || e == 'f' || e == 'n' || e == 'r' || e == 't') continue;
            if (e != 'u' || !hex4(p, &cp)) return 0;
            if (cp >= 0xdc00 && cp <= 0xdfff) { p->error = p->p - 4; return 0; }
            if (cp >= 0xd800 && cp <= 0xdbff) {
                uint32_t low;
                if (p->n - p->p < 6 || p->s[p->p] != '\\' || p->s[p->p + 1] != 'u') { p->error = p->p; return 0; }
                p->p += 2;
                if (!hex4(p, &low)) return 0;
                if (low < 0xdc00 || low > 0xdfff) { p->error = p->p - 4; return 0; }
            }
        }
    }
    p->error = p->p;
    return 0;
}

static int jnumber(parser *p)
{
    if (p->s[p->p] == '-') ++p->p;
    if (p->p >= p->n) { p->error = p->p; return 0; }
    if (p->s[p->p] == '0') ++p->p;
    else if (p->s[p->p] >= '1' && p->s[p->p] <= '9') {
        while (p->p < p->n && isdigit((unsigned char)p->s[p->p])) ++p->p;
    } else { p->error = p->p; return 0; }
    if (p->p < p->n && p->s[p->p] == '.') {
        ++p->p;
        if (p->p >= p->n || !isdigit((unsigned char)p->s[p->p])) { p->error = p->p; return 0; }
        while (p->p < p->n && isdigit((unsigned char)p->s[p->p])) ++p->p;
    }
    if (p->p < p->n && (p->s[p->p] == 'e' || p->s[p->p] == 'E')) {
        ++p->p;
        if (p->p < p->n && (p->s[p->p] == '+' || p->s[p->p] == '-')) ++p->p;
        if (p->p >= p->n || !isdigit((unsigned char)p->s[p->p])) { p->error = p->p; return 0; }
        while (p->p < p->n && isdigit((unsigned char)p->s[p->p])) ++p->p;
    }
    return token(p);
}

static int jvalue(parser *p);
static int jarray(parser *p)
{
    ++p->p;
    if (++p->depth > DAK_POLYGLOT_MAX_NESTING) { p->error = p->p; return 0; }
    skip_json(p);
    if (p->p < p->n && p->s[p->p] == ']') { ++p->p; --p->depth; return token(p); }
    for (;;) {
        if (!jvalue(p)) return 0;
        skip_json(p);
        if (p->p >= p->n) { p->error = p->p; return 0; }
        if (p->s[p->p] == ']') { ++p->p; --p->depth; return token(p); }
        if (p->s[p->p++] != ',') { p->error = p->p - 1; return 0; }
        skip_json(p);
    }
}
static int jobject(parser *p)
{
    ++p->p;
    if (++p->depth > DAK_POLYGLOT_MAX_NESTING) { p->error = p->p; return 0; }
    skip_json(p);
    if (p->p < p->n && p->s[p->p] == '}') { ++p->p; --p->depth; return token(p); }
    for (;;) {
        if (!jstring(p)) return 0;
        skip_json(p);
        if (p->p >= p->n || p->s[p->p++] != ':') { p->error = p->p; return 0; }
        skip_json(p);
        if (!jvalue(p)) return 0;
        skip_json(p);
        if (p->p >= p->n) { p->error = p->p; return 0; }
        if (p->s[p->p] == '}') { ++p->p; --p->depth; return token(p); }
        if (p->s[p->p++] != ',') { p->error = p->p - 1; return 0; }
        skip_json(p);
    }
}
static int jvalue(parser *p)
{
    skip_json(p);
    if (p->p >= p->n) { p->error = p->p; return 0; }
    if (p->s[p->p] == '{') return jobject(p);
    if (p->s[p->p] == '[') return jarray(p);
    if (p->s[p->p] == '"') return jstring(p);
    if (p->s[p->p] == '-' || isdigit((unsigned char)p->s[p->p])) return jnumber(p);
    if (p->n - p->p >= 4 && memcmp(p->s + p->p, "true", 4) == 0) { p->p += 4; return token(p); }
    if (p->n - p->p >= 5 && memcmp(p->s + p->p, "false", 5) == 0) { p->p += 5; return token(p); }
    if (p->n - p->p >= 4 && memcmp(p->s + p->p, "null", 4) == 0) { p->p += 4; return token(p); }
    p->error = p->p;
    return 0;
}
static dak_polyglot_status json(const uint8_t *s, size_t n, dak_polyglot_result *r)
{
    parser p = {s, n, 0, 0, 0, 0};
    if (!jvalue(&p)) {
        r->error_offset = p.error;
        message(r, "invalid RFC 8259 JSON value or resource limit exceeded");
        return p.tokens >= DAK_POLYGLOT_MAX_TOKENS ? DAK_POLYGLOT_LIMIT_EXCEEDED : DAK_POLYGLOT_INVALID_SOURCE;
    }
    skip_json(&p);
    if (p.p != n) { r->error_offset = p.p; message(r, "trailing data after JSON value"); return DAK_POLYGLOT_INVALID_SOURCE; }
    r->token_count = p.tokens;
    message(r, "RFC 8259 JSON syntax validated; typed schema and duplicate-key policy remain separate");
    return DAK_POLYGLOT_OK;
}

static int wordchar(uint8_t c) { return isalnum((unsigned char)c) || c == '_' || c == '$'; }
static int sql_forbidden(const uint8_t *s, size_t n)
{
    static const char *const words[] = {"insert", "update", "delete", "merge", "replace", "drop", "alter", "create", "truncate", "attach", "detach", "pragma", "vacuum", "grant", "revoke", "commit", "rollback", "begin", "call", "execute", "exec", "copy", "load_extension", "xp_cmdshell", "into"};
    size_t i;
    for (i = 0; i < sizeof words / sizeof words[0]; ++i) if (eq(s, n, words[i])) return 1;
    return 0;
}
static dak_polyglot_status sql(const uint8_t *s, size_t n, dak_polyglot_result *r)
{
    size_t p = 0, first_start = 0, first_len = 0;
    uint32_t tokens = 0;
    unsigned statements = 0;
    while (p < n) {
        size_t start;
        uint8_t c = s[p];
        if (isspace((unsigned char)c)) { ++p; continue; }
        if (c == '-' && p + 1 < n && s[p+1] == '-') { while (p < n && s[p] != '\n') ++p; continue; }
        if (c == '/' && p + 1 < n && s[p+1] == '*') {
            p += 2;
            while (p + 1 < n && !(s[p] == '*' && s[p+1] == '/')) ++p;
            if (p + 1 >= n) { r->error_offset = p; message(r, "unterminated SQL block comment"); return DAK_POLYGLOT_INVALID_SOURCE; }
            p += 2; continue;
        }
        if (c == '\'' || c == '"' || c == '`') {
            uint8_t q = c; int closed = 0; start = p++;
            while (p < n) {
                if (s[p] == q) { if (p + 1 < n && s[p+1] == q) { p += 2; continue; } ++p; closed = 1; break; }
                ++p;
            }
            if (!closed) { r->error_offset = start; message(r, "unterminated SQL quoted token"); return DAK_POLYGLOT_INVALID_SOURCE; }
            if (++tokens > DAK_POLYGLOT_MAX_TOKENS) { r->error_offset = start; message(r, "SQL token budget exceeded"); return DAK_POLYGLOT_LIMIT_EXCEEDED; }
            continue;
        }
        if (isdigit((unsigned char)c)) {
            start = p++;
            while (p < n && (isdigit((unsigned char)s[p]) || s[p] == '.')) ++p;
            if (++tokens > DAK_POLYGLOT_MAX_TOKENS) { r->error_offset = start; message(r, "SQL token budget exceeded"); return DAK_POLYGLOT_LIMIT_EXCEEDED; }
            continue;
        }
        if (isalpha((unsigned char)c) || c == '_') {
            start = p++;
            while (p < n && wordchar(s[p])) ++p;
            if (first_len == 0) { first_start = start; first_len = p - start; }
            if (sql_forbidden(s + start, p - start)) { r->error_offset = start; message(r, "mutating or host-capable SQL token denied"); return DAK_POLYGLOT_POLICY_DENIED; }
            if (++tokens > DAK_POLYGLOT_MAX_TOKENS) { r->error_offset = start; message(r, "SQL token budget exceeded"); return DAK_POLYGLOT_LIMIT_EXCEEDED; }
            continue;
        }
        if (c == ';') { ++statements; ++p; continue; }
        if (strchr("(),.*+-/%=<>!|&^", (int)c) != NULL) { ++p; if (p < n && ((c == '<' && (s[p] == '>' || s[p] == '=')) || (c == '>' && s[p] == '=') || (c == '!' && s[p] == '=') || (c == '|' && s[p] == '|'))) ++p; if (++tokens > DAK_POLYGLOT_MAX_TOKENS) { r->error_offset = p; message(r, "SQL token budget exceeded"); return DAK_POLYGLOT_LIMIT_EXCEEDED; } continue; }
        if (c == '@' || c == ':' || c == '?') { ++p; while (p < n && wordchar(s[p])) ++p; if (++tokens > DAK_POLYGLOT_MAX_TOKENS) { r->error_offset = p; message(r, "SQL token budget exceeded"); return DAK_POLYGLOT_LIMIT_EXCEEDED; } continue; }
        r->error_offset = p; message(r, "unsupported byte in SQL intake profile"); return DAK_POLYGLOT_INVALID_SOURCE;
    }
    if (!eq(s + first_start, first_len, "select")) { r->error_offset = 0; message(r, "only a single SELECT statement is admitted"); return DAK_POLYGLOT_POLICY_DENIED; }
    if (statements > 1) { r->error_offset = n; message(r, "multiple SQL statements are not admitted"); return DAK_POLYGLOT_POLICY_DENIED; }
    r->token_count = tokens;
    message(r, "single SELECT passed lexical intake; dialect binding and read-only DB capability remain required");
    return DAK_POLYGLOT_OK;
}
static dak_polyglot_status malbolge(const uint8_t *s, size_t n, dak_polyglot_result *r)
{
    size_t i; uint32_t count = 0;
    for (i = 0; i < n; ++i) {
        if (space(s[i])) continue;
        if (s[i] < 33 || s[i] > 126) { r->error_offset = i; message(r, "Malbolge source is outside printable instruction alphabet"); return DAK_POLYGLOT_INVALID_SOURCE; }
        if (++count > DAK_POLYGLOT_MAX_TOKENS) { r->error_offset = i; message(r, "Malbolge instruction budget exceeded"); return DAK_POLYGLOT_LIMIT_EXCEEDED; }
    }
    r->token_count = count;
    message(r, "Malbolge archived and alphabet-checked; no decoder or execution backend is connected");
    return DAK_POLYGLOT_OK;
}
static dak_polyglot_format detect(const uint8_t *s, size_t n)
{
    size_t p = 0;
    while (p < n && isspace((unsigned char)s[p])) ++p;
    if (p == n) return DAK_POLYGLOT_FORMAT_AUTO;
    if (s[p] == '{' || s[p] == '[') return DAK_POLYGLOT_FORMAT_JSON;
    if (s[p] == '<') return DAK_POLYGLOT_FORMAT_HTML;
    if (n - p >= 6 && eq(s + p, 6, "select")) return DAK_POLYGLOT_FORMAT_SQL;
    return DAK_POLYGLOT_FORMAT_AUTO;
}

dak_polyglot_status dak_polyglot_analyze(const dak_polyglot_request *q, dak_polyglot_result *r)
{
    size_t bad = 0; dak_polyglot_status status;
    if (!r) return DAK_POLYGLOT_INVALID_ARGUMENT;
    memset(r, 0, sizeof *r); r->struct_size = (uint32_t)sizeof *r; r->abi_version = DAK_POLYGLOT_ABI_VERSION; r->stage = DAK_POLYGLOT_STAGE_INSPECTED;
    if (!q || q->struct_size != (uint32_t)sizeof *q || q->abi_version != DAK_POLYGLOT_ABI_VERSION || !q->source || !q->source_bytes || q->source_bytes > DAK_POLYGLOT_MAX_SOURCE_BYTES || q->mode > DAK_POLYGLOT_MODE_EXECUTE || q->format > DAK_POLYGLOT_FORMAT_MALBOLGE) {
        r->status = (q && q->source_bytes > DAK_POLYGLOT_MAX_SOURCE_BYTES) ? DAK_POLYGLOT_LIMIT_EXCEEDED : DAK_POLYGLOT_INVALID_ARGUMENT;
        message(r, "invalid request ABI, source, length, format or mode"); return r->status;
    }
    r->requested_mode = q->mode; r->format = q->format == DAK_POLYGLOT_FORMAT_AUTO ? detect(q->source, q->source_bytes) : q->format; r->source_bytes = q->source_bytes;
    if (r->format == DAK_POLYGLOT_FORMAT_AUTO) { r->status = DAK_POLYGLOT_UNSUPPORTED_FORMAT; message(r, "ambiguous source; explicit Malbolge or unknown format required"); return r->status; }
    if (!utf8(q->source, q->source_bytes, &bad)) { r->status = DAK_POLYGLOT_INVALID_SOURCE; r->error_offset = bad; message(r, "invalid UTF-8 or embedded NUL"); return r->status; }
    switch (r->format) {
        case DAK_POLYGLOT_FORMAT_HTML: r->ir_kind = DAK_POLYGLOT_IR_HTML_DOCUMENT; r->required_capabilities = DAK_POLYGLOT_CAP_UI_RENDER; r->possible_effects = DAK_POLYGLOT_EFFECT_UI_RENDER; status = html(q->source, q->source_bytes, r); break;
        case DAK_POLYGLOT_FORMAT_SQL: r->ir_kind = DAK_POLYGLOT_IR_SQL_READ_QUERY; r->required_capabilities = DAK_POLYGLOT_CAP_DATABASE_READ; r->possible_effects = DAK_POLYGLOT_EFFECT_DATABASE_READ; status = sql(q->source, q->source_bytes, r); break;
        case DAK_POLYGLOT_FORMAT_JSON: r->ir_kind = DAK_POLYGLOT_IR_JSON_VALUE; r->required_capabilities = DAK_POLYGLOT_CAP_CONFIG_READ; r->possible_effects = DAK_POLYGLOT_EFFECT_DATA_READ; status = json(q->source, q->source_bytes, r); break;
        case DAK_POLYGLOT_FORMAT_MALBOLGE: r->ir_kind = DAK_POLYGLOT_IR_MALBOLGE_ARCHIVE; r->required_capabilities = DAK_POLYGLOT_CAP_ARCHIVE_READ; status = malbolge(q->source, q->source_bytes, r); break;
        default: status = DAK_POLYGLOT_UNSUPPORTED_FORMAT; message(r, "no registered source intake adapter"); break;
    }
    r->status = status; if (status != DAK_POLYGLOT_OK) return status;
    if (q->mode == DAK_POLYGLOT_MODE_EXECUTE) { r->stage = DAK_POLYGLOT_STAGE_EXECUTION_DENIED; r->status = DAK_POLYGLOT_POLICY_DENIED; r->possible_effects |= DAK_POLYGLOT_EFFECT_CODE_EXECUTION; message(r, "execution denied: source intake never grants runtime or system authority"); return r->status; }
    if (q->mode == DAK_POLYGLOT_MODE_PLAN_IR && r->format != DAK_POLYGLOT_FORMAT_MALBOLGE) { r->stage = DAK_POLYGLOT_STAGE_IR_CANDIDATE; message(r, "syntax intake passed; typed VHS-IR construction and backend emission are separate gates"); }
    return DAK_POLYGLOT_OK;
}
const char *dak_polyglot_format_name(dak_polyglot_format f)
{
    switch (f) { case DAK_POLYGLOT_FORMAT_AUTO: return "auto"; case DAK_POLYGLOT_FORMAT_HTML: return "html"; case DAK_POLYGLOT_FORMAT_SQL: return "sql"; case DAK_POLYGLOT_FORMAT_JSON: return "json"; case DAK_POLYGLOT_FORMAT_MALBOLGE: return "malbolge"; default: return "unknown"; }
}
const char *dak_polyglot_status_name(dak_polyglot_status s)
{
    switch (s) { case DAK_POLYGLOT_OK: return "ok"; case DAK_POLYGLOT_INVALID_ARGUMENT: return "invalid_argument"; case DAK_POLYGLOT_LIMIT_EXCEEDED: return "limit_exceeded"; case DAK_POLYGLOT_INVALID_SOURCE: return "invalid_source"; case DAK_POLYGLOT_UNSUPPORTED_FORMAT: return "unsupported_format"; case DAK_POLYGLOT_POLICY_DENIED: return "policy_denied"; default: return "unknown"; }
}
