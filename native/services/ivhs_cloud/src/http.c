#include "ivhs_cloud.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include <strings.h>

static void response_set(ivhs_http_response *r, int status, const char *type, const void *body, size_t length) {
    r->status = status;
    (void)snprintf(r->content_type, sizeof(r->content_type), "%s", type != NULL ? type : "application/json");
    r->body = (uint8_t *)malloc(length > 0u ? length : 1u);
    r->body_len = length;
    if (r->body != NULL && length > 0u) memcpy(r->body, body, length);
}

static void response_json(ivhs_http_response *r, int status, const char *json) {
    response_set(r, status, "application/json; charset=utf-8", json, strlen(json));
}

void ivhs_http_response_free(ivhs_http_response *response) {
    if (response == NULL) return;
    free(response->body); response->body = NULL; response->body_len = 0u;
}

static int parse_size(const char *value, size_t *out) {
    char *end = NULL;
    unsigned long long n;
    if (value == NULL || *value == '\0') return -1;
    n = strtoull(value, &end, 10);
    if (end == value || *end != '\0' || n > (unsigned long long)SIZE_MAX) return -1;
    *out = (size_t)n; return 0;
}

int ivhs_http_parse(const uint8_t *raw, size_t raw_len, ivhs_http_request *request, size_t *consumed, char *error, size_t error_cap) {
    const char *data = (const char *)raw;
    const char *end = NULL, *line_end, *p;
    size_t header_len, content_length = 0u;
    int have_length = 0;
    if (raw == NULL || request == NULL) return -1;
    memset(request, 0, sizeof(*request));
    for (p = data; (size_t)(p - data) + 3u < raw_len; ++p) {
        if (p[0] == '\r' && p[1] == '\n' && p[2] == '\r' && p[3] == '\n') { end = p; break; }
    }
    if (end == NULL) return 1;
    header_len = (size_t)(end - data);
    if (header_len > IVHS_CLOUD_MAX_HEADERS) { (void)snprintf(error,error_cap,"headers too large"); return -1; }
    line_end = strstr(data, "\r\n");
    if (line_end == NULL || line_end > end) { (void)snprintf(error,error_cap,"invalid request line"); return -1; }
    {
        char line[1200], version[16], target[1100];
        size_t n = (size_t)(line_end - data);
        char *space1, *space2;
        if (n >= sizeof(line)) return -1;
        memcpy(line,data,n); line[n]='\0';
        space1=strchr(line,' '); if(space1==NULL)return -1; *space1++='\0';
        space2=strchr(space1,' '); if(space2==NULL)return -1; *space2++='\0';
        if (strlen(line) >= sizeof(request->method) || strlen(space1) >= sizeof(target)) { (void)snprintf(error,error_cap,"request target too long"); return -1; }
        memcpy(request->method,line,strlen(line)+1u);
        (void)snprintf(target,sizeof(target),"%s",space1);
        (void)snprintf(version,sizeof(version),"%s",space2);
        if (strcmp(version,"HTTP/1.1")!=0 && strcmp(version,"HTTP/1.0")!=0) { (void)snprintf(error,error_cap,"unsupported HTTP version"); return -1; }
        if (strncmp(target,"http://",7u)==0 || strncmp(target,"https://",8u)==0 || target[0]!='/') { (void)snprintf(error,error_cap,"absolute-form target is not supported"); return -1; }
        {
            char *q=strchr(target,'?');
            if(q!=NULL){*q++='\0';(void)snprintf(request->query,sizeof(request->query),"%s",q);}
            if (strlen(target) >= sizeof(request->path)) { (void)snprintf(error,error_cap,"path too long"); return -1; }
            memcpy(request->path,target,strlen(target)+1u);
        }
    }
    p = line_end + 2;
    while (p < end) {
        const char *next = strstr(p,"\r\n");
        const char *colon;
        size_t n;
        if(next==NULL || next>end)break;
        if(next==p)break;
        colon=memchr(p,':',(size_t)(next-p));
        if(colon==NULL){(void)snprintf(error,error_cap,"malformed header");return -1;}
        n=(size_t)(colon-p);
        if(n==14u && strncasecmp(p,"Content-Length",14u)==0){
            char value[32]; size_t vn=(size_t)(next-colon-1); if(have_length || vn>=sizeof(value))return -1;
            memcpy(value,colon+1,vn);value[vn]='\0'; while(value[0]==' ')memmove(value,value+1,strlen(value));
            if(parse_size(value,&content_length)!=0 || content_length>IVHS_CLOUD_MAX_BODY){(void)snprintf(error,error_cap,"invalid or oversized Content-Length");return -1;} have_length=1;
        } else if(n==13u && strncasecmp(p,"Authorization",13u)==0){
            size_t vn=(size_t)(next-colon-1); const char *v=colon+1; while(v<next&&*v==' ')++v;vn=(size_t)(next-v); if(vn>=sizeof(request->authorization))return -1;memcpy(request->authorization,v,vn);request->authorization[vn]='\0';
        } else if(n==12u && strncasecmp(p,"Content-Type",12u)==0){
            size_t vn=(size_t)(next-colon-1); const char *v=colon+1; while(v<next&&*v==' ')++v;vn=(size_t)(next-v); if(vn>=sizeof(request->content_type))return -1;memcpy(request->content_type,v,vn);request->content_type[vn]='\0';
        } else if(n==17u && strncasecmp(p,"Transfer-Encoding",17u)==0){
            (void)snprintf(error,error_cap,"Transfer-Encoding is not supported");return -1;
        }
        p=next+2;
    }
    if(!have_length)content_length=0u;
    if(raw_len < header_len+4u+content_length)return 1;
    request->content_length=content_length;
    request->body=(uint8_t *)(uintptr_t)(raw+header_len+4u);
    if(consumed!=NULL)*consumed=header_len+4u+content_length;
    return 0;
}

