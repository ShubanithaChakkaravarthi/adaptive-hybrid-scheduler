import csv
import subprocess
import tkinter as tk
from tkinter import ttk, messagebox
from pathlib import Path

import matplotlib.pyplot as plt
from matplotlib.backends.backend_tkagg import FigureCanvasTkAgg

BASE = Path(__file__).resolve().parent.parent
RESULTS = BASE / "results"
INPUT = BASE / "input"
CONFIG = INPUT / "simulation_config.csv"
EXE = BASE / "scheduler.exe"
ALGORITHMS = ["EDF", "LLF", "AHELF"]

BG = "#070B14"
SIDE = "#0D1525"
PANEL = "#111E33"
PANEL2 = "#192B45"
CYAN = "#25D9E8"
BLUE = "#5795FF"
PURPLE = "#A78BFA"
GREEN = "#2DD4A7"
ORANGE = "#FFB454"
RED = "#FF647C"
WHITE = "#F3F7FF"
MUTED = "#8FA3BE"

plt.rcParams.update({
    "font.family": "DejaVu Sans", "font.size": 9,
    "text.color": WHITE, "axes.labelcolor": MUTED,
    "xtick.color": MUTED, "ytick.color": MUTED
})

class SchedulerApp:
    def __init__(self, root):
        self.root = root
        root.title("RT Scheduler | Simulation Control Centre")
        root.geometry("1500x930")
        root.minsize(1120, 740)
        root.configure(bg=BG)
        self.metrics, self.schedules = {}, {}
        self.tasks = []
        self.resources = []
        self.duration = tk.StringVar(value="30")
        self.algorithm = tk.StringVar(value="COMPARE ALL")
        self.page = "Simulator"
        self._styles()
        self._seed()
        self._layout()
        self.show("Simulator")
        self.load_results(silent=True)

    def _styles(self):
        st = ttk.Style()
        st.theme_use("clam")
        st.configure("TCombobox", fieldbackground=PANEL2, background=PANEL2,
                     foreground=WHITE, arrowcolor=CYAN)
        st.map("TCombobox", fieldbackground=[("readonly", PANEL2)],
               foreground=[("readonly", WHITE)])
        st.configure("Treeview", background=PANEL, fieldbackground=PANEL,
                     foreground=WHITE, rowheight=29, borderwidth=0)
        st.configure("Treeview.Heading", background=PANEL2, foreground=CYAN,
                     font=("Segoe UI", 9, "bold"), relief="flat")
        st.map("Treeview", background=[("selected", "#254765")])

    def _seed(self):
        self.tasks = [
            dict(id=1, execution=3, period=16, deadline=10, resource=1,
                 request=0, hold=3, priority=1, offset=0),
            dict(id=2, execution=1, period=16, deadline=3, resource=1,
                 request=0, hold=1, priority=5, offset=1),
            dict(id=3, execution=2, period=16, deadline=8, resource=2,
                 request=0, hold=1, priority=3, offset=6)
        ]
        self.resources = [
            dict(id=1, kind="MUTEX", capacity=1),
            dict(id=2, kind="SEMAPHORE", capacity=2)
        ]

    def label(self, parent, text, size=10, color=WHITE, bold=False):
        return tk.Label(parent, text=text, bg=parent.cget("bg"), fg=color,
                        font=("Segoe UI", size, "bold" if bold else "normal"))

    def btn(self, parent, text, command, color=PANEL2):
        return tk.Button(parent, text=text, command=command, bg=color, fg=WHITE,
            activebackground=CYAN, activeforeground=BG, relief="flat",
            bd=0, cursor="hand2", font=("Segoe UI", 9, "bold"),
            padx=13, pady=9)

    def panel(self, parent):
        return tk.Frame(parent, bg=PANEL, padx=15, pady=13,
                        highlightthickness=1, highlightbackground="#203653")

    def _layout(self):
        self.sidebar = tk.Frame(self.root, bg=SIDE, width=225)
        self.sidebar.pack(side="left", fill="y")
        self.sidebar.pack_propagate(False)
        self.label(self.sidebar, "◈  RT / ENGINE", 17, CYAN, True).pack(
            anchor="w", padx=20, pady=(27, 3))
        self.label(self.sidebar, "REAL-TIME SCHEDULING LAB", 8, MUTED, True).pack(
            anchor="w", padx=21, pady=(0, 22))
        tk.Frame(self.sidebar, bg="#263B58", height=1).pack(fill="x", padx=16, pady=8)
        self.nav = {}
        for name, glyph in [("Simulator","◈"),("Overview","▦"),
                            ("Scheduling","◷"),("Analytics","▥"),
                            ("Event Monitor","≡")]:
            b = tk.Button(self.sidebar, text=f"  {glyph}   {name}",
                command=lambda n=name: self.show(n), anchor="w",
                bg=SIDE, fg=MUTED, activebackground=PANEL2,
                activeforeground=CYAN, relief="flat", bd=0,
                font=("Segoe UI",10), padx=13, pady=14, cursor="hand2")
            b.pack(fill="x", padx=10, pady=2)
            self.nav[name] = b
        tk.Frame(self.sidebar, bg="#263B58", height=1).pack(fill="x", padx=16, pady=18)
        self.label(self.sidebar, "ENGINE", 8, MUTED, True).pack(anchor="w", padx=21)
        self.label(self.sidebar, "EDF  /  LLF  /  AHELF", 9, CYAN, True).pack(
            anchor="w", padx=21, pady=7)
        self.label(self.sidebar, "Mutex • Semaphore\nPriority Inheritance",
                   9, MUTED).pack(anchor="w", padx=21)

        self.main = tk.Frame(self.root, bg=BG)
        self.main.pack(side="right", fill="both", expand=True)
        header = tk.Frame(self.main, bg=BG, height=76)
        header.pack(fill="x"); header.pack_propagate(False)
        self.title = self.label(header, "SIMULATOR", 19, WHITE, True)
        self.title.pack(side="left", padx=25, pady=20)
        self.status = self.label(header, "● READY", 9, GREEN, True)
        self.status.pack(side="right", padx=25)
        self.btn(header, "↻ Refresh", self.refresh, BLUE).pack(side="right", pady=16)
        self.body = tk.Frame(self.main, bg=BG)
        self.body.pack(fill="both", expand=True, padx=22, pady=(0,18))

    def show(self, page):
        self.page = page
        self.title.configure(text=page.upper())
        for n,b in self.nav.items():
            b.configure(bg=PANEL2 if n == page else SIDE,
                        fg=CYAN if n == page else MUTED)
        for w in self.body.winfo_children(): w.destroy()
        {"Simulator":self.simulator_page, "Overview":self.overview_page,
         "Scheduling":self.scheduling_page, "Analytics":self.analytics_page,
         "Event Monitor":self.events_page}[page]()

    def simulator_page(self):
        top = tk.Frame(self.body, bg=BG); top.pack(fill="x", pady=(2,10))
        self.label(top, "Configure workload and launch a new simulation",
                   14, WHITE, True).pack(side="left")
        self.btn(top, "＋ Add Task", self.add_task, CYAN).pack(side="right", padx=4)
        self.btn(top, "＋ Add Resource", self.add_resource, PURPLE).pack(side="right", padx=4)

        cfg = self.panel(self.body); cfg.pack(fill="x", pady=6)
        self.label(cfg, "SIMULATION SETTINGS", 9, CYAN, True).grid(
            row=0,column=0,sticky="w",pady=(0,8))
        self.label(cfg,"Duration (time units)",9,MUTED).grid(row=1,column=0,sticky="w")
        tk.Entry(cfg,textvariable=self.duration,width=10,bg=PANEL2,fg=WHITE,
                 insertbackground=WHITE,relief="flat").grid(row=2,column=0,sticky="w",pady=5)
        self.label(cfg,"Run mode",9,MUTED).grid(row=1,column=1,sticky="w",padx=24)
        ttk.Combobox(cfg,textvariable=self.algorithm,values=["COMPARE ALL"]+ALGORITHMS,
                     state="readonly",width=18).grid(row=2,column=1,sticky="w",padx=24)
        self.btn(cfg,"▶  RUN SIMULATION",self.run_simulation,GREEN).grid(
            row=2,column=2,sticky="e",padx=20)
        cfg.grid_columnconfigure(2,weight=1)

        self.label(self.body,"PERIODIC TASK DEFINITIONS",10,CYAN,True).pack(
            anchor="w",pady=(13,5))
        taskbox=self.panel(self.body); taskbox.pack(fill="both",expand=True,pady=4)
        cols=("id","execution","period","deadline","resource","request","hold","priority","offset")
        self.task_tree=ttk.Treeview(taskbox,columns=cols,show="headings",height=7)
        heads={"id":"Task ID","execution":"Execution","period":"Period","deadline":"Rel. Deadline",
               "resource":"Resource ID (-1=None)","request":"Request At","hold":"Hold Time",
               "priority":"Priority","offset":"Release Offset"}
        for c in cols:
            self.task_tree.heading(c,text=heads[c]); self.task_tree.column(c,width=105,anchor="center")
        self.task_tree.pack(fill="both",expand=True)
        row=tk.Frame(taskbox,bg=PANEL); row.pack(fill="x",pady=(8,0))
        self.btn(row,"Edit selected",self.edit_task).pack(side="left",padx=3)
        self.btn(row,"Remove selected",self.remove_task,RED).pack(side="left",padx=3)
        self.refresh_task_tree()

        self.label(self.body,"RESOURCE POOL",10,PURPLE,True).pack(anchor="w",pady=(12,5))
        rb=self.panel(self.body); rb.pack(fill="x")
        self.resource_tree=ttk.Treeview(rb,columns=("id","kind","capacity"),show="headings",height=3)
        for c,h,w in [("id","Resource ID",150),("kind","Type",200),("capacity","Capacity",180)]:
            self.resource_tree.heading(c,text=h); self.resource_tree.column(c,width=w,anchor="center")
        self.resource_tree.pack(fill="x")
        self.btn(rb,"Edit selected resource",self.edit_resource).pack(anchor="e",pady=(6,0))
        self.refresh_resource_tree()

    def refresh_task_tree(self):
        if not hasattr(self,"task_tree") or not self.task_tree.winfo_exists(): return
        for x in self.task_tree.get_children(): self.task_tree.delete(x)
        for t in self.tasks:
            self.task_tree.insert("","end",values=tuple(t[k] for k in
                ("id","execution","period","deadline","resource","request","hold","priority","offset")))

    def refresh_resource_tree(self):
        if not hasattr(self,"resource_tree") or not self.resource_tree.winfo_exists(): return
        for x in self.resource_tree.get_children(): self.resource_tree.delete(x)
        for r in self.resources:
            self.resource_tree.insert("","end",values=(r["id"],r["kind"],r["capacity"]))

    def edit_dialog(self, title, fields, initial, callback):
        win=tk.Toplevel(self.root); win.title(title); win.configure(bg=BG)
        win.transient(self.root); win.grab_set()
        entries={}
        for i,(key,label,default) in enumerate(fields):
            self.label(win,label,9,MUTED).grid(row=i,column=0,sticky="w",padx=14,pady=7)
            e=tk.Entry(win,width=22,bg=PANEL2,fg=WHITE,insertbackground=WHITE,relief="flat")
            e.grid(row=i,column=1,padx=14,pady=7)
            e.insert(0,str(initial.get(key,default))); entries[key]=e
        def save():
            try:
                data={k:e.get().strip() for k,e in entries.items()}
                callback(data); win.destroy()
            except Exception as ex: messagebox.showerror("Invalid input",str(ex),parent=win)
        self.btn(win,"SAVE",save,GREEN).grid(row=len(fields),column=0,columnspan=2,pady=14)

    def add_task(self):
        fields=[("id","Task ID",1),("execution","Execution time",2),("period","Period",10),
                ("deadline","Relative deadline",8),("resource","Resource ID (-1 = none)",-1),
                ("request","Resource request time",0),("hold","Resource hold time",0),
                ("priority","Priority (higher = stronger)",1),("offset","Release offset",0)]
        self.edit_dialog("Add periodic task",fields,{},lambda d:self._save_task(d,None))

    def edit_task(self):
        sel=self.task_tree.selection()
        if not sel: return messagebox.showinfo("Select task","Choose a task row first.")
        idx=self.task_tree.index(sel[0]); self.edit_dialog("Edit task",
            [(k,k.replace("_"," ").title(),self.tasks[idx][k]) for k in
             ("id","execution","period","deadline","resource","request","hold","priority","offset")],
            self.tasks[idx],lambda d:self._save_task(d,idx))

    def _save_task(self,d,idx):
        t={k:int(v) for k,v in d.items()}
        if t["id"]<1 or t["execution"]<1 or t["period"]<1 or t["deadline"]<1 or t["offset"]<0:
            raise ValueError("IDs, execution, period and deadline must be positive; offset cannot be negative.")
        if t["request"]<0 or t["hold"]<0 or t["priority"]<0: raise ValueError("Request, hold and priority cannot be negative.")
        if t["resource"]>=0 and t["resource"] not in [r["id"] for r in self.resources]:
            raise ValueError("Selected resource ID does not exist. Add the resource first.")
        if idx is None:
            if any(x["id"]==t["id"] for x in self.tasks): raise ValueError("Task ID must be unique.")
            self.tasks.append(t)
        else:
            if any(i!=idx and x["id"]==t["id"] for i,x in enumerate(self.tasks)): raise ValueError("Task ID must be unique.")
            self.tasks[idx]=t
        self.refresh_task_tree()

    def remove_task(self):
        sel=self.task_tree.selection()
        if sel:
            del self.tasks[self.task_tree.index(sel[0])]
            self.refresh_task_tree()

    def add_resource(self):
        fields=[("id","Resource ID",3),("kind","Type: MUTEX or SEMAPHORE","MUTEX"),
                ("capacity","Capacity (mutex is always 1)",1)]
        self.edit_dialog("Add resource",fields,{},lambda d:self._save_resource(d,None))

    def edit_resource(self):
        sel=self.resource_tree.selection()
        if not sel: return messagebox.showinfo("Select resource","Choose a resource row first.")
        idx=self.resource_tree.index(sel[0])
        fields=[("id","Resource ID",self.resources[idx]["id"]),
                ("kind","Type: MUTEX or SEMAPHORE",self.resources[idx]["kind"]),
                ("capacity","Capacity",self.resources[idx]["capacity"])]
        self.edit_dialog("Edit resource",fields,self.resources[idx],
                         lambda d:self._save_resource(d,idx))

    def _save_resource(self,d,idx):
        rid=int(d["id"]); kind=d["kind"].strip().upper(); cap=int(d["capacity"])
        if rid<0 or kind not in ("MUTEX","SEMAPHORE") or cap<1: raise ValueError("Use a non-negative ID, MUTEX/SEMAPHORE and positive capacity.")
        if kind=="MUTEX": cap=1
        if any(i!=idx and r["id"]==rid for i,r in enumerate(self.resources)): raise ValueError("Resource ID must be unique.")
        item={"id":rid,"kind":kind,"capacity":cap}
        if idx is None: self.resources.append(item)
        else: self.resources[idx]=item
        self.refresh_resource_tree()

    def write_config(self):
        INPUT.mkdir(exist_ok=True)
        duration=int(self.duration.get())
        if duration<1 or duration>10000: raise ValueError("Duration must be between 1 and 10000.")
        if not self.tasks: raise ValueError("Add at least one periodic task.")
        if not self.resources: raise ValueError("Add at least one resource (you can add a semaphore or mutex).")
        ids={r["id"] for r in self.resources}
        for t in self.tasks:
            if t["resource"]>=0 and t["resource"] not in ids: raise ValueError(f"Task {t['id']} refers to missing resource {t['resource']}.")
            if t["hold"]>0 and t["resource"]<0: raise ValueError(f"Task {t['id']} has a hold time but no resource.")
        with CONFIG.open("w",newline="") as f:
            f.write(f"SIMULATION,{duration}\nTASKS\n")
            for t in self.tasks:
                f.write(",".join(str(t[k]) for k in
                    ("id","execution","period","deadline","resource","request","hold","priority","offset"))+"\n")
            f.write("RESOURCES\n")
            for r in self.resources:
                f.write(f'{r["id"]},{0 if r["kind"]=="MUTEX" else 1},{r["capacity"]}\n')
        return duration

    def run_simulation(self):
        try:
            self.write_config()
            # Compile every run so the executable always matches the source.
            command=["gcc","src/main.c","src/scheduler.c","src/simulation.c",
                     "src/resource_manager.c","-Iinclude","-o","scheduler.exe"]
            build=subprocess.run(command,cwd=BASE,capture_output=True,text=True)
            if build.returncode:
                raise RuntimeError("C compilation failed:\n"+build.stderr)
            run=subprocess.run([str(EXE)],cwd=BASE,capture_output=True,text=True)
            if run.returncode:
                raise RuntimeError(run.stdout+"\n"+run.stderr)
            self.load_results()
            self.status.configure(text="● SIMULATION COMPLETE",fg=GREEN)
            self.show("Overview")
        except Exception as e:
            self.status.configure(text="● SIMULATION ERROR",fg=RED)
            messagebox.showerror("Simulation failed",str(e))

    def load_results(self,silent=False):
        mf=RESULTS/"metrics.csv"
        if not mf.exists():
            if not silent: raise FileNotFoundError("Run a simulation first.")
            return
        with mf.open(newline="") as f: rows=list(csv.DictReader(f))
        self.metrics={r["Algorithm"]:r for r in rows}
        self.schedules={}
        for a in ALGORITHMS:
            fp=RESULTS/f"schedule_{a}.csv"
            if not fp.exists(): raise FileNotFoundError(fp.name+" missing.")
            with fp.open(newline="") as f: self.schedules[a]=list(csv.DictReader(f))
        missing=[a for a in ALGORITHMS if a not in self.metrics]
        if missing: raise ValueError("Missing results: "+", ".join(missing))

    def metric(self,a,k):
        return self.metrics.get(a,{}).get(k,"0")

    def refresh(self):
        try:
            self.load_results()
            self.show(self.page)
            self.status.configure(text="● DATA REFRESHED",fg=GREEN)
        except Exception as e: messagebox.showerror("Refresh",str(e))

    def overview_page(self):
        if not self.metrics: return self._empty()
        bar=tk.Frame(self.body,bg=BG); bar.pack(fill="x",pady=7)
        self.label(bar,"Algorithm performance snapshot",14,WHITE,True).pack(side="left")
        self.alg=tk.StringVar(value="EDF")
        ttk.Combobox(bar,textvariable=self.alg,values=ALGORITHMS,state="readonly",width=14).pack(side="right")
        cards=tk.Frame(self.body,bg=BG); cards.pack(fill="x",pady=8)
        names=[("Completed Jobs","Completed Jobs",CYAN),("Unfinished Jobs","Unfinished Jobs",ORANGE),
               ("CPU Utilization","CPU Utilization",BLUE),("Deadline Misses","Deadline Misses",RED),
               ("Context Switches","Context Switches",GREEN),("Blocked Time","Blocked Time",PURPLE)]
        self.kpis={}
        for i,(title,key,col) in enumerate(names):
            c=self.panel(cards); c.grid(row=i//3,column=i%3,sticky="nsew",padx=6,pady=6)
            self.label(c,title.upper(),8,MUTED,True).pack(anchor="w")
            v=self.label(c,self.metric("EDF",key)+("%" if key=="CPU Utilization" else ""),23,col,True)
            v.pack(anchor="w",pady=9); self.kpis[key]=v
        for i in range(3): cards.grid_columnconfigure(i,weight=1)
        self.alg.trace_add("write",lambda *_:self.update_kpis())
        lower=tk.Frame(self.body,bg=BG); lower.pack(fill="both",expand=True,pady=8)
        info=self.panel(lower); info.pack(side="left",fill="both",expand=True,padx=5)
        self.label(info,"SCHEDULER MODES",10,CYAN,True).pack(anchor="w")
        for name,desc in [("EDF","Earliest Deadline First"),("LLF","Least Laxity First"),("AHELF","Adaptive Hybrid EDF–LLF")]:
            self.label(info,name,12,WHITE,True).pack(anchor="w",pady=(13,1))
            self.label(info,desc,9,MUTED).pack(anchor="w")
        adaptive=self.panel(lower); adaptive.pack(side="left",fill="both",expand=True,padx=5)
        self.label(adaptive,"AHELF ADAPTIVE ACTIVITY",10,PURPLE,True).pack(anchor="w")
        self.label(adaptive,f'{self.metric("AHELF","Mode Switches")} mode switches recorded',20,PURPLE,True).pack(anchor="w",pady=16)
        self.update_kpis()

    def update_kpis(self):
        if not hasattr(self,"kpis"): return
        a=self.alg.get()
        for key,w in self.kpis.items():
            w.configure(text=self.metric(a,key)+("%" if key=="CPU Utilization" else ""))

    def _empty(self):
        self.label(self.body,"No simulation results yet. Open Simulator and press RUN SIMULATION.",
                   13,MUTED,True).pack(pady=80)

    def scheduling_page(self):
        if not self.schedules: return self._empty()
        top=tk.Frame(self.body,bg=BG); top.pack(fill="x")
        self.label(top,"Execution timeline / Gantt view",14,WHITE,True).pack(side="left")
        self.gantt_alg=tk.StringVar(value="EDF")
        ttk.Combobox(top,textvariable=self.gantt_alg,values=ALGORITHMS,state="readonly",width=14).pack(side="right")
        self.gantt_alg.trace_add("write",lambda *_:self.draw_gantt())
        fig,ax=plt.subplots(figsize=(11,6),facecolor=PANEL); ax.set_facecolor(PANEL)
        self.gantt_ax=ax; self.gantt_fig=fig
        cv=FigureCanvasTkAgg(fig,master=self.body); cv.get_tk_widget().pack(fill="both",expand=True,pady=10)
        self.gantt_canvas=cv; self.draw_gantt()

    def draw_gantt(self):
        if not hasattr(self,"gantt_ax") or not self.gantt_ax: return
        a=self.gantt_alg.get(); rows=self.schedules.get(a,[])
        runs=[r for r in rows if r.get("event","").upper()=="EXECUTING"]
        ids=sorted({r["task_id"] for r in runs},key=lambda x:int(x))
        ax=self.gantt_ax; ax.clear(); ax.set_facecolor(PANEL)
        colors=[CYAN,BLUE,PURPLE,GREEN,ORANGE,RED]
        pos={tid:i for i,tid in enumerate(ids)}
        for r in runs:
            t=int(r["time"]); y=pos[r["task_id"]]
            ax.barh(y,1,left=t,height=.58,color=colors[y%len(colors)],
                    edgecolor=BG,linewidth=1.0)
            if len(runs)<65: ax.text(t+.5,y,f"T{r['task_id']}",ha="center",va="center",color=BG,fontsize=7,fontweight="bold")
        ax.set_yticks(list(pos.values())); ax.set_yticklabels([f"Task {i}" for i in ids])
        ax.set_xlabel("Simulation time (units)"); ax.set_title(f"{a} — EXECUTION TRACE",color=CYAN,pad=14)
        ax.grid(axis="x",alpha=.16); ax.set_xlim(0,max([int(r["time"]) for r in runs],default=15)+2)
        for sp in ax.spines.values(): sp.set_color(PANEL2)
        self.gantt_fig.tight_layout(); self.gantt_canvas.draw_idle()

    def analytics_page(self):
        if not self.metrics: return self._empty()
        self.label(self.body,"Cross-algorithm performance comparison",14,WHITE,True).pack(anchor="w",pady=5)
        panel=self.panel(self.body); panel.pack(fill="both",expand=True,pady=8)
        fig,axes=plt.subplots(2,2,figsize=(11,7),facecolor=PANEL)
        self.analytics_fig=fig; self.analytics_axes=axes
        cv=FigureCanvasTkAgg(fig,master=panel); cv.get_tk_widget().pack(fill="both",expand=True)
        self.analytics_canvas=cv
        for ax,(title,key,suffix) in zip(axes.flat,[
            ("CPU Utilization","CPU Utilization","%"),
            ("Average Response Time","Average Response Time",""),
            ("Average Waiting Time","Average Waiting Time",""),
            ("Deadline Misses","Deadline Misses","")]):
            vals=[float(self.metric(a,key) or 0) for a in ALGORITHMS]
            bars=ax.bar(ALGORITHMS,vals,color=[BLUE,GREEN,PURPLE],width=.55)
            ax.set_facecolor(PANEL); ax.set_title(title,color=WHITE)
            ax.bar_label(bars,labels=[f"{v:.2f}{suffix}" for v in vals],color=WHITE,padding=3)
            ax.grid(axis="y",alpha=.15)
            for sp in ax.spines.values(): sp.set_color(PANEL2)
        fig.tight_layout(pad=2); cv.draw()

    def events_page(self):
        if not self.schedules: return self._empty()
        top=tk.Frame(self.body,bg=BG); top.pack(fill="x")
        self.label(top,"Execution, blocking and resource events",14,WHITE,True).pack(side="left")
        self.event_alg=tk.StringVar(value="EDF")
        ttk.Combobox(top,textvariable=self.event_alg,values=ALGORITHMS,state="readonly",width=14).pack(side="right")
        self.event_alg.trace_add("write",lambda *_:self.draw_events())
        frame=self.panel(self.body); frame.pack(fill="both",expand=True,pady=10)
        cols=("time","event","task_id","job_id","resource_id","priority")
        self.event_table=ttk.Treeview(frame,columns=cols,show="headings")
        for c in cols:
            self.event_table.heading(c,text=c.replace("_"," ").upper())
            self.event_table.column(c,width=130,anchor="center")
        sc=ttk.Scrollbar(frame,orient="vertical",command=self.event_table.yview)
        self.event_table.configure(yscrollcommand=sc.set)
        self.event_table.pack(side="left",fill="both",expand=True); sc.pack(side="right",fill="y")
        self.draw_events()

    def draw_events(self):
        if not hasattr(self,"event_table") or not self.event_table.winfo_exists(): return
        for i in self.event_table.get_children(): self.event_table.delete(i)
        rows=self.schedules.get(self.event_alg.get(),[])
        for r in rows:
            self.event_table.insert("","end",values=tuple(r.get(k,"") for k in
                ("time","event","task_id","job_id","resource_id","priority")))

if __name__=="__main__":
    root=tk.Tk()
    app=SchedulerApp(root)
    root.mainloop()
