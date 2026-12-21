#include "ivhs_cloud.h"
#include "ivhs_edge_abi.h"
#include <stdio.h>
#include <string.h>
#include <dirent.h>
#include <ctype.h>
#include <dlfcn.h>

static int has_shared_suffix(const char *name) {
    size_t n=strlen(name);
    return n>3u && strcmp(name+n-3u,".so")==0;
}

int ivhs_edge_load_dir(ivhs_edge_registry *registry,const char *directory,char *error,size_t error_cap){
    DIR *dir;struct dirent *entry;
    if (registry == NULL || directory == NULL) return -1;
    memset(registry, 0, sizeof(*registry));
    dir=opendir(directory);if(dir==NULL){if(error&&error_cap)(void)snprintf(error,error_cap,"cannot open edge functions directory");return -1;}
    while((entry=readdir(dir))!=NULL){char path[1024],name[64];size_t n,i;void *handle;ivhs_edge_handler_v1_fn invoke;
        if (!has_shared_suffix(entry->d_name)) continue;
        n = strlen(entry->d_name) - 3u;
        if (n == 0u || n >= sizeof(name) || registry->count >= IVHS_CLOUD_MAX_FUNCTIONS) continue;
        memcpy(name,entry->d_name,n);name[n]='\0';for(i=0u;i<n;++i)if(!(isalnum((unsigned char)name[i])||name[i]=='_'||name[i]=='-'))break;if(i!=n)continue;
        if(snprintf(path,sizeof(path),"%s/%s",directory,entry->d_name)>=(int)sizeof(path))continue;
        handle=dlopen(path,RTLD_NOW|RTLD_LOCAL);if(handle==NULL)continue;
        *(void **)(&invoke)=dlsym(handle,IVHS_EDGE_ABI_SYMBOL);if(invoke==NULL){dlclose(handle);continue;}
        (void)snprintf(registry->functions[registry->count].name,sizeof(registry->functions[registry->count].name),"%s",name);
        registry->functions[registry->count].handle=handle;registry->functions[registry->count].invoke=invoke;++registry->count;
    }
    (void)closedir(dir);return 0;
}

void ivhs_edge_unload(ivhs_edge_registry *registry){size_t i;if(registry==NULL)return;for(i=0u;i<registry->count;++i){if(registry->functions[i].handle!=NULL)dlclose(registry->functions[i].handle);}memset(registry,0,sizeof(*registry));}

int ivhs_edge_invoke(const ivhs_edge_registry *registry,const char *name,const char *tenant,const uint8_t *input,size_t input_len,uint8_t *output,size_t output_cap,size_t *output_len){size_t i;ivhs_edge_context context;if(registry==NULL||name==NULL||tenant==NULL||output==NULL||output_len==NULL)return -1;memset(&context,0,sizeof(context));context.abi_version=IVHS_CLOUD_ABI_VERSION;context.tenant_id=tenant;context.request_id="local";context.function_name=name;for(i=0u;i<registry->count;++i){if(strcmp(registry->functions[i].name,name)==0){*output_len=0u;return registry->functions[i].invoke(&context,input,input_len,output,output_cap,output_len);}}return -1;}