static const char *query_value(const char *query, const char *name, char *out, size_t cap) {
    size_t n=strlen(name);
    const char *p=query;
    while(p!=NULL&&*p!='\0'){
        const char *eq=strchr(p,'='), *amp=strchr(p,'&');
        size_t key_len, val_len;
        if(eq==NULL||(amp!=NULL&&eq>amp))return NULL;
        key_len=(size_t)(eq-p); val_len=amp!=NULL?(size_t)(amp-eq-1):strlen(eq+1);
        if(key_len==n&&memcmp(p,name,n)==0){if(val_len>=cap)return NULL;memcpy(out,eq+1,val_len);out[val_len]='\0';return out;}
        p=amp!=NULL?amp+1:NULL;
    }
    return NULL;
}

static int json_string_field(const uint8_t *body, size_t length, const char *key, char *out, size_t cap) {
    char needle[96];
    const uint8_t *p, *end=body+length;
    int n=snprintf(needle,sizeof(needle),"\"%s\"",key);
    if(n<0||(size_t)n>=sizeof(needle))return -1;
    for(p=body;p+(size_t)n<end;++p){
        if(memcmp(p,needle,(size_t)n)==0){
            const uint8_t *v=p+(size_t)n;
            while (v < end && isspace(*v)) ++v;
            if (v >= end || *v++ != ':') return -1;
            while (v < end && isspace(*v)) ++v;
            if (v >= end || *v++ != '\"') return -1;
            {
                size_t used=0u; int escaped=0;
                while(v<end){unsigned char c=*v++;if(escaped){if(c=='"'||c=='\\'||c=='/'){}else if(c=='n')c='\n';else if(c=='r')c='\r';else if(c=='t')c='\t';else return -1;escaped=0;}else if(c=='\\'){escaped=1;continue;}else if(c=='"'){out[used]='\0';return 0;}if(used+1u>=cap)return -1;out[used++]=(char)c;}
            }
            return -1;
        }
    }
    return -1;
}

static int json_object_field(const uint8_t *body,size_t length,const char *key,char *out,size_t cap){
    char needle[96];const uint8_t *p,*end=body+length;int n=snprintf(needle,sizeof(needle),"\"%s\"",key);
    if(n<0||(size_t)n>=sizeof(needle))return -1;
    for(p=body;p+(size_t)n<end;++p){if(memcmp(p,needle,(size_t)n)==0){const uint8_t *v=p+(size_t)n,*start;int depth=0,in_string=0,escape=0;size_t len;while(v<end&&isspace(*v))++v;if(v>=end||*v++!=':')return -1;while(v<end&&isspace(*v))++v;if(v>=end||*v!='{')return -1;start=v;for(;v<end;++v){unsigned char c=*v;if(in_string){if(escape)escape=0;else if(c=='\\')escape=1;else if(c=='"')in_string=0;}else{if(c=='"')in_string=1;else if(c=='{')++depth;else if(c=='}'){--depth;if(depth==0){++v;len=(size_t)(v-start);if(len>=cap)return -1;memcpy(out,start,len);out[len]='\0';return 0;}}}}return -1;}}
    return -1;
}

