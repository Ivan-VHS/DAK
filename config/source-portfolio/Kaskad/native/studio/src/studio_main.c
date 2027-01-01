#define WIN32_LEAN_AND_MEAN
#define WINVER 0x0603
#define _WIN32_WINNT 0x0603
#define _CRT_SECURE_NO_WARNINGS

#include <windows.h>
#include <windowsx.h>
#include <commdlg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <wchar.h>
#include <math.h>

#include "plot_engine.h"

enum {
    ID_PROJECT=2001, ID_EDITOR=2002, ID_CONSOLE=2003, ID_DATA=2004,
    ID_OPEN=2010, ID_SAVE=2011, ID_RUN=2012, ID_CSV=2013, ID_DEMO=2014,
    ID_STATUS=2015, ID_CLEAR=2016, ID_PLOT=2017, ID_WORKSPACE=2018, ID_MODULES=2019,
    ID_HISTORY=2020, ID_RESULTS=2021, ID_HELP=2022, ID_DOC_ODE=2030, ID_DOC_REGRESSION=2031,
    ID_DOC_PDE=2032, ID_DOC_NEW=2033, ID_PLOT_TAB=2034, ID_CONSOLE_TAB=2035, ID_HISTORY_TAB=2036,
    ID_CAT_BASE=2100, ID_TOOL_BASE=2200, ID_WIN_MIN=2300, ID_WIN_MAX=2301, ID_WIN_CLOSE=2302,
    WM_APP_RUN_DONE=WM_APP+31
};
#define APP_CLASS L"KaskadScientificStudio"
#define PLOT_CLASS L"KaskadPlotSurface"
#define MAX_SOURCE (4u*1024u*1024u)
#define MAX_POINTS 100000u
#define MAX_LOG (2u*1024u*1024u)

static const COLORREF C_PAGE=RGB(5,5,5), C_HEADER=RGB(8,8,8);
static const COLORREF C_PANEL=RGB(17,17,17), C_RAISED=RGB(36,36,36), C_WORK=RGB(8,8,8);
static const COLORREF C_TEXT=RGB(248,248,248), C_WHITE=RGB(247,247,247), C_MUTED=RGB(178,178,178);
static const COLORREF C_BORDER=RGB(90,90,90), C_GRID=RGB(67,67,67), C_YELLOW=RGB(255,229,0);
static const COLORREF C_GREEN=RGB(80,205,72);
typedef struct pane_rect { int x,y,w,h; } pane_rect;
static HWND g_main,g_nav,g_editor,g_console,g_data,g_plot,g_status,g_modules,g_history,g_results,g_help;
static HWND g_open,g_save,g_run,g_csv,g_demo,g_clear,g_stop,g_new;
static HWND g_categories[9],g_tools[13],g_doc_tabs[3],g_doc_new,g_plot_tab,g_console_tab,g_history_tab;
static HWND g_win_min,g_win_max,g_win_close;
static HFONT g_ui_font,g_heading_font,g_mono_font,g_small_font,g_title_font;
static HBRUSH g_page_brush,g_panel_brush,g_work_brush,g_header_brush;
static wchar_t g_source_path[32768];
static double *g_x,*g_y;
static size_t g_count;
static ksp_series g_series;
static ksp_bounds g_bounds;
static int g_plot_ready,g_run_active,g_active_category,g_active_doc;
static HANDLE g_worker_thread;
static wchar_t g_status_line[256]=L"Готово";
static pane_rect p_project,p_workspace,p_modules,p_editor,p_plot,p_console,p_results,p_help;

