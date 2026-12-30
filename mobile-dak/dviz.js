/* DVIZ · city participation culture for DAK ANTHEM.
 * Local prototype: initiatives and responses stay on this device until a trusted
 * community transport and consent-based location provider are implemented.
 */
(() => {
  "use strict";
  const KEY = "dak.anthem.dviz.v1";
  const categories = [
    "AR PLAY","FLASH","PERFORM","STREET ART","MEET",
    "QUEST","DANCE","SPORTS","RACE","COLLECT","BUILD","MEDIA","COMMUNITY","FEST",
    "WALK","MUSIC","PHOTO","VOLUNTEER"
  ];
  const make=(tag,cls,value)=>{const n=document.createElement(tag);if(cls)n.className=cls;if(value!==undefined)n.textContent=String(value);return n};
  const button=(label,handler,primary)=>{const b=make("button",primary?"dviz-button dviz-primary":"dviz-button",label);b.type="button";b.addEventListener("click",handler);return b};
  const field=(label,type,value,required)=>{
    const wrap=make("label","dviz-field");wrap.append(make("span","",label));
    const control=document.createElement(type==="textarea"?"textarea":"input");
    if(type!=="textarea")control.type=type||"text";
    if(value!==undefined)control.value=value;if(required)control.required=true;
    wrap.append(control);return {wrap,control};
  };
  const panel=(title,copy)=>{const n=make("section","dviz-card");n.append(make("h3","",title));if(copy)n.append(make("p","dviz-muted",copy));return n};
  const empty=message=>make("p","dviz-empty",message);
  function load(){try{const v=JSON.parse(localStorage.getItem(KEY)||"null");return v&&Array.isArray(v.initiatives)?v:{initiatives:[]}}catch{return {initiatives:[]}}}
  const id=()=>"dv-"+Date.now().toString(36)+"-"+Math.random().toString(36).slice(2,7);
  const clean=v=>String(v||"").trim();
  function mount(root,options){
    const notify=options&&typeof options.toast==="function"?options.toast:()=>{};
    const state=load();let filter="ALL";let view="feed";
    const shell=make("div","dviz-shell");
    const head=make("div","dviz-header");
    head.append(make("span","dviz-kicker","DAK ANTHEM / URBAN PARTICIPATION"),make("h2","","DVIZ."));
    const sub=make("p","dviz-lead","No stage. No pressure. Just an idea, a place and people who want to join.");
    const nav=make("div","dviz-nav");
    const body=make("div","dviz-body");
    shell.append(head,sub,nav,body);root.replaceChildren(shell);
    function save(){try{localStorage.setItem(KEY,JSON.stringify(state));notify("DVIZ saved on this device")}catch{notify("Local storage is unavailable")}}
    function setView(next){view=next;render()}
    function makeNav(){
      nav.replaceChildren();
      [["feed","DISCOVER"],["create","START A DVIZ"],["echo","ECHO / UNDERSTANDING"]].forEach(([id,label])=>nav.append(button(label,()=>setView(id),view===id)));
    }
    function makeCategorySelect(){
      const wrap=make("label","dviz-field");wrap.append(make("span","","ACTIVITY"));
      const select=document.createElement("select");
      categories.forEach(c=>{const o=document.createElement("option");o.value=c;o.textContent=c;select.append(o)});
      wrap.append(select);return {wrap,select};
    }
    function renderCreate(){
      const c=panel("Start something small","An idea does not need a stage, an audience or a perfect plan.");
      const form=document.createElement("form");form.className="dviz-form";
      const title=field("What would you like to do?","text","",true);
      const category=makeCategorySelect();
      const place=field("Meeting point / public place","text","",true);
      const time=field("When","datetime-local","",false);
      const details=field("What should people know?","textarea","",true);
      details.control.rows=4;
      const join=make("label","dviz-field");join.append(make("span","","HOW CAN PEOPLE JOIN?"));
      const mode=document.createElement("select");
      [["any","Join, watch or help"],["join","Take part"],["watch","Watch only"],["help","Help organise"]].forEach(([v,t])=>{const o=document.createElement("option");o.value=v;o.textContent=t;mode.append(o)});
      join.append(mode);
      const echo=panel("DVIZ ECHO · preview of your intention","This is a structured preview from the fields above, not an AI interpretation.");
      const summary=make("p","dviz-echo-copy","Your idea will appear here as you write it.");
      const update=()=>{summary.textContent=(clean(title.control.value)||"Your idea")+" · "+category.select.value+" · "+(clean(place.control.value)||"place to be decided")+". "+(clean(details.control.value)||"Add context so people understand the invitation.")+" Participation: "+mode.options[mode.selectedIndex].textContent+"."};
      [title.control,place.control,details.control,category.select,mode].forEach(el=>el.addEventListener("input",update));
      echo.append(summary);
      const submit=button("PUBLISH LOCAL INITIATIVE",()=>{},true);submit.type="submit";
      form.append(title.wrap,category.wrap,place.wrap,time.wrap,details.wrap,join,echo,submit);
      form.addEventListener("submit",e=>{
        e.preventDefault();
        if(!clean(title.control.value)||!clean(place.control.value)||!clean(details.control.value))return notify("Add a title, place and context");
        const item={id:id(),title:clean(title.control.value),category:category.select.value,place:clean(place.control.value),time:time.control.value,details:clean(details.control.value),joinMode:mode.value,createdAt:new Date().toISOString(),supports:0,joined:false,echoConfirmed:false};
        state.initiatives.unshift(item);save();setView("feed");
      });
      c.append(form);body.append(c);
    }
    function renderFeed(){
      const top=panel("The city is a shared playground","Small invitations are welcome. Participation is always optional.");
      const chips=make("div","dviz-chips");
      ["ALL",...categories].forEach(name=>chips.append(button(name,()=>{filter=name;render()},filter===name)));
      top.append(chips);body.append(top);
      const items=state.initiatives.filter(x=>filter==="ALL"||x.category===filter);
      if(!items.length)body.append(empty(filter==="ALL"?"No local initiatives yet. Be the first to start one.":"No local initiatives in this category yet."));
      items.forEach(item=>{
        const c=panel(item.title,item.category+" · "+item.place+(item.time?" · "+new Date(item.time).toLocaleString():""));
        c.append(make("p","dviz-copy",item.details));
        const echo=make("div","dviz-echo");
        echo.append(make("strong","","ECHO / "+(item.echoConfirmed?"AUTHOR CONFIRMED":"AUTHOR REVIEW NEEDED")),make("p","",item.joinMode==="watch"?"Watching is welcome.":item.joinMode==="help"?"Help with organising is welcome.":item.joinMode==="join"?"The author is looking for participants.":"Join, watch or help — the author welcomes different levels of involvement."));
        c.append(echo);
        const meta=make("div","dviz-meta");
        meta.append(make("span","","SUPPORT "+item.supports),make("span","",item.joined?"YOU'RE IN":"LOCAL DEVICE RECORD"));
        const actions=make("div","dviz-actions");
        actions.append(button(item.supportedByMe?"SUPPORTED":"SUPPORT",()=>{item.supportedByMe=!item.supportedByMe;item.supports=Math.max(0,item.supports+(item.supportedByMe?1:-1));save();render()}));
        actions.append(button(item.joined?"LEAVE":"JOIN",()=>{item.joined=!item.joined;save();render()},true));
        actions.append(button("COPY INVITE",()=>{const text=item.title+" · "+item.category+" · "+item.place+(item.time?" · "+new Date(item.time).toLocaleString():"")+". "+item.details;if(navigator.clipboard&&navigator.clipboard.writeText)navigator.clipboard.writeText(text).then(()=>notify("Invite copied")).catch(()=>notify("Copy is unavailable"));else notify("Clipboard is unavailable")}));
        c.append(meta,actions);body.append(c);
      });
    }
    function renderEcho(){
      const c=panel("Being heard is not the same as being understood.","DVIZ ECHO makes the invitation explicit before people decide to join.");
      c.append(make("p","dviz-muted","Each initiative keeps the author's own wording, the participation mode and a clear place/time. The author controls the final meaning; no attendee's guess replaces it."));
      const list=state.initiatives.filter(x=>!x.echoConfirmed);
      if(!list.length)c.append(empty("No ideas waiting for confirmation."));
      list.forEach(item=>{
        const row=panel(item.title,item.category+" · "+item.place);
        row.append(make("p","dviz-echo-copy","You are inviting people to: "+item.details+" The requested participation is: "+item.joinMode+"."));
        row.append(button("I CONFIRM THIS MEANING",()=>{item.echoConfirmed=true;save();render()},true));
        c.append(row);
      });
      body.append(c);
    }
    function render(){
      makeNav();body.replaceChildren();
      if(view==="create")renderCreate();else if(view==="echo")renderEcho();else renderFeed();
    }
    render();
  }
  window.DAKDVIZ=Object.freeze({mount,categories:Object.freeze(categories.slice())});
})();