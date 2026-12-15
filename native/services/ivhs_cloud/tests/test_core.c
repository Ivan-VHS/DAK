#include "ivhs_cloud.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <sys/stat.h>

#ifndef IVHS_TEST_MIGRATION_DIR
#define IVHS_TEST_MIGRATION_DIR "migrations"
#endif
#ifndef IVHS_TEST_FUNCTIONS_DIR
#define IVHS_TEST_FUNCTIONS_DIR "."
#endif

static int tests_run=0, tests_failed=0;
#define CHECK(expr) do { ++tests_run; if (!(expr)) { ++tests_failed; fprintf(stderr,"FAIL %s:%d: %s\n",__FILE__,__LINE__,#expr); } } while(0)

static int make_temp_dir(char *out,size_t cap){char pattern[]="/tmp/ivhs-cloud-test-XXXXXX";char *p=mkdtemp(pattern);if(p==NULL)return -1;if(strlen(p)>=cap)return -1;(void)snprintf(out,cap,"%s",p);return 0;}

int main(void){
    char directory[256],database[512],error[256],output[8192],health_request[]="GET /health HTTP/1.1\r\nHost: localhost\r\n\r\n";
    ivhs_store store;ivhs_auth_store auth;ivhs_edge_registry edges;ivhs_http_request request;ivhs_http_response response;size_t output_len=0u,consumed=0u;int deleted=0;int64_t version=0;char body[]="{\"collection\":\"notes\",\"id\":\"n1\",\"document\":{\"title\":\"hello\",\"n\":3}}";
    memset(&auth,0,sizeof(auth));memset(&edges,0,sizeof(edges));
    CHECK(make_temp_dir(directory,sizeof(directory))==0);
    (void)snprintf(database,sizeof(database),"%s/test.sqlite3",directory);
    CHECK(ivhs_store_open(&store,database,IVHS_TEST_MIGRATION_DIR,error,sizeof(error))==0);
    { int r=ivhs_store_put_record(&store,"tenant_a","notes","n1","{\"title\":\"hello\"}",&version); if(r!=0) fprintf(stderr,"put err: %s\n",sqlite3_errmsg(store.db)); CHECK(r==0); }
    CHECK(version==1);
    CHECK(ivhs_store_put_record(&store,"tenant_a","notes","n1","{\"title\":\"updated\"}",&version)==0);
    CHECK(version==2);
    CHECK(ivhs_store_get_records(&store,"tenant_a","notes",NULL,10u,output,sizeof(output),&output_len)==0);
    CHECK(strstr(output,"updated")!=NULL);
    CHECK(ivhs_store_get_records(&store,"tenant_b","notes",NULL,10u,output,sizeof(output),&output_len)==0);
    CHECK(strcmp(output,"[]")==0);
    CHECK(ivhs_store_validate_json(&store,(const uint8_t*)"{\"x\":1}",7u)==1);
    CHECK(ivhs_store_validate_json(&store,(const uint8_t*)"not-json",8u)==0);
    CHECK(ivhs_store_put_record(&store,"tenant_a","notes","n2","not-json",NULL)!=0);
    CHECK(ivhs_store_put_record(&store,"tenant_a","bad/name","n2","{}",NULL)!=0);
    CHECK(ivhs_store_delete_record(&store,"tenant_a","notes","n1",&deleted)==0 && deleted==1);
    CHECK(ivhs_store_delete_record(&store,"tenant_b","notes","n1",&deleted)==0 && deleted==0);
    CHECK(ivhs_store_events(&store,"tenant_a",0,20u,output,sizeof(output),&output_len)==0);
    CHECK(strstr(output,"record.upsert")!=NULL && strstr(output,"record.delete")!=NULL);
    {
        const uint8_t binary[]={0u,1u,2u,255u};uint8_t back[16];size_t back_len=0u;char content_type[128];
        CHECK(ivhs_store_put_object(&store,"tenant_a","assets","sample.bin","application/octet-stream",binary,sizeof(binary))==0);
        CHECK(ivhs_store_get_object(&store,"tenant_a","assets","sample.bin",back,sizeof(back),&back_len,content_type,sizeof(content_type))==0);
        CHECK(back_len==sizeof(binary)&&memcmp(binary,back,sizeof(binary))==0);
        CHECK(ivhs_store_get_object(&store,"tenant_b","assets","sample.bin",back,sizeof(back),&back_len,content_type,sizeof(content_type))!=0);
    }
    (void)snprintf(auth.records[0].token,sizeof(auth.records[0].token),"secret-token");
    (void)snprintf(auth.records[0].tenant,sizeof(auth.records[0].tenant),"tenant_a");
    auth.records[0].scopes=IVHS_SCOPE_READ|IVHS_SCOPE_WRITE|IVHS_SCOPE_STORAGE|IVHS_SCOPE_FUNCTIONS;auth.count=1u;
    CHECK(ivhs_http_parse((const uint8_t*)health_request,strlen(health_request),&request,&consumed,error,sizeof(error))==0);
    CHECK(strcmp(request.method,"GET")==0&&strcmp(request.path,"/health")==0);
    CHECK(ivhs_handle_request(&store,&auth,&edges,&request,&response)==0&&response.status==200);
    ivhs_http_response_free(&response);
    {
        ivhs_http_request api;memset(&api,0,sizeof(api));(void)snprintf(api.method,sizeof(api.method),"POST");(void)snprintf(api.path,sizeof(api.path),"/v1/db/records");(void)snprintf(api.authorization,sizeof(api.authorization),"Bearer secret-token");api.body=(uint8_t*)body;api.content_length=strlen(body);
        CHECK(ivhs_handle_request(&store,&auth,&edges,&api,&response)==0&&response.status==200);
        ivhs_http_response_free(&response);
        (void)snprintf(api.authorization,sizeof(api.authorization),"Bearer wrong");
        CHECK(ivhs_handle_request(&store,&auth,&edges,&api,&response)==0&&response.status==401);
        ivhs_http_response_free(&response);
    }
    {
        uint8_t echo_out[32]; const uint8_t echo_in[] = {'h','e','l','l','o'}; size_t echo_len=0u;
        CHECK(ivhs_edge_load_dir(&edges,IVHS_TEST_FUNCTIONS_DIR,error,sizeof(error))==0);
        CHECK(ivhs_edge_invoke(&edges,"echo","tenant_a",echo_in,sizeof(echo_in),echo_out,sizeof(echo_out),&echo_len)==0);
        CHECK(echo_len==sizeof(echo_in)&&memcmp(echo_in,echo_out,sizeof(echo_in))==0);
        ivhs_edge_unload(&edges);
    }
    ivhs_store_close(&store);
    (void)snprintf(error,sizeof(error),"%s/test.sqlite3-wal",directory); (void)unlink(error);
    (void)snprintf(error,sizeof(error),"%s/test.sqlite3-shm",directory); (void)unlink(error);
    (void)snprintf(error,sizeof(error),"%s/test.sqlite3",directory); (void)unlink(error);
    (void)rmdir(directory);
    printf("IVHS Cloud Core: %d checks, %d failures\n",tests_run,tests_failed);
    return tests_failed==0?0:1;
}