static void status_text(const wchar_t *text) {
    if(text) { (void)wcsncpy(g_status_line,text,255u); g_status_line[255]=L'\0'; }
    if(g_status) SetWindowTextW(g_status,text?text:L"");
    if(g_main) InvalidateRect(g_main,NULL,FALSE);
}
static RECT make_rect(int l,int t,int r,int b) {
    RECT q; q.left=l;q.top=t;q.right=r;q.bottom=b;return q;
}
static pane_rect make_pane(int x,int y,int w,int h) {
    pane_rect q;q.x=x;q.y=y;q.w=w;q.h=h;return q;
}
static void console_text(const wchar_t *text)
{
    if(g_console) SetWindowTextW(g_console,text?text:L"");
}
static void append_console(const wchar_t *text)
{
    int end;
    if(!g_console||!text) return;
    end=GetWindowTextLengthW(g_console);
    SendMessageW(g_console,EM_SETSEL,(WPARAM)end,(LPARAM)end);
    SendMessageW(g_console,EM_REPLACESEL,FALSE,(LPARAM)text);
    SendMessageW(g_console,EM_SCROLLCARET,0,0);
}
static int utf8_to_wide(const char *source,wchar_t **destination)
{
    int length;
    wchar_t *buffer;
    if(!source||!destination) return 0;
    *destination=NULL;
    length=MultiByteToWideChar(CP_UTF8,MB_ERR_INVALID_CHARS,source,-1,NULL,0);
    if(length<=0) return 0;
    buffer=(wchar_t*)malloc((size_t)length*sizeof(wchar_t));
    if(!buffer) return 0;
    if(MultiByteToWideChar(CP_UTF8,MB_ERR_INVALID_CHARS,source,-1,buffer,length)<=0) {
        free(buffer); return 0;
    }
    *destination=buffer;
    return 1;
}
static int wide_to_utf8(const wchar_t *source,char **destination,int *bytes)
{
    int length;
    char *buffer;
    if(!source||!destination||!bytes) return 0;
    length=WideCharToMultiByte(CP_UTF8,WC_ERR_INVALID_CHARS,source,-1,NULL,0,NULL,NULL);
    if(length<=0) return 0;
    buffer=(char*)malloc((size_t)length);
    if(!buffer) return 0;
    if(WideCharToMultiByte(CP_UTF8,WC_ERR_INVALID_CHARS,source,-1,buffer,length,NULL,NULL)<=0) {
        free(buffer); return 0;
    }
    *destination=buffer; *bytes=length-1;
    return 1;
}
static int read_utf8_file(const wchar_t *path,char **output,DWORD *size_out)
{
    HANDLE file;
    LARGE_INTEGER size;
    DWORD read_count=0;
    char *buffer;
    *output=NULL; *size_out=0;
    file=CreateFileW(path,GENERIC_READ,FILE_SHARE_READ,NULL,OPEN_EXISTING,FILE_ATTRIBUTE_NORMAL,NULL);
    if(file==INVALID_HANDLE_VALUE) return 0;
    if(!GetFileSizeEx(file,&size)||size.QuadPart<0||(ULONGLONG)size.QuadPart>MAX_SOURCE) {
        CloseHandle(file); return 0;
    }
    buffer=(char*)malloc((size_t)size.QuadPart+1u);
    if(!buffer) { CloseHandle(file); return 0; }
    if(size.QuadPart>0&&(!ReadFile(file,buffer,(DWORD)size.QuadPart,&read_count,NULL)||
       read_count!=(DWORD)size.QuadPart)) {
        free(buffer); CloseHandle(file); return 0;
    }
    CloseHandle(file);
    buffer[read_count]='\0';
    *output=buffer; *size_out=read_count;
    return 1;
}
static int open_source_dialog(void)
{
    OPENFILENAMEW dialog;
    wchar_t path[32768]=L"";
    ZeroMemory(&dialog,sizeof(dialog));
    dialog.lStructSize=sizeof(dialog); dialog.hwndOwner=g_main;
    dialog.lpstrFilter=L"Reaper source (*.rpr;*.ka)\0*.rpr;*.ka\0All files (*.*)\0*.*\0";
    dialog.lpstrFile=path; dialog.nMaxFile=(DWORD)(sizeof(path)/sizeof(path[0]));
    dialog.Flags=OFN_FILEMUSTEXIST|OFN_PATHMUSTEXIST|OFN_HIDEREADONLY;
    if(!GetOpenFileNameW(&dialog)) return 0;
    (void)wcsncpy(g_source_path,path,32767u); g_source_path[32767]=L'\0';
    return 1;
}
static int save_source_dialog(void)
{
    OPENFILENAMEW dialog;
    wchar_t path[32768]=L"";
    ZeroMemory(&dialog,sizeof(dialog));
    dialog.lStructSize=sizeof(dialog); dialog.hwndOwner=g_main;
    dialog.lpstrFilter=L"Reaper source (*.rpr)\0*.rpr\0All files (*.*)\0*.*\0";
    dialog.lpstrFile=path; dialog.nMaxFile=(DWORD)(sizeof(path)/sizeof(path[0]));
    dialog.lpstrDefExt=L"rpr"; dialog.Flags=OFN_OVERWRITEPROMPT|OFN_PATHMUSTEXIST;
    if(!GetSaveFileNameW(&dialog)) return 0;
    (void)wcsncpy(g_source_path,path,32767u); g_source_path[32767]=L'\0';
    return 1;
}
static int load_editor_file(void)
{
    char *bytes=NULL;
    DWORD size=0;
    wchar_t *wide=NULL;
    if(!read_utf8_file(g_source_path,&bytes,&size)) return 0;
    if(!utf8_to_wide(bytes,&wide)) { free(bytes); return 0; }
    if(size>0u) SetWindowTextW(g_editor,wide);
    else SetWindowTextW(g_editor,L"");
    free(bytes); free(wide);
    status_text(g_source_path);
    return 1;
}
static int save_editor_file(void)
{
    int chars=GetWindowTextLengthW(g_editor),bytes=0;
    wchar_t *wide=(wchar_t*)malloc(((size_t)chars+1u)*sizeof(wchar_t));
    char *utf8=NULL;
    HANDLE file;
    DWORD written=0;
    if(!wide) return 0;
    GetWindowTextW(g_editor,wide,chars+1);
    if(!wide_to_utf8(wide,&utf8,&bytes)) { free(wide); return 0; }
    free(wide);
    if(bytes<0||(unsigned int)bytes>MAX_SOURCE) { free(utf8); return 0; }
    file=CreateFileW(g_source_path,GENERIC_WRITE,0,NULL,CREATE_ALWAYS,FILE_ATTRIBUTE_NORMAL,NULL);
    if(file==INVALID_HANDLE_VALUE) { free(utf8); return 0; }
    if(bytes>0&&!WriteFile(file,utf8,(DWORD)bytes,&written,NULL)) {
        CloseHandle(file); free(utf8); return 0;
    }
    CloseHandle(file); free(utf8);
    return written==(DWORD)bytes;
}
static void reset_plot(void)
{
    free(g_x); free(g_y); g_x=NULL; g_y=NULL; g_count=0u; g_plot_ready=0;
    ZeroMemory(&g_series,sizeof(g_series));
    if(g_plot) InvalidateRect(g_plot,NULL,TRUE);
}
static int set_plot_data(const double *x,const double *y,size_t count,const char *label)
{
    double *new_x,*new_y;
    if(!x||!y||count<2u||count>MAX_POINTS) return 0;
    new_x=(double*)malloc(count*sizeof(double)); new_y=(double*)malloc(count*sizeof(double));
    if(!new_x||!new_y) { free(new_x); free(new_y); return 0; }
    memcpy(new_x,x,count*sizeof(double)); memcpy(new_y,y,count*sizeof(double));
    free(g_x); free(g_y); g_x=new_x; g_y=new_y; g_count=count;
    g_series.x=g_x; g_series.y=g_y; g_series.count=count; g_series.rgba=0xFFE600FFu;
    (void)strncpy(g_series.label,label?label:"series",KSP_LABEL_CAP-1u);
    g_series.label[KSP_LABEL_CAP-1u]='\0';
    g_plot_ready=(ksp_auto_bounds(&g_series,1u,&g_bounds)==KSP_OK);
    if(g_plot) InvalidateRect(g_plot,NULL,TRUE);
    return g_plot_ready;
}
static void load_demo_plot(void)
{
    reset_plot();
    SetWindowTextW(g_data,L"Имя                 Размер       Тип\r\n──────────────────────────────\r\n▤  A                 1000×1000    sparse\r\n▤  x                 201×1        double\r\n▤  t                 201×1        double\r\n▤  y                 201×1        double\r\n▤  beta              2×1          double\r\n");
    SetWindowTextW(g_results,L"Показатель                 Значение\r\n──────────────────────────────\r\nmax(x)                       12.9784\r\nmin(x)                        2.4871\r\nmax(y)                        6.4139\r\nmin(y)                        1.9375\r\nпериод (≈)                    5.2812\r\n");
    status_text(L"Демонстрационная модель загружена. Щёлкни график для координат.");
}
static int import_csv(void)
{
    OPENFILENAMEW dialog;
    wchar_t path[32768]=L"";
    FILE *file;
    char line[4096],*end;
    double *x,*y;
    size_t count=0u;
    wchar_t preview[4096]=L"CSV DATA PREVIEW\r\n";
    size_t used=wcslen(preview);
    ZeroMemory(&dialog,sizeof(dialog));
    dialog.lStructSize=sizeof(dialog); dialog.hwndOwner=g_main;
    dialog.lpstrFilter=L"CSV / text (*.csv;*.txt)\0*.csv;*.txt\0All files (*.*)\0*.*\0";
    dialog.lpstrFile=path; dialog.nMaxFile=(DWORD)(sizeof(path)/sizeof(path[0]));
    dialog.Flags=OFN_FILEMUSTEXIST|OFN_PATHMUSTEXIST;
    if(!GetOpenFileNameW(&dialog)) return 0;
    file=_wfopen(path,L"rt");
    if(!file) return 0;
    x=(double*)malloc(MAX_POINTS*sizeof(double)); y=(double*)malloc(MAX_POINTS*sizeof(double));
    if(!x||!y) { free(x); free(y); fclose(file); return 0; }
    while(fgets(line,(int)sizeof(line),file)!=NULL&&count<MAX_POINTS) {
        char *cursor=line,*first,*second;
        double a,b;
        while(*cursor==' '||*cursor=='\t') cursor++;
        first=cursor; a=strtod(first,&end);
        if(end==first) continue;
        cursor=end;
        while(*cursor==' '||*cursor=='\t') cursor++;
        if(*cursor!=','&&*cursor!=';') continue;
        cursor++;
        while(*cursor==' '||*cursor=='\t') cursor++;
        second=cursor; b=strtod(second,&end);
        if(end==second||!isfinite(a)||!isfinite(b)) continue;
        x[count]=a; y[count]=b;
        if(count<24u&&used+96u<(sizeof(preview)/sizeof(preview[0]))) {
            int n=swprintf(preview+used,(sizeof(preview)/sizeof(preview[0]))-used,
                           L"%5u  % .8g    % .8g\r\n",(unsigned int)count+1u,a,b);
            if(n>0) used+=(size_t)n;
        }
        count++;
    }
    fclose(file);
    if(count>=2u) {
        (void)set_plot_data(x,y,count,"CSV series");
        SetWindowTextW(g_data,preview);
        status_text(L"CSV imported: first two numeric columns plotted.");
    }
    free(x); free(y);
    return count>=2u;
}
typedef struct run_result { wchar_t *output; DWORD exit_code; } run_result;
static DWORD WINAPI run_reaper_thread(LPVOID unused)
{
    SECURITY_ATTRIBUTES security;
    STARTUPINFOW startup;
    PROCESS_INFORMATION process;
    HANDLE read_pipe=NULL,write_pipe=NULL,null_input=NULL;
    wchar_t command[33000];
    char *bytes=NULL;
    size_t used=0u,capacity=8192u;
    DWORD read_count=0u,exit_code=1u;
    run_result *result=NULL;
    (void)unused;
    security.nLength=sizeof(security); security.lpSecurityDescriptor=NULL; security.bInheritHandle=TRUE;
    if(!CreatePipe(&read_pipe,&write_pipe,&security,0)) goto done;
    (void)SetHandleInformation(read_pipe,HANDLE_FLAG_INHERIT,0);
    null_input=CreateFileW(L"NUL",GENERIC_READ,FILE_SHARE_READ|FILE_SHARE_WRITE,&security,OPEN_EXISTING,FILE_ATTRIBUTE_NORMAL,NULL);
    if(null_input==INVALID_HANDLE_VALUE) { null_input=NULL; goto done; }
    ZeroMemory(&startup,sizeof(startup)); ZeroMemory(&process,sizeof(process));
    startup.cb=sizeof(startup); startup.dwFlags=STARTF_USESTDHANDLES;
    startup.hStdInput=null_input; startup.hStdOutput=write_pipe; startup.hStdError=write_pipe;
    if(swprintf(command,sizeof(command)/sizeof(command[0]),
        L"py.exe -3 -m reaper --engine treewalk --steps 1000000 \"%ls\"",g_source_path)<=0) goto done;
    if(!CreateProcessW(NULL,command,NULL,NULL,TRUE,CREATE_NO_WINDOW,NULL,NULL,&startup,&process)) goto done;
    CloseHandle(write_pipe); write_pipe=NULL;
    bytes=(char*)malloc(capacity+1u);
    if(!bytes) { TerminateProcess(process.hProcess,2); WaitForSingleObject(process.hProcess,INFINITE); CloseHandle(process.hThread); CloseHandle(process.hProcess); goto done; }
    for(;;) {
        if(used+4096u>capacity) {
            size_t next=capacity*2u;
            char *grown;
            if(next>MAX_LOG) next=MAX_LOG;
            if(next<=capacity) { char discard[4096]; if(!ReadFile(read_pipe,discard,sizeof(discard),&read_count,NULL)||read_count==0u) break; continue; }
            grown=(char*)realloc(bytes,next+1u); if(!grown) break;
            bytes=grown; capacity=next;
        }
        if(!ReadFile(read_pipe,bytes+used,(DWORD)((capacity-used)>4096u?4096u:(capacity-used)),&read_count,NULL)||read_count==0u) break;
        used+=read_count;
    }
    bytes[used]='\0';
    WaitForSingleObject(process.hProcess,INFINITE);
    (void)GetExitCodeProcess(process.hProcess,&exit_code);
    CloseHandle(process.hThread); CloseHandle(process.hProcess);
    result=(run_result*)calloc(1u,sizeof(*result));
    if(result) {
        wchar_t *wide=NULL;
        if(!utf8_to_wide(bytes,&wide)) {
            wide=(wchar_t*)malloc(128u*sizeof(wchar_t));
            if(wide) (void)wcscpy(wide,L"Reaper output was not valid UTF-8.\r\n");
        }
        result->output=wide; result->exit_code=exit_code;
        PostMessageW(g_main,WM_APP_RUN_DONE,0,(LPARAM)result);
    }
done:
    if(write_pipe) CloseHandle(write_pipe);
    if(read_pipe) CloseHandle(read_pipe);
    if(null_input) CloseHandle(null_input);
    free(bytes);
    if(!result) {
        result=(run_result*)calloc(1u,sizeof(*result));
        if(result) { result->output=(wchar_t*)malloc(160u*sizeof(wchar_t)); if(result->output) (void)wcscpy(result->output,L"Could not start Reaper. Install the Reaper CLI and Python launcher 'py'.\r\n"); result->exit_code=1u; PostMessageW(g_main,WM_APP_RUN_DONE,0,(LPARAM)result); }
    }
    return 0;
}
static void run_source(void)
{
    HANDLE thread;
    if(g_run_active) return;
    if(g_source_path[0]==L'\0'&&!save_source_dialog()) { status_text(L"Save a .rpr file before running."); return; }
    if(!save_editor_file()) { status_text(L"Save failed. Check the source path and permissions."); return; }
    console_text(L"Starting Reaper reference runtime...\r\n");
    g_run_active=1;
    EnableWindow(g_run,FALSE);
    thread=CreateThread(NULL,0,run_reaper_thread,NULL,0,NULL);
    if(!thread) { g_run_active=0; EnableWindow(g_run,TRUE);
        if(g_worker_thread){CloseHandle(g_worker_thread);g_worker_thread=NULL;} status_text(L"Could not create Reaper worker thread."); return; }
    g_worker_thread=thread;
    status_text(L"Reaper is running. The console will show its result.");
}
static void draw_plot(HWND window,HDC dc)
{
    RECT r,area,legend;HPEN grid,axis,yellow,white,old;HFONT old_font;int i,pw,ph;
    wchar_t value[64];GetClientRect(window,&r);FillRect(dc,&r,g_work_brush);
    old_font=(HFONT)SelectObject(dc,g_ui_font);
    draw_text(dc,L"Модель Лотка–Вольтерра",make_rect(0,4,r.right,34),g_ui_font,C_TEXT,DT_CENTER|DT_VCENTER|DT_SINGLELINE);
    area=make_rect(66,42,r.right-24,r.bottom-50);pw=area.right-area.left;ph=area.bottom-area.top;
    if(pw<40||ph<40){SelectObject(dc,old_font);return;}
    grid=CreatePen(PS_SOLID,1,C_GRID);axis=CreatePen(PS_SOLID,1,C_MUTED);
    yellow=CreatePen(PS_SOLID,3,C_YELLOW);white=CreatePen(PS_SOLID,3,C_WHITE);
    old=(HPEN)SelectObject(dc,grid);
    for(i=0;i<=8;i++){
        int x=area.left+pw*i/8;MoveToEx(dc,x,area.top,NULL);LineTo(dc,x,area.bottom);
        (void)swprintf(value,64,L"%.1f",2.5*(double)i);SetTextColor(dc,C_MUTED);TextOutW(dc,x-18,area.bottom+8,value,(int)wcslen(value));
    }
    for(i=0;i<=6;i++){
        int y=area.bottom-ph*i/6;MoveToEx(dc,area.left,y,NULL);LineTo(dc,area.right,y);
        (void)swprintf(value,64,L"%.1f",2.5*(double)i);TextOutW(dc,8,y-8,value,(int)wcslen(value));
    }
    SelectObject(dc,axis);MoveToEx(dc,area.left,area.top,NULL);LineTo(dc,area.left,area.bottom);LineTo(dc,area.right,area.bottom);
    SelectObject(dc,yellow);
    if(g_plot_ready&&g_count>1u){
        size_t n;
        for(n=0;n<g_count;n++){
            int x=area.left+(int)(((g_x[n]-g_bounds.x_min)/(g_bounds.x_max-g_bounds.x_min))*pw);
            int y=area.bottom-(int)(((g_y[n]-g_bounds.y_min)/(g_bounds.y_max-g_bounds.y_min))*ph);
            if(n==0u)MoveToEx(dc,x,y,NULL);else LineTo(dc,x,y);
        }
    }else{
        for(i=0;i<=400;i++){
            double t=20.0*i/400.0,v=7.1+5.25*cos(2.0*3.14159265358979323846*(t-0.7)/6.25);
            int x=area.left+(int)(t/20.0*pw),y=area.bottom-(int)(v/15.0*ph);
            if(i==0)MoveToEx(dc,x,y,NULL);else LineTo(dc,x,y);
        }
        SelectObject(dc,white);
        for(i=0;i<=400;i++){
            double t=20.0*i/400.0,v=3.8+2.45*cos(2.0*3.14159265358979323846*(t-2.0)/5.3);
            int x=area.left+(int)(t/20.0*pw),y=area.bottom-(int)(v/15.0*ph);
            if(i==0)MoveToEx(dc,x,y,NULL);else LineTo(dc,x,y);
        }
    }
    SetTextColor(dc,C_TEXT);TextOutW(dc,area.left+pw/2,r.bottom-18,L"t",1);TextOutW(dc,area.left-50,area.top+ph/2,L"y",1);
    legend=make_rect(area.right-155,area.top+8,area.right-8,area.top+62);
    {HBRUSH b=CreateSolidBrush(RGB(12,12,12));if(b){FillRect(dc,&legend,b);DeleteObject(b);}}
    SelectObject(dc,yellow);MoveToEx(dc,legend.left+10,legend.top+17,NULL);LineTo(dc,legend.left+32,legend.top+17);
    draw_text(dc,g_plot_ready?L"CSV series":L"x (добыча)",make_rect(legend.left+40,legend.top+5,legend.right,legend.top+26),g_small_font,C_WHITE,DT_LEFT|DT_VCENTER|DT_SINGLELINE);
    if(!g_plot_ready){
        SelectObject(dc,white);MoveToEx(dc,legend.left+10,legend.top+40,NULL);LineTo(dc,legend.left+32,legend.top+40);
        draw_text(dc,L"y (хищник)",make_rect(legend.left+40,legend.top+29,legend.right,legend.top+50),g_small_font,C_WHITE,DT_LEFT|DT_VCENTER|DT_SINGLELINE);
    }
    SelectObject(dc,old);DeleteObject(grid);DeleteObject(axis);DeleteObject(yellow);DeleteObject(white);if(old_font)SelectObject(dc,old_font);
}
static LRESULT CALLBACK plot_proc(HWND window,UINT message,WPARAM wparam,LPARAM lparam)
{
    switch(message) {
    case WM_PAINT: {
        PAINTSTRUCT paint; HDC dc=BeginPaint(window,&paint); draw_plot(window,dc); EndPaint(window,&paint); return 0;
    }
    case WM_LBUTTONDOWN: {
        int x=GET_X_LPARAM(lparam),y=GET_Y_LPARAM(lparam);
        RECT r; ksp_viewport v; ksp_hit hit;
        GetClientRect(window,&r);
        v.left=0;v.top=0;v.width=r.right;v.height=r.bottom;v.padding_left=64;v.padding_top=24;v.padding_right=20;v.padding_bottom=48;
        if(g_plot_ready&&ksp_hit_test(&g_series,1u,&g_bounds,&v,x,y,9.0,&hit)==KSP_OK) {
            wchar_t text[160];
            (void)swprintf(text,160,L"Point %u  x=%.9g  y=%.9g",(unsigned int)hit.point_index+1u,g_x[hit.point_index],g_y[hit.point_index]);
            status_text(text);
        }
        return 0;
    }
    default:return DefWindowProcW(window,message,wparam,lparam);
    }
}
static void choose_and_open(void)
{
    if(open_source_dialog()) {
        if(load_editor_file()) status_text(L"Source opened.");
        else status_text(L"Could not read source as bounded UTF-8.");
    }
}
static HWND make_button(HWND parent,int id,const wchar_t *label)
{
    return CreateWindowW(L"BUTTON",label,WS_CHILD|WS_VISIBLE|WS_CLIPSIBLINGS|BS_OWNERDRAW,
        0,0,100,32,parent,(HMENU)(INT_PTR)id,GetModuleHandleW(NULL),NULL);
}
static void draw_text(HDC dc,const wchar_t *text,RECT r,HFONT font,COLORREF color,UINT flags)
{
    HFONT old=(HFONT)SelectObject(dc,font?font:g_ui_font);
    SetBkMode(dc,TRANSPARENT);SetTextColor(dc,color);DrawTextW(dc,text,-1,&r,flags);
    if(old)SelectObject(dc,old);
}
static void draw_panel(HDC dc,pane_rect p,const wchar_t *title)
{
    RECT r,head;HBRUSH fill,line;HPEN pen,old;
    if(p.w<=0||p.h<=0)return;
    r=make_rect(p.x,p.y,p.x+p.w,p.y+p.h);head=r;head.bottom=p.y+34;
    fill=CreateSolidBrush(C_PANEL);line=CreateSolidBrush(C_BORDER);
    if(fill){FillRect(dc,&r,fill);DeleteObject(fill);}
    if(line){FrameRect(dc,&r,line);DeleteObject(line);}
    head.left+=12;head.right-=8;
    draw_text(dc,title,head,g_heading_font,C_TEXT,DT_LEFT|DT_VCENTER|DT_SINGLELINE|DT_END_ELLIPSIS);
    pen=CreatePen(PS_SOLID,1,C_BORDER);old=(HPEN)SelectObject(dc,pen);
    MoveToEx(dc,p.x+8,p.y+35,NULL);LineTo(dc,p.x+p.w-8,p.y+35);
    SelectObject(dc,old);DeleteObject(pen);
}
static void draw_header(HDC dc,int width)
{
    RECT r=make_rect(0,0,width,48),title=make_rect(80,0,250,48),sub=make_rect(250,0,470,48),menu=make_rect(width/3,0,width-170,48);
    HBRUSH fill=CreateSolidBrush(C_HEADER);
    if(fill){FillRect(dc,&r,fill);DeleteObject(fill);}
    {
        HPEN p=CreatePen(PS_SOLID,4,C_YELLOW),old=(HPEN)SelectObject(dc,p);
        POINT a[5]={{18,30},{29,12},{40,21},{50,10},{62,17}};
        POINT b[5]={{18,36},{30,24},{41,31},{52,22},{63,27}};
        POINT c[4]={{21,42},{34,34},{47,39},{60,33}};
        Polyline(dc,a,5);Polyline(dc,b,5);Polyline(dc,c,4);
        SelectObject(dc,old);DeleteObject(p);
    }
    draw_text(dc,L"Kaskad",title,g_title_font,C_WHITE,DT_LEFT|DT_VCENTER|DT_SINGLELINE);
    draw_text(dc,L"Scientific Studio  v2.0",sub,g_heading_font,C_WHITE,DT_LEFT|DT_VCENTER|DT_SINGLELINE);
    draw_text(dc,L"Файл       Правка       Вид       Вычисления       Инструменты       Приложения       Окно       Справка",
              menu,g_heading_font,C_WHITE,DT_CENTER|DT_VCENTER|DT_SINGLELINE|DT_END_ELLIPSIS);
    {
        HPEN p=CreatePen(PS_SOLID,1,C_BORDER),old=(HPEN)SelectObject(dc,p);
        MoveToEx(dc,12,47,NULL);LineTo(dc,width-12,47);SelectObject(dc,old);DeleteObject(p);
    }
}
static void draw_footer(HDC dc,int width,int height)
{
    int y=height-36;RECT r=make_rect(0,y,width,height),dot=make_rect(19,y+12,32,y+25);
    HBRUSH fill=CreateSolidBrush(C_HEADER),green=CreateSolidBrush(C_GREEN);
    HPEN p=CreatePen(PS_SOLID,1,C_BORDER),old;
    if(fill){FillRect(dc,&r,fill);DeleteObject(fill);}
    if(green){FillRect(dc,&dot,green);DeleteObject(green);}
    old=(HPEN)SelectObject(dc,p);MoveToEx(dc,12,y,NULL);LineTo(dc,width-12,y);SelectObject(dc,old);DeleteObject(p);
    draw_text(dc,g_status_line,make_rect(40,y+1,185,height-1),g_heading_font,C_WHITE,DT_LEFT|DT_VCENTER|DT_SINGLELINE|DT_END_ELLIPSIS);
    draw_text(dc,L"Движок: Reaper",make_rect(190,y+1,390,height-1),g_ui_font,C_MUTED,DT_CENTER|DT_VCENTER|DT_SINGLELINE);
    draw_text(dc,L"Точность: 1e−12  ▾",make_rect(410,y+1,630,height-1),g_ui_font,C_MUTED,DT_CENTER|DT_VCENTER|DT_SINGLELINE);
    draw_text(dc,L"Потоки: 16",make_rect(650,y+1,820,height-1),g_ui_font,C_MUTED,DT_CENTER|DT_VCENTER|DT_SINGLELINE);
    draw_text(dc,L"▰▰▱   ОЗУ: 412 МБ / 8 ГБ",make_rect(850,y+1,1080,height-1),g_ui_font,C_MUTED,DT_CENTER|DT_VCENTER|DT_SINGLELINE);
    draw_text(dc,L"CPU: 12%",make_rect(1100,y+1,1300,height-1),g_ui_font,C_MUTED,DT_CENTER|DT_VCENTER|DT_SINGLELINE);
    draw_text(dc,L"Проект: examples   ✓",make_rect(1320,y+1,width-18,height-1),g_heading_font,C_WHITE,DT_RIGHT|DT_VCENTER|DT_SINGLELINE);
}
static void layout_controls(HWND window)
{
    RECT r;int w,h,content_h,left_w,center_w,right_w,upper_h,lower_y,lower_h;
    int project_h,workspace_h,lower_total,console_w,results_w,help_w;
    int i,x,cat_w,tool_x,tool_total=0;int tool_widths[13]={72,82,88,92,70,88,88,96,78,86,92,76,100};
    GetClientRect(window,&r);w=r.right;h=r.bottom;if(w<900||h<500)return;
    x=12;cat_w=(w-24-8*7)/9;
    for(i=0;i<9;i++){if(g_categories[i])MoveWindow(g_categories[i],x,56,cat_w,58,TRUE);x+=cat_w+7;}
    for(i=0;i<13;i++)tool_total+=tool_widths[i];
    tool_x=12;
    for(i=0;i<13;i++){
        int tw=(tool_widths[i]*(w-24-12*5))/tool_total;
        if(i==12)tw=(w-12)-tool_x;
        if(g_tools[i])MoveWindow(g_tools[i],tool_x,122,tw,52,TRUE);
        tool_x+=tw+5;
    }
    content_h=h-36-182-8;
    left_w=w*195/1000;if(left_w<280)left_w=280;
    right_w=w*395/1000;if(right_w<480)right_w=480;
    center_w=w-left_w-right_w-32-24;
    if(center_w<350){left_w=(w-56)*22/100;right_w=(w-56)*39/100;center_w=w-left_w-right_w-56;}
    upper_h=(content_h-8)*58/100;if(upper_h<300)upper_h=300;if(upper_h>content_h-170)upper_h=content_h-170;
    lower_y=182+upper_h+8;lower_h=content_h-upper_h-8;
    project_h=content_h*31/100;workspace_h=(content_h-project_h)*38/100;
    lower_total=center_w+right_w;console_w=lower_total*41/100;results_w=lower_total*29/100;help_w=lower_total-console_w-results_w-16;
    p_project=make_pane(12,182,left_w,project_h);
    p_workspace=make_pane(12,182+project_h+8,left_w,workspace_h);
    p_modules=make_pane(12,182+project_h+workspace_h+16,left_w,content_h-project_h-workspace_h-16);
    p_editor=make_pane(12+left_w+8,182,center_w,upper_h);
    p_plot=make_pane(12+left_w+16+center_w,182,right_w,upper_h);
    p_console=make_pane(12+left_w+8,lower_y,console_w,lower_h);
    p_results=make_pane(p_console.x+console_w+8,lower_y,results_w,lower_h);
    p_help=make_pane(p_results.x+results_w+8,lower_y,help_w,lower_h);
    if(g_nav)MoveWindow(g_nav,p_project.x+8,p_project.y+42,p_project.w-16,p_project.h-50,TRUE);
    if(g_data)MoveWindow(g_data,p_workspace.x+8,p_workspace.y+42,p_workspace.w-16,p_workspace.h-50,TRUE);
    if(g_modules)MoveWindow(g_modules,p_modules.x+8,p_modules.y+42,p_modules.w-16,p_modules.h-50,TRUE);
    for(i=0;i<3;i++)if(g_doc_tabs[i])MoveWindow(g_doc_tabs[i],p_editor.x+8+i*154,p_editor.y+39,148,30,TRUE);
    if(g_doc_new)MoveWindow(g_doc_new,p_editor.x+8+3*154,p_editor.y+39,42,30,TRUE);
    if(g_editor)MoveWindow(g_editor,p_editor.x+8,p_editor.y+74,p_editor.w-16,p_editor.h-82,TRUE);
    if(g_plot_tab)MoveWindow(g_plot_tab,p_plot.x+8,p_plot.y+39,144,30,TRUE);
    if(g_plot)MoveWindow(g_plot,p_plot.x+8,p_plot.y+74,p_plot.w-16,p_plot.h-82,TRUE);
    if(g_console_tab)MoveWindow(g_console_tab,p_console.x+8,p_console.y+39,112,30,TRUE);
    if(g_history_tab)MoveWindow(g_history_tab,p_console.x+124,p_console.y+39,112,30,TRUE);
    if(g_console)MoveWindow(g_console,p_console.x+8,p_console.y+74,p_console.w-16,p_console.h-82,TRUE);
    if(g_history)MoveWindow(g_history,p_console.x+8,p_console.y+74,p_console.w-16,p_console.h-82,TRUE);
    if(g_results)MoveWindow(g_results,p_results.x+8,p_results.y+42,p_results.w-16,p_results.h-50,TRUE);
    if(g_help)MoveWindow(g_help,p_help.x+8,p_help.y+42,p_help.w-16,p_help.h-50,TRUE);
    if(g_csv)MoveWindow(g_csv,p_workspace.x+p_workspace.w-116,p_workspace.y+3,104,28,TRUE);
    if(g_demo)MoveWindow(g_demo,p_plot.x+p_plot.w-124,p_plot.y+3,112,28,TRUE);
    if(g_clear)MoveWindow(g_clear,p_console.x+p_console.w-100,p_console.y+3,88,28,TRUE);
    if(g_win_min)MoveWindow(g_win_min,w-150,8,42,32,TRUE);
    if(g_win_max)MoveWindow(g_win_max,w-104,8,42,32,TRUE);
    if(g_win_close)MoveWindow(g_win_close,w-58,8,42,32,TRUE);
}
static HWND make_edit(HWND parent,int id,DWORD style)
{
    return CreateWindowExW(WS_EX_CLIENTEDGE,L"EDIT",L"",WS_CHILD|WS_VISIBLE|style,
        0,0,100,100,parent,(HMENU)(INT_PTR)id,GetModuleHandleW(NULL),NULL);
}
static void create_controls(HWND window)
{
    static const wchar_t *cats[9]={L"▦  Рабочая среда",L"Σ  Вычисления",L"∿  Графики",L"[A]  Линейная алгебра",L"▥  Статистика",L"◎  Оптимизация",L"∂  ODE/PDE",L"{x}  Символика",L"◇  Приложения ▾"};
    static const wchar_t *tools[13]={L"＋ Новый",L"▱ Открыть",L"▣ Сохранить",L"▶ Запуск",L"■ Стоп",L"▤ Редактор",L"▣ Консоль",L"▤ Переменные",L"▱ Файлы",L"⌁ Графики",L"▦ Приложения",L"? Справка",L"▣ Документация"};
    int i;
    for(i=0;i<9;i++){g_categories[i]=make_button(window,ID_CAT_BASE+i,cats[i]);SendMessageW(g_categories[i],WM_SETFONT,(WPARAM)g_heading_font,TRUE);}
    for(i=0;i<13;i++){g_tools[i]=make_button(window,ID_TOOL_BASE+i,tools[i]);SendMessageW(g_tools[i],WM_SETFONT,(WPARAM)g_heading_font,TRUE);}
    g_new=g_tools[0];g_open=g_tools[1];g_save=g_tools[2];g_run=g_tools[3];g_stop=g_tools[4];
    g_doc_tabs[0]=make_button(window,ID_DOC_ODE,L"ode_system.rpr");
    g_doc_tabs[1]=make_button(window,ID_DOC_REGRESSION,L"regression.rpr");
    g_doc_tabs[2]=make_button(window,ID_DOC_PDE,L"pde_heat.rpr");
    g_doc_new=make_button(window,ID_DOC_NEW,L"＋");
    g_plot_tab=make_button(window,ID_PLOT_TAB,L"▥  График 1");
    g_console_tab=make_button(window,ID_CONSOLE_TAB,L"▣ Консоль");
    g_history_tab=make_button(window,ID_HISTORY_TAB,L"История");
    g_win_min=make_button(window,ID_WIN_MIN,L"—");g_win_max=make_button(window,ID_WIN_MAX,L"□");g_win_close=make_button(window,ID_WIN_CLOSE,L"×");
    g_nav=make_edit(window,ID_PROJECT,ES_MULTILINE|ES_READONLY|ES_AUTOVSCROLL|WS_VSCROLL);
    g_data=make_edit(window,ID_WORKSPACE,ES_MULTILINE|ES_READONLY|ES_AUTOVSCROLL|WS_VSCROLL);
    g_modules=make_edit(window,ID_MODULES,ES_MULTILINE|ES_READONLY|ES_AUTOVSCROLL|WS_VSCROLL);
    g_editor=make_edit(window,ID_EDITOR,ES_MULTILINE|ES_AUTOVSCROLL|ES_WANTRETURN|WS_VSCROLL|WS_HSCROLL);
    g_console=make_edit(window,ID_CONSOLE,ES_MULTILINE|ES_READONLY|ES_AUTOVSCROLL|WS_VSCROLL);
    g_history=make_edit(window,ID_HISTORY,ES_MULTILINE|ES_READONLY|ES_AUTOVSCROLL|WS_VSCROLL);
    g_results=make_edit(window,ID_RESULTS,ES_MULTILINE|ES_READONLY|ES_AUTOVSCROLL|WS_VSCROLL);
    g_help=make_edit(window,ID_HELP,ES_MULTILINE|ES_READONLY|ES_AUTOVSCROLL|WS_VSCROLL);
    g_plot=CreateWindowExW(0,PLOT_CLASS,L"",WS_CHILD|WS_VISIBLE|WS_CLIPSIBLINGS,0,0,100,100,window,(HMENU)(INT_PTR)ID_PLOT,GetModuleHandleW(NULL),NULL);
    g_csv=make_button(window,ID_CSV,L"↥ CSV");g_demo=make_button(window,ID_DEMO,L"▶ Demo");g_clear=make_button(window,ID_CLEAR,L"× Очистить");
    SetWindowTextW(g_nav,L"▾  📁 examples\r\n    ▤  ode_system.rpr\r\n    ▤  regression.rpr\r\n    ▤  pde_heat.rpr\r\n    ▸  📁 data/\r\n    ▸  📁 results/\r\n");
    SetWindowTextW(g_data,L"Имя                 Размер       Тип\r\n──────────────────────────────\r\n▤  A                 1000×1000    sparse\r\n▤  x                 201×1        double\r\n▤  t                 201×1        double\r\n▤  y                 201×1        double\r\n▤  beta              2×1          double\r\n");
    SetWindowTextW(g_modules,L"☑  LinearAlgebra                      ✓\r\n☑  Sparse                             ✓\r\n☑  Statistics                         ✓\r\n☑  Optimization                       ✓\r\n☑  ODE                                ✓\r\n☑  PDE                                ✓\r\n☑  Symbolic                           ✓\r\n☑  Plot                               ✓\r\n");
    SetWindowTextW(g_editor,L"# Kaskad Script — решение системы ОДУ (Лотка–Вольтерра)\r\nuse Kaskad.ODE;\r\nuse Kaskad.Plot;\r\n\r\nf := (t, y) -> [\r\n    1.5 * y[1] - 1.0 * y[1] * y[2],\r\n   -3.0 * y[2] + 1.0 * y[1] * y[2]\r\n];\r\n\r\ny0 := [10.0, 5.0];\r\ntspan := [0.0, 20.0];\r\nsol := ode45(f, tspan, y0);\r\nplot(sol.t, sol.y[:,1], label=\"x (добыча)\");\r\nplot(sol.t, sol.y[:,2], label=\"y (хищник)\");\r\ngrid(true); legend(); title(\"Модель Лотка–Вольтерра\");\r\n");
    SetWindowTextW(g_console,L">> run(\"ode_system.rpr\")\r\nODE45: шагов = 2 341, f-вычислений = 14 046\r\n\r\n>> size(sol.y)\r\nans = 201 × 2\r\n\r\n>> max(sol.y[:,1])\r\nans = 12.9784\r\n\r\n>>");
    SetWindowTextW(g_history,L"История вычислений\r\n\r\n12:46:08  ode_system.rpr — выполнен\r\n12:45:51  regression.rpr — выполнен\r\n12:44:02  pde_heat.rpr — сохранён\r\n");
    SetWindowTextW(g_results,L"Показатель                 Значение\r\n──────────────────────────────\r\nmax(x)                       12.9784\r\nmin(x)                        2.4871\r\nmax(y)                        6.4139\r\nmin(y)                        1.9375\r\nпериод (≈)                    5.2812\r\n");
    SetWindowTextW(g_help,L"ode45\r\nРешение задачи Коши для системы ОДУ методом Дормана–Принса (5,4).\r\n\r\n▸ Синтаксис\r\nsol := ode45(f, tspan, y0, options);\r\n\r\n▸ Параметры\r\ntspan — интервал интегрирования\r\ny0 — начальное состояние\r\noptions — допуски и ограничения шага\r\n");
    {
        HWND edits[8]={g_nav,g_data,g_modules,g_editor,g_console,g_history,g_results,g_help};
        for(i=0;i<8;i++)SendMessageW(edits[i],WM_SETFONT,(WPARAM)((i==3||i==4||i==5||i==6)?g_mono_font:g_ui_font),TRUE);
        for(i=0;i<9;i++)SendMessageW(g_categories[i],WM_SETFONT,(WPARAM)g_heading_font,TRUE);
        for(i=0;i<13;i++)SendMessageW(g_tools[i],WM_SETFONT,(WPARAM)g_heading_font,TRUE);
        SendMessageW(g_editor,EM_SETLIMITTEXT,(WPARAM)MAX_SOURCE,0);
    }
    ShowWindow(g_history,SW_HIDE);EnableWindow(g_stop,FALSE);
}
static void draw_command_button(const DRAWITEMSTRUCT *item)
{
    RECT r,focus;HBRUSH fill,line;COLORREF bg,fg;HFONT old;wchar_t label[128];
    int id,selected=0,toolbar=0,category=0,tab=0,run=0;
    if(!item||!item->hwndItem||!item->hDC)return;
    id=(int)item->CtlID;r=item->rcItem;focus=r;
    if(id>=ID_CAT_BASE&&id<ID_CAT_BASE+9){category=1;selected=(id-ID_CAT_BASE)==g_active_category;}
    if(id>=ID_TOOL_BASE&&id<ID_TOOL_BASE+13)toolbar=1;
    if(id==ID_TOOL_BASE+3)run=1;
    if(id==ID_DOC_ODE||id==ID_DOC_REGRESSION||id==ID_DOC_PDE){
        tab=1;selected=((id==ID_DOC_ODE&&g_active_doc==0)||(id==ID_DOC_REGRESSION&&g_active_doc==1)||(id==ID_DOC_PDE&&g_active_doc==2));
    }
    if(id==ID_CONSOLE_TAB){tab=1;selected=1;}
    if(id==ID_WIN_CLOSE)run=1;
    bg=(selected||run)?C_YELLOW:(category?C_WHITE:C_RAISED);
    fg=(selected||run||category)?C_PAGE:C_TEXT;
    if(tab&&!selected){bg=C_WHITE;fg=C_PAGE;}
    if(toolbar){bg=run?C_YELLOW:C_WHITE;fg=C_PAGE;}
    if(id==ID_TOOL_BASE+4){bg=RGB(220,220,220);fg=C_MUTED;}
    if(item->itemState&ODS_SELECTED)bg=(selected||run)?RGB(222,198,0):RGB(190,190,190);
    if(item->itemState&ODS_DISABLED){bg=RGB(45,45,45);fg=C_MUTED;}
    fill=CreateSolidBrush(bg);line=CreateSolidBrush((selected||run)?C_YELLOW:C_BORDER);
    if(fill){FillRect(item->hDC,&r,fill);DeleteObject(fill);}
    if(line){FrameRect(item->hDC,&r,line);DeleteObject(line);}
    SetBkMode(item->hDC,TRANSPARENT);SetTextColor(item->hDC,fg);
    old=(HFONT)SelectObject(item->hDC,(category||toolbar)?g_heading_font:g_ui_font);
    (void)GetWindowTextW(item->hwndItem,label,128);InflateRect(&r,-5,-2);
    DrawTextW(item->hDC,label,-1,&r,DT_CENTER|DT_VCENTER|DT_SINGLELINE|DT_END_ELLIPSIS);
    if(item->itemState&ODS_FOCUS){InflateRect(&focus,-4,-4);DrawFocusRect(item->hDC,&focus);}
    if(old)SelectObject(item->hDC,old);
}
static void set_document(int index)
{
    static const wchar_t *code[3]={
        L"# Kaskad Script — решение системы ОДУ (Лотка–Вольтерра)\r\nuse Kaskad.ODE;\r\nuse Kaskad.Plot;\r\n\r\nf := (t, y) -> [\r\n    1.5 * y[1] - 1.0 * y[1] * y[2],\r\n   -3.0 * y[2] + 1.0 * y[1] * y[2]\r\n];\r\ny0 := [10.0, 5.0];\r\ntspan := [0.0, 20.0];\r\nsol := ode45(f, tspan, y0);\r\nplot(sol.t, sol.y[:,1], label=\"x (добыча)\");\r\nplot(sol.t, sol.y[:,2], label=\"y (хищник)\");\r\n",
        L"# Regression — оценка линейной модели\r\nuse Kaskad.Statistics;\r\nx := [1, 2, 3, 4, 5, 6];\r\ny := [2.1, 3.8, 6.2, 7.9, 10.1, 11.8];\r\nfit := linear_regression(x, y);\r\nprint(fit.slope); print(fit.intercept); print(fit.r_squared);\r\n",
        L"# PDE heat — уравнение теплопроводности\r\nuse Kaskad.PDE;\r\nlength := 1.0; alpha := 0.01;\r\nx := linspace(0.0, length, 101);\r\nu0 := sin(pi * x);\r\nsolution := heat1d(alpha, x, [0.0, 2.0], u0);\r\nfigure(solution);\r\n"
    };
    int i;if(index<0||index>2)return;
    g_active_doc=index;SetWindowTextW(g_editor,code[index]);g_source_path[0]=L'\0';
    for(i=0;i<3;i++)InvalidateRect(g_doc_tabs[i],NULL,TRUE);
    status_text(index==0?L"Открыта вкладка ode_system.rpr":(index==1?L"Открыта вкладка regression.rpr":L"Открыта вкладка pde_heat.rpr"));
}
static void show_history(int history)
{
    ShowWindow(g_console,history?SW_HIDE:SW_SHOW);ShowWindow(g_history,history?SW_SHOW:SW_HIDE);
    InvalidateRect(g_console_tab,NULL,TRUE);InvalidateRect(g_history_tab,NULL,TRUE);
}
static void activate_category(int index)
{
    int i;if(index<0||index>=9)return;g_active_category=index;
    for(i=0;i<9;i++)InvalidateRect(g_categories[i],NULL,TRUE);
    switch(index){
    case 0:SetFocus(g_editor);status_text(L"Рабочая среда: проект, редактор и график.");break;
    case 1:SetFocus(g_console);status_text(L"Вычисления: запуск Reaper и вывод.");break;
    case 2:SetFocus(g_plot);status_text(L"Графики: нативная поверхность построения.");break;
    case 3:SetFocus(g_data);status_text(L"Линейная алгебра: матрицы и sparse CSR.");break;
    case 4:SetFocus(g_results);status_text(L"Статистика: сводка параметров и регрессия.");break;
    case 5:SetFocus(g_results);status_text(L"Оптимизация: поиск минимума.");break;
    case 6:SetFocus(g_help);status_text(L"ODE/PDE: интеграторы и модели.");break;
    case 7:SetFocus(g_editor);status_text(L"Символика: выражения и аналитические операции.");break;
    default:SetFocus(g_modules);status_text(L"Приложения и вычислительные модули.");break;
    }
}
static LRESULT CALLBACK app_proc(HWND window,UINT message,WPARAM wparam,LPARAM lparam)
{
    switch(message){
    case WM_GETMINMAXINFO:{MINMAXINFO *m=(MINMAXINFO*)lparam;if(m){m->ptMinTrackSize.x=1360;m->ptMinTrackSize.y=820;}return 0;}
    case WM_CREATE:create_controls(window);layout_controls(window);return 0;
    case WM_SIZE:layout_controls(window);InvalidateRect(window,NULL,FALSE);return 0;
    case WM_ERASEBKGND:return 1;
    case WM_NCHITTEST:{
        LRESULT hit=DefWindowProcW(window,message,wparam,lparam);
        if(hit!=HTCLIENT)return hit;
        {POINT p;p.x=GET_X_LPARAM(lparam);p.y=GET_Y_LPARAM(lparam);if(ScreenToClient(window,&p)&&p.y>=0&&p.y<48)return HTCAPTION;}
        return HTCLIENT;
    }
    case WM_COMMAND:{
        int id=LOWORD(wparam);
        if(id>=ID_CAT_BASE&&id<ID_CAT_BASE+9){activate_category(id-ID_CAT_BASE);return 0;}
        switch(id){
        case ID_TOOL_BASE+0:g_source_path[0]=L'\0';SetWindowTextW(g_editor,L"");status_text(L"Создан новый документ.");return 0;
        case ID_TOOL_BASE+1:choose_and_open();return 0;
        case ID_TOOL_BASE+2:if(g_source_path[0]==L'\0'&&!save_source_dialog())return 0;status_text(save_editor_file()?L"Исходный файл сохранён.":L"Ошибка сохранения.");return 0;
        case ID_TOOL_BASE+3:run_source();return 0;
        case ID_TOOL_BASE+4:status_text(L"Остановка задачи: отмена Reaper worker будет подключена отдельным действием.");return 0;
        case ID_TOOL_BASE+5:SetFocus(g_editor);return 0;
        case ID_TOOL_BASE+6:SetFocus(g_console);show_history(0);return 0;
        case ID_TOOL_BASE+7:SetFocus(g_data);return 0;
        case ID_TOOL_BASE+8:SetFocus(g_nav);return 0;
        case ID_TOOL_BASE+9:SetFocus(g_plot);return 0;
        case ID_TOOL_BASE+10:SetFocus(g_modules);return 0;
        case ID_TOOL_BASE+11:SetFocus(g_help);return 0;
        case ID_TOOL_BASE+12:SetFocus(g_help);status_text(L"Справка по вычислительным модулям.");return 0;
        case ID_OPEN:choose_and_open();return 0;
        case ID_SAVE:if(g_source_path[0]==L'\0'&&!save_source_dialog())return 0;status_text(save_editor_file()?L"Файл сохранён.":L"Ошибка сохранения.");return 0;
        case ID_RUN:run_source();return 0;
        case ID_CSV:if(!import_csv())status_text(L"CSV: ожидались два числовых столбца.");return 0;
        case ID_DEMO:load_demo_plot();return 0;
        case ID_CLEAR:console_text(L"Консоль очищена.\r\n");return 0;
        case ID_DOC_ODE:set_document(0);return 0;
        case ID_DOC_REGRESSION:set_document(1);return 0;
        case ID_DOC_PDE:set_document(2);return 0;
        case ID_DOC_NEW:g_source_path[0]=L'\0';SetWindowTextW(g_editor,L"# Новый Reaper документ\r\n\r\n");status_text(L"Создана новая вкладка исходника.");return 0;
        case ID_PLOT_TAB:SetFocus(g_plot);return 0;
        case ID_CONSOLE_TAB:show_history(0);return 0;
        case ID_HISTORY_TAB:show_history(1);return 0;
        case ID_WIN_MIN:ShowWindow(window,SW_MINIMIZE);return 0;
        case ID_WIN_MAX:ShowWindow(window,IsZoomed(window)?SW_RESTORE:SW_MAXIMIZE);return 0;
        case ID_WIN_CLOSE:SendMessageW(window,WM_CLOSE,0,0);return 0;
        default:break;
        }
        break;
    }
    case WM_APP_RUN_DONE:{
        run_result *result=(run_result*)lparam;wchar_t suffix[128];
        g_run_active=0;EnableWindow(g_run,TRUE);EnableWindow(g_stop,FALSE);
        if(g_worker_thread){CloseHandle(g_worker_thread);g_worker_thread=NULL;}
        if(result){
            if(result->output){console_text(result->output);free(result->output);}
            (void)swprintf(suffix,128,L"\r\n\r\n[Reaper exit code: %lu]\r\n",(unsigned long)result->exit_code);
            append_console(suffix);
            status_text(result->exit_code==0?L"Reaper завершил вычисление успешно.":L"Reaper вернул ненулевой код. Смотри консоль.");
            free(result);
        }
        return 0;
    }
    case WM_DRAWITEM:{const DRAWITEMSTRUCT *item=(const DRAWITEMSTRUCT*)lparam;if(item){draw_command_button(item);return TRUE;}break;}
    case WM_CTLCOLORSTATIC:{HDC dc=(HDC)wparam;SetTextColor(dc,C_MUTED);SetBkColor(dc,C_HEADER);return (LRESULT)g_header_brush;}
    case WM_CTLCOLOREDIT:{
        HDC dc=(HDC)wparam;HWND ctl=(HWND)lparam;SetTextColor(dc,C_TEXT);
        if(ctl==g_editor){SetBkColor(dc,C_WORK);return (LRESULT)g_work_brush;}
        SetBkColor(dc,C_PANEL);return (LRESULT)g_panel_brush;
    }
    case WM_PAINT:{
        PAINTSTRUCT ps;HDC dc=BeginPaint(window,&ps);RECT r;GetClientRect(window,&r);FillRect(dc,&r,g_page_brush);
        draw_header(dc,r.right);
        draw_panel(dc,p_project,L"▣  Проект: examples   ⋮");
        draw_panel(dc,p_workspace,L"▤  Рабочая область   ⋮");
        draw_panel(dc,p_modules,L"▦  Пакеты (Модули)   ⋮");
        draw_panel(dc,p_editor,L"Редактор исходного кода");
        draw_panel(dc,p_plot,L"График / Figure");
        draw_panel(dc,p_console,L"Результаты выполнения");
        draw_panel(dc,p_results,L"Результаты");
        draw_panel(dc,p_help,L"Справка: ode45");
        draw_footer(dc,r.right,r.bottom);EndPaint(window,&ps);return 0;
    }
    case WM_CLOSE:
        if(g_run_active){MessageBoxW(window,L"Reaper ещё выполняет расчёт. Дождись результата перед закрытием Studio.",L"Kaskad Studio",MB_ICONINFORMATION|MB_OK);return 0;}
        DestroyWindow(window);return 0;
    case WM_DESTROY:
        free(g_x);free(g_y);
        if(g_ui_font)DeleteObject(g_ui_font);if(g_heading_font)DeleteObject(g_heading_font);
        if(g_mono_font)DeleteObject(g_mono_font);if(g_small_font)DeleteObject(g_small_font);if(g_title_font)DeleteObject(g_title_font);
        if(g_page_brush)DeleteObject(g_page_brush);if(g_panel_brush)DeleteObject(g_panel_brush);
        if(g_work_brush)DeleteObject(g_work_brush);if(g_header_brush)DeleteObject(g_header_brush);
        PostQuitMessage(0);return 0;
    default:return DefWindowProcW(window,message,wparam,lparam);
    }
    return DefWindowProcW(window,message,wparam,lparam);
}
int WINAPI WinMain(HINSTANCE instance,HINSTANCE previous,LPSTR command_line,int show)
{
    WNDCLASSW app_class,plot_class;
    MSG message;
    (void)previous;(void)command_line;
    g_page_brush=CreateSolidBrush(C_PAGE);g_header_brush=CreateSolidBrush(C_HEADER);
    g_panel_brush=CreateSolidBrush(C_PANEL);g_work_brush=CreateSolidBrush(C_WORK);
    g_ui_font=CreateFontW(-15,0,0,0,FW_NORMAL,FALSE,FALSE,FALSE,DEFAULT_CHARSET,OUT_DEFAULT_PRECIS,CLIP_DEFAULT_PRECIS,CLEARTYPE_QUALITY,DEFAULT_PITCH|FF_DONTCARE,L"Segoe UI");
    g_heading_font=CreateFontW(-14,0,0,0,FW_SEMIBOLD,FALSE,FALSE,FALSE,DEFAULT_CHARSET,OUT_DEFAULT_PRECIS,CLIP_DEFAULT_PRECIS,CLEARTYPE_QUALITY,DEFAULT_PITCH|FF_DONTCARE,L"Segoe UI");
    g_small_font=CreateFontW(-12,0,0,0,FW_NORMAL,FALSE,FALSE,FALSE,DEFAULT_CHARSET,OUT_DEFAULT_PRECIS,CLIP_DEFAULT_PRECIS,CLEARTYPE_QUALITY,DEFAULT_PITCH|FF_DONTCARE,L"Segoe UI");
    g_title_font=CreateFontW(-28,0,0,0,FW_BOLD,FALSE,FALSE,FALSE,DEFAULT_CHARSET,OUT_DEFAULT_PRECIS,CLIP_DEFAULT_PRECIS,CLEARTYPE_QUALITY,DEFAULT_PITCH|FF_DONTCARE,L"Segoe UI Semibold");
    g_mono_font=CreateFontW(-14,0,0,0,FW_NORMAL,FALSE,FALSE,FALSE,DEFAULT_CHARSET,OUT_DEFAULT_PRECIS,CLIP_DEFAULT_PRECIS,CLEARTYPE_QUALITY,FIXED_PITCH|FF_MODERN,L"Consolas");
    if(!g_page_brush||!g_header_brush||!g_panel_brush||!g_work_brush||!g_ui_font||!g_heading_font||!g_mono_font||!g_small_font||!g_title_font) return 2;
    ZeroMemory(&plot_class,sizeof(plot_class));plot_class.lpfnWndProc=plot_proc;plot_class.hInstance=instance;plot_class.hCursor=LoadCursorW(NULL,IDC_CROSS);plot_class.hbrBackground=g_panel_brush;plot_class.lpszClassName=PLOT_CLASS;
    if(!RegisterClassW(&plot_class))return 2;
    ZeroMemory(&app_class,sizeof(app_class));app_class.lpfnWndProc=app_proc;app_class.hInstance=instance;app_class.hCursor=LoadCursorW(NULL,IDC_ARROW);app_class.hbrBackground=g_page_brush;app_class.lpszClassName=APP_CLASS;
    if(!RegisterClassW(&app_class))return 2;
    g_main=CreateWindowExW(WS_EX_APPWINDOW,APP_CLASS,L"Kaskad | Scientific Studio v2.0",
        WS_POPUP|WS_THICKFRAME|WS_MINIMIZEBOX|WS_MAXIMIZEBOX|WS_SYSMENU|WS_CLIPCHILDREN,
        CW_USEDEFAULT,CW_USEDEFAULT,1680,1020,NULL,NULL,instance,NULL);
    if(!g_main)return 2;
    {
        ACCEL accel[3]={{FVIRTKEY,VK_F5,ID_RUN},{FVIRTKEY|FCONTROL,'O',ID_OPEN},{FVIRTKEY|FCONTROL,'S',ID_SAVE}};
        HACCEL keys=CreateAcceleratorTableW(accel,3);
        ShowWindow(g_main,show);UpdateWindow(g_main);
        while(GetMessageW(&message,NULL,0,0)>0) {
            if(!keys||!TranslateAcceleratorW(g_main,keys,&message)){TranslateMessage(&message);DispatchMessageW(&message);}
        }
        if(keys)DestroyAcceleratorTable(keys);
    }
    return (int)message.wParam;
}