static int require_scope(const ivhs_token_record *token,uint32_t scope){return token!=NULL&&((token->scopes&scope)==scope || (token->scopes&IVHS_SCOPE_ADMIN)!=0u);}

static int split_storage_path(const char *path,char *bucket,size_t bucket_cap,char *key,size_t key_cap){
    const char *prefix = "/v1/storage/", *p = path, *slash;
    size_t a, b;
    if (strncmp(path, prefix, strlen(prefix)) != 0) return -1;
    p += strlen(prefix);
    slash = strchr(p, '/');
    if (slash == NULL) return -1;
    a = (size_t)(slash - p);
    b = strlen(slash + 1);
    if (a == 0u || a >= bucket_cap || b == 0u || b >= key_cap || strchr(slash + 1, '/') != NULL) return -1;
    memcpy(bucket, p, a); bucket[a] = '\0';
    memcpy(key, slash + 1, b + 1u);
    return ivhs_valid_name(bucket, 64u) && ivhs_valid_name(key, 200u) ? 0 : -1;
}

int ivhs_handle_request(ivhs_store *store,const ivhs_auth_store *auth,const ivhs_edge_registry *edges,const ivhs_http_request *req,ivhs_http_response *res){
    const ivhs_token_record *token;char collection[128],id[160],json[IVHS_CLOUD_MAX_BODY+1u],bucket[80],key[220],query_val[256],out[IVHS_CLOUD_MAX_RESPONSE];size_t out_len=0u,limit=100u;int rc;
    if(req==NULL||res==NULL)return -1;
    memset(res,0,sizeof(*res));
    if(strcmp(req->method,"GET")==0&&strcmp(req->path,"/health")==0){response_json(res,200,"{\"status\":\"ok\",\"service\":\"ivhs-cloud-core\",\"abi\":1}");return 0;}
    token=ivhs_authenticate(auth,req->authorization);if(token==NULL){response_json(res,401,"{\"error\":\"unauthorized\"}");return 0;}
    if(strcmp(req->path,"/v1/db/records")==0){
        if(strcmp(req->method,"POST")==0){int64_t version=0;if(!require_scope(token,IVHS_SCOPE_WRITE)){response_json(res,403,"{\"error\":\"forbidden\"}");return 0;}if(!ivhs_store_validate_json(store,req->body,req->content_length)){response_json(res,400,"{\"error\":\"invalid JSON body\"}");return 0;}if(json_string_field(req->body,req->content_length,"collection",collection,sizeof(collection))!=0||json_string_field(req->body,req->content_length,"id",id,sizeof(id))!=0||json_object_field(req->body,req->content_length,"document",json,sizeof(json))!=0){response_json(res,400,"{\"error\":\"expected collection, id and document object\"}");return 0;}rc=ivhs_store_put_record(store,token->tenant,collection,id,json,&version);if(rc!=0){response_json(res,400,"{\"error\":\"record rejected\"}");return 0;}char body[96];(void)snprintf(body,sizeof(body),"{\"ok\":true,\"version\":%lld}",(long long)version);response_json(res,200,body);return 0;}
        if(strcmp(req->method,"GET")==0){if(!require_scope(token,IVHS_SCOPE_READ)){response_json(res,403,"{\"error\":\"forbidden\"}");return 0;}if(query_value(req->query,"collection",collection,sizeof(collection))==NULL||!ivhs_valid_name(collection,96u)){response_json(res,400,"{\"error\":\"collection is required\"}");return 0;}if(query_value(req->query,"id",id,sizeof(id))==NULL)id[0]='\0';if(query_value(req->query,"limit",query_val,sizeof(query_val))!=NULL && parse_size(query_val,&limit)!=0){response_json(res,400,"{\"error\":\"invalid limit\"}");return 0;}if(ivhs_store_get_records(store,token->tenant,collection,id[0]!='\0'?id:NULL,limit,out,sizeof(out),&out_len)!=0){response_json(res,500,"{\"error\":\"query failed\"}");return 0;}response_set(res,200,"application/json; charset=utf-8",out,out_len);return 0;}
        if(strcmp(req->method,"DELETE")==0){int deleted=0;if(!require_scope(token,IVHS_SCOPE_WRITE)){response_json(res,403,"{\"error\":\"forbidden\"}");return 0;}if(query_value(req->query,"collection",collection,sizeof(collection))==NULL||query_value(req->query,"id",id,sizeof(id))==NULL){response_json(res,400,"{\"error\":\"collection and id are required\"}");return 0;}if(ivhs_store_delete_record(store,token->tenant,collection,id,&deleted)!=0){response_json(res,500,"{\"error\":\"delete failed\"}");return 0;}response_json(res,200,deleted?"{\"deleted\":true}":"{\"deleted\":false}");return 0;}
    }
    if(strncmp(req->path,"/v1/storage/",12u)==0){
        if(split_storage_path(req->path,bucket,sizeof(bucket),key,sizeof(key))!=0){response_json(res,400,"{\"error\":\"invalid object path\"}");return 0;}
        if(strcmp(req->method,"PUT")==0){const char *ct=req->content_type[0]?req->content_type:"application/octet-stream";if(!require_scope(token,IVHS_SCOPE_STORAGE)){response_json(res,403,"{\"error\":\"forbidden\"}");return 0;}if(ivhs_store_put_object(store,token->tenant,bucket,key,ct,req->body,req->content_length)!=0){response_json(res,400,"{\"error\":\"object rejected\"}");return 0;}response_json(res,200,"{\"stored\":true}");return 0;}
        if(strcmp(req->method,"GET")==0){uint8_t *data=(uint8_t*)malloc(IVHS_CLOUD_MAX_BODY);char ct[128];size_t len=0u;if(!require_scope(token,IVHS_SCOPE_STORAGE)){free(data);response_json(res,403,"{\"error\":\"forbidden\"}");return 0;}if(data==NULL){response_json(res,500,"{\"error\":\"allocation failed\"}");return 0;}rc=ivhs_store_get_object(store,token->tenant,bucket,key,data,IVHS_CLOUD_MAX_BODY,&len,ct,sizeof(ct));if(rc!=0){free(data);response_json(res,404,"{\"error\":\"object not found\"}");return 0;}response_set(res,200,ct,data,len);free(data);return 0;}
    }
    if(strcmp(req->path,"/v1/realtime/events")==0&&strcmp(req->method,"GET")==0){int64_t after=0;if(!require_scope(token,IVHS_SCOPE_READ)){response_json(res,403,"{\"error\":\"forbidden\"}");return 0;}if(query_value(req->query,"after",query_val,sizeof(query_val))!=NULL){char *end=NULL;long long v=strtoll(query_val,&end,10);if(end==query_val||*end!='\0'||v<0){response_json(res,400,"{\"error\":\"invalid event cursor\"}");return 0;}after=(int64_t)v;}if(query_value(req->query,"limit",query_val,sizeof(query_val))!=NULL && parse_size(query_val,&limit)!=0){response_json(res,400,"{\"error\":\"invalid limit\"}");return 0;}if(ivhs_store_events(store,token->tenant,after,limit,out,sizeof(out),&out_len)!=0){response_json(res,500,"{\"error\":\"event query failed\"}");return 0;}response_set(res,200,"application/json; charset=utf-8",out,out_len);return 0;}
    if(strncmp(req->path,"/v1/functions/",14u)==0&&strcmp(req->method,"POST")==0){const char *name=req->path+14u;uint8_t *output=(uint8_t*)malloc(IVHS_CLOUD_MAX_BODY);size_t len=0u;if(!require_scope(token,IVHS_SCOPE_FUNCTIONS)){free(output);response_json(res,403,"{\"error\":\"forbidden\"}");return 0;}if(!ivhs_valid_name(name,63u)||output==NULL){free(output);response_json(res,400,"{\"error\":\"invalid function\"}");return 0;}rc=ivhs_edge_invoke(edges,name,token->tenant,req->body,req->content_length,output,IVHS_CLOUD_MAX_BODY,&len);if(rc!=0){free(output);response_json(res,404,"{\"error\":\"function unavailable or failed\"}");return 0;}response_set(res,200,"application/octet-stream",output,len);free(output);return 0;}
    response_json(res,404,"{\"error\":\"not_found\"}");return 0;
}