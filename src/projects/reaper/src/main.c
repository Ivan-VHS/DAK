#include "reaper/lexer.h"
#include "reaper/ast.h"
#include "reaper/evolution.h"
#include "reaper/token_catalog.h"
#include "reaper/capability_suite.h"
#include "reaper/host.h"
#include <inttypes.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#define REAPER_VERSION "0.2.0-dev"
static char *read_file(const char *path) {
    FILE *f=fopen(path,"rb"); if(!f)return NULL;
    if(fseek(f,0,SEEK_END)!=0){fclose(f);return NULL;}
    long n=ftell(f); if(n<0||fseek(f,0,SEEK_SET)!=0){fclose(f);return NULL;}
    char *b=malloc((size_t)n+1U); if(!b){fclose(f);return NULL;}
    size_t got=fread(b,1U,(size_t)n,f);
    if(got!=(size_t)n||ferror(f)){free(b);fclose(f);return NULL;}
    b[got]='\0'; fclose(f); return b;
}
static void usage(FILE *f) {
    fprintf(f,"Reaper %s — native C17 development runtime\n"
      "Usage: reaper-c [--version] [--evolution-status] [--tokens|--ast-json] <source.rpr>\n"
      "       reaper-c [--capabilities|--capability MODULE]\n"
      "       reaper-c [--host-api-version|--path-info PATH|--sha256 PATH]\n"
      "       reaper-c [--inspect-executable PATH|--find-program NAME]\n"
      "  --version           Show native runtime version\n"
      "  --evolution-status  Show native evolution gates and safety boundary\n"
      "  --tokens            Print lexical tokens\n"
      "  --ast-json          Parse one expression and print deterministic AST JSON\n"
      "  --capabilities      List the native capability registry\n"
      "  --capability NAME   Inspect one native capability module\n"
      "  --host-api-version  Show native Host API version\n"
      "  --path-info PATH    Inspect a local filesystem path\n"
      "  --sha256 PATH       Calculate a file SHA-256 digest\n"
      "  --inspect-executable PATH  Inspect a PE or ELF header\n"
      "  --find-program NAME Find a program on PATH\n",REAPER_VERSION);
}
int main(int argc,char **argv) {
    int dump=0,ast_json=0,catalog_dump=0,capability_dump=0;
    int host_api_version=0;
    const char *host_action=NULL, *host_value=NULL;
    const char *catalog_lookup=NULL;
    const char *capability_lookup=NULL;
    const char *path=NULL;
    for(int i=1;i<argc;++i) {
        if(strcmp(argv[i],"--version")==0){puts("Reaper " REAPER_VERSION " (C17 native core)");return 0;}
        if(strcmp(argv[i],"--evolution-status")==0){reaper_evolution_print_status();return 0;}
        if(strcmp(argv[i],"--tokens")==0){dump=1;continue;}
        if(strcmp(argv[i],"--ast-json")==0){ast_json=1;continue;}
        if(strcmp(argv[i],"--catalog")==0){catalog_dump=1;continue;}
        if(strcmp(argv[i],"--capabilities")==0){capability_dump=1;continue;}
        if(strcmp(argv[i],"--host-api-version")==0){host_api_version=1;continue;}
        if(strcmp(argv[i],"--path-info")==0||strcmp(argv[i],"--sha256")==0||
           strcmp(argv[i],"--inspect-executable")==0||strcmp(argv[i],"--find-program")==0){
            if(i+1>=argc||host_action!=NULL){usage(stderr);return 2;}
            host_action=argv[i];
            host_value=argv[++i];
            continue;
        }
        if(strcmp(argv[i],"--capability")==0){if(i+1>=argc){usage(stderr);return 2;}capability_lookup=argv[++i];continue;}
        if(strcmp(argv[i],"--catalog-token")==0){if(i+1>=argc){usage(stderr);return 2;}catalog_lookup=argv[++i];continue;}
        if(argv[i][0]=='-'||(dump&&ast_json)){usage(stderr);return 2;}
        if(path){usage(stderr);return 2;} path=argv[i];
    }
    if(host_api_version||host_action!=NULL){
        ReaperHostError host_error={0};
        if(path!=NULL||dump||ast_json||catalog_dump||catalog_lookup||
           capability_dump||capability_lookup||
           (host_api_version&&host_action!=NULL)){
            usage(stderr);return 2;
        }
        if(host_api_version){
            printf("Reaper Host API v%u (native C17)\n",reaper_host_api_version());
            return 0;
        }
        if(strcmp(host_action,"--path-info")==0){
            ReaperHostFileInfo info;
            ReaperHostStatus status=reaper_host_path_info(host_value,&info,&host_error);
            if(status!=REAPER_HOST_OK){
                fprintf(stderr,"reaper-c: %s: %s\n",reaper_host_status_name(status),host_error.message);
                return 1;
            }
            printf("exists=%s\nfile=%s\ndirectory=%s\nsymlink=%s\nexecutable=%s\nsize=%" PRIu64 "\n",
                info.exists?"true":"false",info.is_regular_file?"true":"false",
                info.is_directory?"true":"false",info.is_symlink?"true":"false",
                info.executable?"true":"false",info.size_bytes);
            return 0;
        }
        if(strcmp(host_action,"--sha256")==0){
            char digest[65];
            ReaperHostStatus status=reaper_host_sha256_file(host_value,digest,&host_error);
            if(status!=REAPER_HOST_OK){
                fprintf(stderr,"reaper-c: %s: %s\n",reaper_host_status_name(status),host_error.message);
                return 1;
            }
            puts(digest);
            return 0;
        }
        if(strcmp(host_action,"--inspect-executable")==0){
            ReaperHostBinaryInfo info;
            ReaperHostStatus status=reaper_host_inspect_executable(host_value,&info,&host_error);
            if(status!=REAPER_HOST_OK){
                fprintf(stderr,"reaper-c: %s: %s\n",reaper_host_status_name(status),host_error.message);
                return 1;
            }
            printf("format=%s\narchitecture=%s\nmachine=%u\nsize=%" PRIu64 "\nexecutable=%s\nsha256=%s\n",
                reaper_host_binary_format_name(info.format),
                reaper_host_architecture_name(info.architecture),
                info.machine,info.file_size_bytes,
                info.executable?"true":"false",info.sha256);
            return 0;
        }
        if(strcmp(host_action,"--find-program")==0){
            char executable[REAPER_HOST_PATH_MAX];
            ReaperHostStatus status=reaper_host_find_program(host_value,executable,sizeof executable,&host_error);
            if(status!=REAPER_HOST_OK){
                fprintf(stderr,"reaper-c: %s: %s\n",reaper_host_status_name(status),host_error.message);
                return 1;
            }
            puts(executable);
            return 0;
        }
        usage(stderr);return 2;
    }
    if(capability_dump||capability_lookup){
        if(path||dump||ast_json||catalog_dump||catalog_lookup||
           (capability_dump&&capability_lookup)){usage(stderr);return 2;}
        if(capability_lookup){
            const ReaperCapabilityModule *module =
                reaper_capability_module_find(capability_lookup);
            if(module==NULL){
                fprintf(stderr,"reaper-c: unknown capability module %s\n",capability_lookup);
                return 1;
            }
            printf("%s\t%s\t%s\t%zu operations\n",
                   module->id,module->name,module->domain,module->function_count);
            for(size_t i=0U;i<module->function_count;++i){
                const ReaperCapabilityFunction *function=&module->functions[i];
                if(function->min_arity==function->max_arity)
                    printf("  %s\t%zu args\t%s\n",function->name,
                           function->min_arity,function->description);
                else
                    printf("  %s\t%zu..%zu args\t%s\n",function->name,
                           function->min_arity,function->max_arity,function->description);
            }
            return 0;
        }
        for(size_t i=0U;i<reaper_capability_module_count();++i){
            const ReaperCapabilityModule *module=reaper_capability_module_at(i);
            printf("%s\t%s\t%s\t%zu operations\n",
                   module->id,module->name,module->domain,module->function_count);
        }
        return 0;
    }
    if(catalog_dump||catalog_lookup){
        if(path||dump||ast_json||(catalog_dump&&catalog_lookup)){usage(stderr);return 2;}
        if(!reaper_token_catalog_validate()){fprintf(stderr,"reaper-c: token catalogue integrity failure\n");return 1;}
        if(catalog_lookup){
            const ReaperCatalogEntry *entry=reaper_token_catalog_lookup(catalog_lookup);
            if(!entry){fprintf(stderr,"reaper-c: unknown catalogue token %s\n",catalog_lookup);return 1;}
            printf("%03zu\\t%s\\t%s\\t%s\n",entry->ordinal,entry->lexeme,entry->group,entry->name);
            return 0;
        }
        for(size_t i=0;i<reaper_token_catalog_count();++i){
            const ReaperCatalogEntry *entry=reaper_token_catalog_at(i);
            printf("%03zu\\t%s\\t%s\\t%s\n",entry->ordinal,entry->lexeme,entry->group,entry->name);
        }
        return 0;
    }
    if(!path||(dump&&ast_json)){usage(stderr);return 2;}
    char *source=read_file(path);
    if(!source){fprintf(stderr,"reaper-c: cannot read %s\n",path);return 2;}
    ReaperTokenArray tokens={0}; ReaperLexError error={{0},0,0};
    if(!reaper_lex(source,&tokens,&error)){
        fprintf(stderr,"%s:%zu:%zu: lexer error: %s\n",path,error.line,error.column,error.message);
        free(source);return 1;
    }
    int result=0;
    if(dump) {
        for(size_t i=0;i<tokens.length;++i)
            printf("%zu:%zu %-12s %s\n",tokens.items[i].line,tokens.items[i].column,
                   reaper_token_kind_name(tokens.items[i].kind),tokens.items[i].text);
    } else if(ast_json) {
        ReaperAst ast; ReaperParseError pe={{0},0,0};
        if(!reaper_parse_expression(&tokens,&ast,&pe)){
            fprintf(stderr,"%s:%zu:%zu: parser error: %s\n",path,pe.line,pe.column,pe.message);result=1;
        } else {
            if(!reaper_ast_write_json(&ast,stdout)){fprintf(stderr,"reaper-c: cannot serialize AST\n");result=1;}
            reaper_ast_free(&ast);
        }
    } else {
        printf("Reaper native lexer: %s — %zu tokens; parser/runtime migration is in progress.\n",path,tokens.length-1U);
    }
    reaper_tokens_free(&tokens);free(source);return result;
}
