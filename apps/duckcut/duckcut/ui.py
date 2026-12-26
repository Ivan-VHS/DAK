"""Compact Tk desktop front end for DuckCut."""
from __future__ import annotations
import queue, shutil, subprocess, tempfile, threading, tkinter as tk
from pathlib import Path
from tkinter import filedialog, messagebox, ttk
from .media_engine import MediaEngineError, discover_tools, probe_media, render_project
from .model import ProjectError, add_track, new_project, remove_clip, split_clip, timeline_duration, validate_project
from .project_store import load_project, save_project
from .rpr_bridge import RprBridgeError, check_application_sources, validate_with_reaper

BG, PANEL, FIELD, FG, MUTED, YELLOW = "#0b0b0b", "#171717", "#252525", "#f4f4f0", "#999990", "#f2d300"

class DuckCutApp:
    def __init__(self, root):
        self.root, self.project, self.path = root, new_project(), None
        self.selected, self.dirty, self.rendering, self.closing = None, False, False, False
        self.ffmpeg, self.ffprobe = discover_tools()
        self.events, self.cancel = queue.Queue(), None
        self.image = None
        root.title("DuckCut · Duck"); root.geometry("1120x740"); root.minsize(880, 600); root.configure(bg=BG)
        root.protocol("WM_DELETE_WINDOW", self.close)
        self.build(); self.refresh(); root.after(120, self.poll)
        if not self.ffmpeg or not self.ffprobe: self.status.set("Установи FFmpeg + FFprobe и добавь их в PATH.")

    def button(self, parent, text, command, primary=False):
        return tk.Button(parent, text=text, command=command, textvariable=None, bg=YELLOW if primary else FIELD,
                         fg=BG if primary else FG, activebackground=YELLOW, relief="flat", bd=0,
                         padx=9, pady=6, font=("Segoe UI", 9, "bold"))

    def build(self):
        top=tk.Frame(self.root,bg=BG,padx=14,pady=10); top.pack(fill="x")
        tk.Label(top,text="DuckCut",bg=BG,fg=FG,font=("Segoe UI",22,"bold")).pack(side="left")
        tk.Label(top,text="ПРОСТОЙ ВИДЕОМОНТАЖ",bg=BG,fg=MUTED,font=("Segoe UI",8,"bold")).pack(side="left",padx=12)
        actions=tk.Frame(top,bg=BG); actions.pack(side="right")
        for label,fn in (("Новый",self.new),("Открыть",self.open),("Сохранить",self.save),("+ Медиа",self.import_media),("Экспорт",self.export)):
            self.button(actions,label,fn,label in ("+ Медиа","Экспорт")).pack(side="left",padx=2)
        ttk.Separator(self.root).pack(fill="x")
        split=ttk.Panedwindow(self.root,orient="horizontal"); split.pack(fill="both",expand=True,padx=14,pady=12)
        main=tk.Frame(split,bg=BG); side=tk.Frame(split,bg=PANEL,padx=12,pady=10,width=275); side.pack_propagate(False)
        split.add(main,weight=4); split.add(side,weight=1)
        preview=tk.Frame(main,bg=PANEL,padx=10,pady=8); preview.pack(fill="both",expand=True)
        bar=tk.Frame(preview,bg=PANEL); bar.pack(fill="x")
        tk.Label(bar,text="ПРЕДПРОСМОТР",bg=PANEL,fg=MUTED).pack(side="left")
        self.button(bar,"Кадр",self.preview_frame).pack(side="right")
        self.button(bar,"▶ Исходник",self.play_source).pack(side="right",padx=3)
        self.preview=tk.Label(preview,text="Добавь видео или изображение",bg="#050505",fg=MUTED,font=("Segoe UI",13))
        self.preview.pack(fill="both",expand=True,pady=7)
        self.preview_note=tk.Label(preview,text="Кадр исходного файла",bg=PANEL,fg=MUTED,anchor="w"); self.preview_note.pack(fill="x")
        row=tk.Frame(main,bg=BG,pady=8); row.pack(fill="x")
        tk.Label(row,text="ТАЙМЛАЙН",bg=BG,fg=FG,font=("Segoe UI",10,"bold")).pack(side="left")
        self.duration=tk.Label(row,text="0 сек",bg=BG,fg=YELLOW); self.duration.pack(side="right")
        self.button(row,"+ Видео",lambda:self.add_track("video")).pack(side="right",padx=3)
        self.button(row,"+ Звук",lambda:self.add_track("audio")).pack(side="right",padx=3)
        frame=tk.Frame(main,bg=PANEL); frame.pack(fill="x",pady=(0,4))
        self.timeline=tk.Canvas(frame,bg="#111111",height=224,highlightthickness=0,scrollregion=(0,0,900,260))
        self.timeline.grid(row=0,column=0,sticky="nsew")
        xscroll=ttk.Scrollbar(frame,orient="horizontal",command=self.timeline.xview)
        yscroll=ttk.Scrollbar(frame,orient="vertical",command=self.timeline.yview)
        xscroll.grid(row=1,column=0,sticky="ew"); yscroll.grid(row=0,column=1,sticky="ns")
        self.timeline.configure(xscrollcommand=xscroll.set,yscrollcommand=yscroll.set)
        frame.grid_columnconfigure(0,weight=1); frame.grid_rowconfigure(0,weight=1)
        self.timeline.bind("<Button-1>",self.select_timeline)
        ops=tk.Frame(main,bg=BG,pady=6); ops.pack(fill="x")
        for label,fn in (("Разрезать",self.split),("− 0.25 с",lambda:self.nudge(-.25)),("+ 0.25 с",lambda:self.nudge(.25)),("Удалить",self.delete)):
            self.button(ops,label,fn).pack(side="right",padx=2)
        tk.Label(side,text="СВОЙСТВА КЛИПА",bg=PANEL,fg=FG,font=("Segoe UI",10,"bold")).pack(anchor="w")
        self.fields={}
        for key,label in (("position","Позиция, сек"),("source_in","Начало, сек"),("source_out","Конец, сек"),("volume_db","Громкость, dB"),("fade_in","Fade in"),("fade_out","Fade out"),("title","Титр")):
            self.field(side,key,label)
        self.button(side,"Применить свойства",self.apply_clip,True).pack(fill="x",pady=(7,9))
        ttk.Separator(side).pack(fill="x",pady=6)
        tk.Label(side,text="ПАРАМЕТРЫ ЭКСПОРТА",bg=PANEL,fg=FG,font=("Segoe UI",10,"bold")).pack(anchor="w")
        self.options={}
        for key,label,default,values in (("resolution","Разрешение","1920x1080",("1280x720","1920x1080","2560x1440","3840x2160")),("fps","Кадров/с","30",("24","25","30","48","50","60")),("container","Файл","mp4",("mp4","mkv","mov")),("video_codec","Видео","h264",("h264","h265","av1")),("audio_codec","Аудио","aac",("aac","opus","pcm_s16le")),("preset","Скорость","medium",("ultrafast","superfast","veryfast","faster","fast","medium","slow")),("crf","Качество","20",("16","18","20","23","28","32"))):
            self.options[key]=tk.StringVar(value=default)
            tk.Label(side,text=label,bg=PANEL,fg=MUTED,font=("Segoe UI",8)).pack(anchor="w",pady=(4,1))
            ttk.Combobox(side,textvariable=self.options[key],values=values,state="readonly").pack(fill="x")
        self.button(side,"Применить профиль",self.apply_profile).pack(fill="x",pady=7)
        ttk.Separator(side).pack(fill="x",pady=6)
        tk.Label(side,text="ЭФФЕКТ",bg=PANEL,fg=FG,font=("Segoe UI",10,"bold")).pack(anchor="w")
        self.effect=tk.StringVar(value="brightness"); self.effect_value=tk.StringVar(value="0.1")
        ttk.Combobox(side,textvariable=self.effect,values=("brightness","contrast","saturation","blur","sharpen","grayscale","vignette"),state="readonly").pack(fill="x",pady=4)
        tk.Entry(side,textvariable=self.effect_value,bg=FIELD,fg=FG,insertbackground=YELLOW,relief="flat").pack(fill="x")
        self.button(side,"Добавить эффект",self.add_effect).pack(fill="x",pady=4)
        self.button(side,"Сбросить эффекты",self.clear_effects).pack(fill="x")
        footer=tk.Frame(self.root,bg="#080808",padx=12,pady=7); footer.pack(fill="x")
        self.status=tk.StringVar(value="Готово")
        tk.Label(footer,textvariable=self.status,bg="#080808",fg=MUTED,anchor="w").pack(side="left",fill="x",expand=True)
        self.progress=ttk.Progressbar(footer,length=150,maximum=100); self.progress.pack(side="right",padx=6)
        self.cancel_button=self.button(footer,"Отмена",self.cancel_export); self.cancel_button.pack(side="right"); self.cancel_button.configure(state="disabled")

    def field(self,parent,key,label):
        tk.Label(parent,text=label,bg=PANEL,fg=MUTED,font=("Segoe UI",8)).pack(anchor="w",pady=(5,1))
        self.fields[key]=tk.StringVar(); tk.Entry(parent,textvariable=self.fields[key],bg=FIELD,fg=FG,insertbackground=YELLOW,relief="flat").pack(fill="x")

    def chosen(self):
        if self.selected:
            tid,cid=self.selected
            for track in self.project["tracks"]:
                if track["id"]==tid:
                    for clip in track["clips"]:
                        if clip["id"]==cid:return track,clip

    def accept(self,project,note):
        project=validate_project(project); validate_with_reaper(project)
        self.project=project; self.dirty=True; self.root.title("DuckCut · "+project["name"]+" *"); self.refresh(); self.status.set(note)

    def refresh(self):
        duration=timeline_duration(self.project)
        self.duration.configure(text=f"{duration:.2f} сек")
        scale=72.0; left=122; top=30; row_height=42
        total=max(10.0,duration)
        width=max(820,int(left+total*scale+48))
        height=max(224,top+len(self.project["tracks"])*row_height+12)
        self.timeline.delete("all")
        self.timeline.configure(scrollregion=(0,0,width,height))
        self.timeline.create_rectangle(0,0,width,height,fill="#111111",outline="")
        self.timeline.create_rectangle(0,0,left-8,height,fill="#191919",outline="")
        self.timeline.create_text(14,15,text="ДОРОЖКИ",anchor="w",fill=MUTED,font=("Segoe UI",8,"bold"))
        tick_step=1 if total<=18 else (5 if total<=90 else 10)
        for second in range(0,int(total)+tick_step,tick_step):
            x=left+second*scale
            self.timeline.create_line(x,top-5,x,height,fill="#303030",dash=(2,4))
            self.timeline.create_text(x+3,15,text=f"{second}s",anchor="w",fill=MUTED,font=("Segoe UI",8))
        for index,track in enumerate(self.project["tracks"]):
            y=top+index*row_height
            lane="#1b1b1b" if index%2==0 else "#151515"
            self.timeline.create_rectangle(0,y-1,width,y+row_height-2,fill=lane,outline="")
            kind_label="VIDEO" if track["kind"]=="video" else "AUDIO"
            self.timeline.create_text(14,y+12,text=track["name"],anchor="w",fill=FG,font=("Segoe UI",9,"bold"))
            self.timeline.create_text(14,y+27,text=kind_label,anchor="w",fill=MUTED,font=("Segoe UI",7))
            for clip in track["clips"]:
                clip_duration=clip["source_out"]-clip["source_in"]
                x1=left+clip["position"]*scale
                x2=x1+max(24,clip_duration*scale)
                selected=self.selected==(track["id"],clip["id"])
                colour="#665900" if selected else ("#45402a" if track["kind"]=="video" else "#29443a")
                outline=YELLOW if selected else ("#9e8b36" if track["kind"]=="video" else "#527765")
                tags=("clip",f"clip:{track['id']}:{clip['id']}")
                self.timeline.create_rectangle(x1,y+4,x2,y+row_height-6,fill=colour,outline=outline,width=2 if selected else 1,tags=tags)
                label=Path(clip["path"]).name
                if clip["title"]: label += " · "+clip["title"]
                self.timeline.create_text(x1+6,y+row_height/2,text=label,anchor="w",fill=FG,font=("Segoe UI",8),width=max(30,x2-x1-12),tags=tags)
        found=self.chosen()
        if found:
            for key,value in found[1].items():
                if key in self.fields:self.fields[key].set(str(value))

    def select_timeline(self,event):
        x=self.timeline.canvasx(event.x); y=self.timeline.canvasy(event.y)
        for item in reversed(self.timeline.find_overlapping(x,y,x,y)):
            for tag in self.timeline.gettags(item):
                if tag.startswith("clip:"):
                    parts=tag.split(":",2)
                    if len(parts)==3:
                        self.selected=(parts[1],parts[2]); self.refresh(); return

    def add_track(self,kind):
        try:self.accept(add_track(self.project,kind),"Дорожка добавлена.")
        except (ProjectError,RprBridgeError) as e:messagebox.showerror("DuckCut",str(e))

    def import_media(self):
        if not self.ffprobe:messagebox.showerror("DuckCut","Установи FFprobe из комплекта FFmpeg."); return
        paths=filedialog.askopenfilenames(title="Добавить медиа",filetypes=[("Медиа","*.mp4 *.mkv *.mov *.avi *.webm *.mp3 *.wav *.m4a *.flac *.png *.jpg *.jpeg *.webp"),("Все файлы","*.*")])
        for path in paths:
            try:
                info=probe_media(path,self.ffprobe); kind="video" if info["has_video"] else "audio"
                track=next((t for t in self.project["tracks"] if t["kind"]==kind),None); candidate=self.project
                if track is None:candidate=add_track(candidate,kind); track=candidate["tracks"][-1]
                clips=[c for t in candidate["tracks"] for c in t["clips"]]; serial=len(clips)+1; cid=f"clip-{serial}"
                while any(c["id"]==cid for c in clips):serial+=1; cid=f"clip-{serial}"
                start=max((c["position"]+c["source_out"]-c["source_in"] for t in candidate["tracks"] if t["kind"]==kind for c in t["clips"]),default=0.0)
                image=Path(path).suffix.lower() in {".png",".jpg",".jpeg",".webp",".bmp"}; clip={"id":cid,"kind":"image" if image else kind,"path":info["path"],"position":start,"source_in":0,"source_out":info["duration"],"volume_db":0,"fade_in":0,"fade_out":0,"title":"","effects":[],"has_audio":info["has_audio"],"has_video":info["has_video"]}
                tracks=[{**t,"clips":t["clips"]+([clip] if t["id"]==track["id"] else [])} for t in candidate["tracks"]]
                self.accept({**candidate,"tracks":tracks},"Добавлено: "+Path(path).name); self.selected=(track["id"],cid); self.refresh()
            except (ProjectError,MediaEngineError,RprBridgeError) as e:messagebox.showerror("DuckCut · импорт",str(e))

    def update_clip(self,clip,track,note):
        tracks=[{**t,"clips":[clip if c["id"]==clip["id"] else c for c in t["clips"]]} if t["id"]==track["id"] else t for t in self.project["tracks"]]
        self.accept({**self.project,"tracks":tracks},note)

    def apply_clip(self):
        found=self.chosen()
        if not found:return
        track,clip=found; changed=dict(clip)
        try:
            for key in ("position","source_in","source_out","volume_db","fade_in","fade_out"):changed[key]=float(self.fields[key].get().replace(",","."))
            changed["title"]=self.fields["title"].get(); self.update_clip(changed,track,"Свойства применены.")
        except (ValueError,ProjectError,RprBridgeError) as e:messagebox.showerror("DuckCut",str(e))

    def split(self):
        found=self.chosen()
        if found:
            t,c=found
            try:self.accept(split_clip(self.project,t["id"],c["id"],c["position"]+(c["source_out"]-c["source_in"])/2),"Клип разрезан.")
            except (ProjectError,RprBridgeError) as e:messagebox.showerror("DuckCut",str(e))

    def nudge(self,delta):
        found=self.chosen()
        if found:
            t,c=found; clip=dict(c); clip["position"]=max(0,c["position"]+delta)
            try:self.update_clip(clip,t,"Клип перемещён.")
            except (ProjectError,RprBridgeError) as e:messagebox.showerror("DuckCut",str(e))

    def delete(self):
        found=self.chosen()
        if found:
            try:self.accept(remove_clip(self.project,found[0]["id"],found[1]["id"]),"Клип удалён."); self.selected=None; self.refresh()
            except (ProjectError,RprBridgeError) as e:messagebox.showerror("DuckCut",str(e))

    def add_effect(self):
        found=self.chosen()
        if found:
            t,c=found; clip=dict(c)
            try:clip["effects"]=c["effects"]+[{"kind":self.effect.get(),"value":float(self.effect_value.get().replace(",","."))}]; self.update_clip(clip,t,"Эффект добавлен.")
            except (ValueError,ProjectError,RprBridgeError) as e:messagebox.showerror("DuckCut",str(e))

    def clear_effects(self):
        found=self.chosen()
        if found:
            t,c=found; clip=dict(c); clip["effects"]=[]
            try:self.update_clip(clip,t,"Эффекты сброшены.")
            except (ProjectError,RprBridgeError) as e:messagebox.showerror("DuckCut",str(e))

    def apply_profile(self):
        try:
            w,h=(int(v) for v in self.options["resolution"].get().split("x")); p={"width":w,"height":h,"fps":int(self.options["fps"].get())}
            r={"container":self.options["container"].get(),"video_codec":self.options["video_codec"].get(),"audio_codec":self.options["audio_codec"].get(),"preset":self.options["preset"].get(),"crf":int(self.options["crf"].get())}
            self.accept({**self.project,"profile":p,"render":r},"Профиль применён.")
        except (ValueError,ProjectError,RprBridgeError) as e:messagebox.showerror("DuckCut",str(e))

    def preview_frame(self):
        found=self.chosen()
        if not found:return
        clip=found[1]
        if clip["kind"]=="audio":self.preview.configure(image="",text="Аудиоклип"); return
        if not self.ffmpeg:return
        out=Path(tempfile.gettempdir())/"duckcut-preview.png"
        try:
            r=subprocess.run([self.ffmpeg,"-hide_banner","-loglevel","error","-y","-ss",str(clip["source_in"]),"-i",clip["path"],"-frames:v","1","-vf","scale=720:405:force_original_aspect_ratio=decrease",str(out)],capture_output=True,text=True,timeout=30)
            if r.returncode:raise MediaEngineError(r.stderr[-800:])
            self.image=tk.PhotoImage(file=str(out)); self.preview.configure(image=self.image,text=""); self.preview_note.configure(text=Path(clip["path"]).name)
        except (OSError,subprocess.TimeoutExpired,MediaEngineError,tk.TclError) as e:self.status.set(str(e))

    def play_source(self):
        found=self.chosen()
        if not found:return
        c=found[1]; player=shutil.which("ffplay")
        if not player:self.status.set("FFplay необязателен; доступен просмотр кадра."); return
        try:subprocess.Popen([player,"-autoexit","-ss",str(c["source_in"]),"-t",str(c["source_out"]-c["source_in"]),c["path"]],stdin=subprocess.DEVNULL,stdout=subprocess.DEVNULL,stderr=subprocess.DEVNULL)
        except OSError as e:self.status.set(str(e))

    def new(self):
        if self.dirty and not messagebox.askyesno("DuckCut","Отбросить изменения?"):return
        self.project,self.path,self.selected,self.dirty=new_project(),None,None,False; self.refresh(); self.status.set("Новый проект.")

    def open(self):
        path=filedialog.askopenfilename(title="Открыть проект",filetypes=[("DuckCut / Reaper","*.rpr")])
        if not path:return
        try:
            p=load_project(path); validate_with_reaper(p); self.project,self.path,self.selected,self.dirty=p,Path(path),None,False
            self.sync_options(); self.refresh(); self.status.set("Открыт: "+Path(path).name)
        except (ProjectError,RprBridgeError) as e:messagebox.showerror("DuckCut",str(e))

    def sync_options(self):
        p,r=self.project["profile"],self.project["render"]
        values=("resolution",f"{p['width']}x{p['height']}"),("fps",p["fps"]),("container",r["container"]),("video_codec",r["video_codec"]),("audio_codec",r["audio_codec"]),("preset",r["preset"]),("crf",r["crf"])
        for key,value in values:self.options[key].set(str(value))

    def save(self):
        if self.rendering:return
        path=self.path or filedialog.asksaveasfilename(defaultextension=".rpr",initialfile="Новый проект.rpr",filetypes=[("DuckCut / Reaper","*.rpr")])
        if not path:return
        try:validate_with_reaper(self.project); save_project(path,self.project); self.path=Path(path); self.dirty=False; self.status.set("Сохранено: "+self.path.name)
        except (ProjectError,RprBridgeError) as e:messagebox.showerror("DuckCut",str(e))

    def export(self):
        if self.rendering:return
        try:
            if timeline_duration(self.project)<=0:raise ProjectError("Добавь клипы на таймлайн.")
            if not self.ffmpeg or not self.ffprobe:raise MediaEngineError("Нужны FFmpeg и FFprobe.")
            validate_with_reaper(self.project)
        except (ProjectError,MediaEngineError,RprBridgeError) as e:messagebox.showerror("DuckCut",str(e)); return
        ext=self.project["render"]["container"]; name=(self.path.stem if self.path else self.project["name"])+"."+ext
        output=filedialog.asksaveasfilename(title="Экспорт",defaultextension="."+ext,initialfile=name,filetypes=[(ext.upper(),"*."+ext)])
        if not output:return
        if Path(output).exists() and not messagebox.askyesno("DuckCut","Перезаписать файл?"):return
        self.rendering=True; self.cancel=threading.Event(); self.export_button_state("disabled"); self.cancel_button.configure(state="normal"); self.progress.configure(value=0)
        snapshot=validate_project(self.project)
        def worker():
            try:
                result=render_project(snapshot,output,ffmpeg=self.ffmpeg,ffprobe=self.ffprobe,progress=lambda ratio,note:self.events.put(("progress",(ratio,note))),cancel=self.cancel)
                self.events.put(("done",str(result)))
            except Exception as e:self.events.put(("error",str(e)))
        threading.Thread(target=worker,name="DuckCut-render",daemon=True).start(); self.status.set("Идёт экспорт…")

    def export_button_state(self,state):
        # Locate the top export control without keeping an extra global widget registry.
        for widget in self.root.winfo_children():
            if isinstance(widget,tk.Frame):
                for child in widget.winfo_children():
                    if isinstance(child,tk.Frame):
                        for button in child.winfo_children():
                            if isinstance(button,tk.Button) and button.cget("text")=="Экспорт":button.configure(state=state)

    def cancel_export(self):
        if self.cancel:self.cancel.set(); self.status.set("Останавливаю экспорт…")

    def poll(self):
        while True:
            try:kind,payload=self.events.get_nowait()
            except queue.Empty:break
            if kind=="progress":
                ratio,note=payload; self.progress.configure(value=ratio*100); self.status.set(note); continue
            self.rendering=False; self.export_button_state("normal"); self.cancel_button.configure(state="disabled")
            if kind=="done":self.progress.configure(value=100); self.status.set("Готово: "+payload); messagebox.showinfo("DuckCut","Видео экспортировано:\n"+payload,parent=self.root)
            else:self.status.set("Экспорт не завершён."); messagebox.showerror("DuckCut",payload,parent=self.root)
        if not self.closing:self.root.after(120,self.poll)

    def close(self):
        if self.rendering:
            if not messagebox.askyesno("DuckCut","Остановить экспорт и закрыть?"):return
            self.cancel_export(); self.closing=True; self.root.after(250,self.root.destroy); return
        if self.dirty and not messagebox.askyesno("DuckCut","Закрыть без сохранения?"):return
        self.closing=True; self.root.destroy()


def main():
    root=tk.Tk(); DuckCutApp(root)
    try:check_application_sources()
    except RprBridgeError as e:messagebox.showerror("DuckCut · Reaper",str(e),parent=root); root.destroy(); return 2
    root.mainloop(); return 0
