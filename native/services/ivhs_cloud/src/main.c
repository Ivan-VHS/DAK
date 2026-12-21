#include "ivhs_cloud.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <errno.h>
#include <signal.h>
#include <limits.h>
#include <sys/types.h>
#include <sys/socket.h>
#include <sys/stat.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <unistd.h>
#include <time.h>
#include <sys/time.h>

static volatile sig_atomic_t running = 1;
static void stop_server(int signal_number) { (void)signal_number; running = 0; }

static void config_default(ivhs_config *c) {
    memset(c, 0, sizeof(*c));
    (void)snprintf(c->bind_address,sizeof(c->bind_address),"127.0.0.1");
    c->port=8787u;
    (void)snprintf(c->db_path,sizeof(c->db_path),"state/ivhs-cloud.sqlite3");
    (void)snprintf(c->migration_dir,sizeof(c->migration_dir),"migrations");
    (void)snprintf(c->token_file,sizeof(c->token_file),"config/tokens.txt");
    (void)snprintf(c->functions_dir,sizeof(c->functions_dir),"functions");
}

static int parse_args(int argc,char **argv,ivhs_config *c) {
    int i;
    for(i=1;i<argc;++i){
        if(strcmp(argv[i],"--help")==0){
            puts("ivhs-cloud --bind 127.0.0.1 --port 8787 --db PATH --migrations DIR --tokens FILE --functions DIR");return 1;
        }
        if(i+1>=argc)return -1;
        if(strcmp(argv[i],"--bind")==0)(void)snprintf(c->bind_address,sizeof(c->bind_address),"%s",argv[++i]);
        else if(strcmp(argv[i],"--port")==0){char *end=NULL;long p=strtol(argv[++i],&end,10);if(end==argv[i]||*end!='\0'||p<1||p>65535)return -1;c->port=(uint16_t)p;}
        else if(strcmp(argv[i],"--db")==0)(void)snprintf(c->db_path,sizeof(c->db_path),"%s",argv[++i]);
        else if(strcmp(argv[i],"--migrations")==0)(void)snprintf(c->migration_dir,sizeof(c->migration_dir),"%s",argv[++i]);
        else if(strcmp(argv[i],"--tokens")==0)(void)snprintf(c->token_file,sizeof(c->token_file),"%s",argv[++i]);
        else if(strcmp(argv[i],"--functions")==0)(void)snprintf(c->functions_dir,sizeof(c->functions_dir),"%s",argv[++i]);
        else return -1;
    }
    if(strcmp(c->bind_address,"127.0.0.1")!=0){fprintf(stderr,"refusing non-loopback bind: use a TLS-terminating, authenticated reverse proxy and review the deployment guide first\n");return -1;}
    return 0;
}

static int send_all(int fd,const void *buffer,size_t length) {
    const unsigned char *p=(const unsigned char*)buffer;
    while(length>0u){ssize_t n=send(fd,p,length,0);if(n<0){if(errno==EINTR)continue;return -1;}if(n==0)return -1;p+=(size_t)n;length-=(size_t)n;}
    return 0;
}

static const char *status_text(int status) {
    switch(status){case 200:return "OK";case 400:return "Bad Request";case 401:return "Unauthorized";case 403:return "Forbidden";case 404:return "Not Found";case 413:return "Payload Too Large";case 500:return "Internal Server Error";default:return "Error";}
}

static int send_response(int fd,const ivhs_http_response *response) {
    char header[512];int n=snprintf(header,sizeof(header),"HTTP/1.1 %d %s\r\nContent-Type: %s\r\nContent-Length: %zu\r\nCache-Control: no-store\r\nX-Content-Type-Options: nosniff\r\nConnection: close\r\n\r\n",response->status,status_text(response->status),response->content_type,response->body_len);
    if(n<0||(size_t)n>=sizeof(header))return -1;
    if(send_all(fd,header,(size_t)n)!=0)return -1;
    return send_all(fd,response->body,response->body_len);
}

static int serve_one(int fd,ivhs_store *store,const ivhs_auth_store *auth,const ivhs_edge_registry *edges) {
    uint8_t *buffer=(uint8_t*)malloc(IVHS_CLOUD_MAX_BODY+IVHS_CLOUD_MAX_HEADERS+9u);
    size_t used=0u,consumed=0u,total=0u;ivhs_http_request request;ivhs_http_response response;char error[160];int parsed=-1;
    if(buffer==NULL)return -1;
    while(used<IVHS_CLOUD_MAX_BODY+IVHS_CLOUD_MAX_HEADERS+8u){ssize_t got=recv(fd,buffer+used,IVHS_CLOUD_MAX_BODY+IVHS_CLOUD_MAX_HEADERS+8u-used,0);if(got<0){if(errno==EINTR)continue;free(buffer);return -1;}if(got==0){free(buffer);return -1;}used+=(size_t)got;buffer[used]=0u;parsed=ivhs_http_parse(buffer,used,&request,&consumed,error,sizeof(error));if(parsed==0)break;if(parsed<0){free(buffer);return -1;}}
    if(parsed!=0){free(buffer);return -1;}
    total=consumed;
    if(ivhs_handle_request(store,auth,edges,&request,&response)==0){(void)send_response(fd,&response);ivhs_http_response_free(&response);}
    free(buffer);return (int)total;
}

int main(int argc,char **argv) {
    ivhs_config config;ivhs_auth_store auth;ivhs_store store;ivhs_edge_registry edges;char error[256];int parsed,server_fd;struct sockaddr_in address;struct stat token_stat;
    config_default(&config);parsed=parse_args(argc,argv,&config);if(parsed!=0)return parsed>0?0:2;
    if(stat(config.token_file,&token_stat)!=0){fprintf(stderr,"token file is missing: %s\n",config.token_file);return 2;}
    if((token_stat.st_mode & (S_IRWXG|S_IRWXO))!=0){fprintf(stderr,"token file permissions must be owner-only (chmod 600)\n");return 2;}
    if(ivhs_auth_load(&auth,config.token_file,error,sizeof(error))!=0){fprintf(stderr,"auth setup: %s\n",error);return 2;}
    if(ivhs_store_open(&store,config.db_path,config.migration_dir,error,sizeof(error))!=0){fprintf(stderr,"database setup: %s\n",error);ivhs_secure_zero(&auth,sizeof(auth));return 2;}
    if(ivhs_edge_load_dir(&edges,config.functions_dir,error,sizeof(error))!=0){fprintf(stderr,"edge setup: %s\n",error);ivhs_store_close(&store);ivhs_secure_zero(&auth,sizeof(auth));return 2;}
    server_fd=socket(AF_INET,SOCK_STREAM,0);if(server_fd<0){perror("socket");ivhs_edge_unload(&edges);ivhs_store_close(&store);return 2;}
    {int yes=1;(void)setsockopt(server_fd,SOL_SOCKET,SO_REUSEADDR,&yes,sizeof(yes));}
    memset(&address,0,sizeof(address));address.sin_family=AF_INET;address.sin_port=htons(config.port);if(inet_pton(AF_INET,config.bind_address,&address.sin_addr)!=1){fprintf(stderr,"invalid IPv4 bind address\n");close(server_fd);return 2;}
    if(bind(server_fd,(struct sockaddr*)&address,sizeof(address))!=0||listen(server_fd,32)!=0){perror("bind/listen");close(server_fd);ivhs_edge_unload(&edges);ivhs_store_close(&store);return 2;}
    (void)signal(SIGINT,stop_server);(void)signal(SIGTERM,stop_server);
    printf("IVHS Cloud Core listening on %s:%u; tenant isolation and local-only mode enabled\n",config.bind_address,(unsigned)config.port);fflush(stdout);
    while(running){int client=accept(server_fd,NULL,NULL);if(client<0){if(errno==EINTR)continue;if(!running)break;perror("accept");continue;}{struct timeval timeout={5,0};(void)setsockopt(client,SOL_SOCKET,SO_RCVTIMEO,&timeout,sizeof(timeout));(void)setsockopt(client,SOL_SOCKET,SO_SNDTIMEO,&timeout,sizeof(timeout));}(void)serve_one(client,&store,&auth,&edges);close(client);}
    close(server_fd);ivhs_edge_unload(&edges);ivhs_store_close(&store);ivhs_secure_zero(&auth,sizeof(auth));return 0;
}