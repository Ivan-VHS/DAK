/* DAK ANTHEM · ARRIVAL SUITE
 * Local-first hospitality operations. No document images, biometrics, payments,
 * legal reporting, remote locks, or cloud sync are claimed without providers.
 */
(() => {
  "use strict";
  const STORE_KEY = "dak.anthem.arrival-suite.v1";
  const modules = [
    ["staydesk","STAYDESK","Objects & rooms","Properties, rooms and host instructions."],
    ["bookingflow","BOOKINGFLOW","Reservations","Arrival dates, departure dates and guest counts."],
    ["guestpass","GUESTPASS","Guest registration","A structured, minimal guest arrival form."],
    ["idreview","IDREVIEW","Host verification","A human review checklist; no ID numbers or scans stored."],
    ["houserules","HOUSERULES","House rules","Arrival instructions and guest acknowledgements."],
    ["feedesk","FEEDESK","Fees & deposits","Transparent estimates; payment processing is not connected."],
    ["keydesk","KEYDESK","Access handoff","Track key handoff; smart-lock provider is not connected."],
    ["guestinbox","GUESTINBOX","Guest messages","Private local notes and draft replies."],
    ["localguide","LOCALGUIDE","Guest guide","Useful places and DVIZ city experiences."],
    ["checkout","CHECKOUT","Check-out","Close stays and prepare turnover."],
    ["turnover","TURNOVER","Housekeeping","Room-ready tasks and completion tracking."],
    ["channelbridge","CHANNELBRIDGE","Integrations","PMS and booking-channel connection status."],
    ["insights","INSIGHTS","Operations insights","Counts calculated from records on this device."]
  ];
  const freshState = () => ({ properties: [], bookings: [], tasks: [], notes: [], rules: "", feePerGuestNight: 0 });
  function loadState() {
    try {
      const parsed = JSON.parse(localStorage.getItem(STORE_KEY) || "null");
      if (!parsed || typeof parsed !== "object") return freshState();
      return { ...freshState(), ...parsed,
        properties: Array.isArray(parsed.properties) ? parsed.properties : [],
        bookings: Array.isArray(parsed.bookings) ? parsed.bookings : [],
        tasks: Array.isArray(parsed.tasks) ? parsed.tasks : [],
        notes: Array.isArray(parsed.notes) ? parsed.notes : [] };
    } catch { return freshState(); }
  }
  const make = (tag, cls, value) => { const node = document.createElement(tag); if (cls) node.className = cls; if (value !== undefined) node.textContent = String(value); return node; };
  const makeButton = (label, handler, cls) => { const b = make("button", cls || "arrival-button", label); b.type = "button"; b.addEventListener("click", handler); return b; };
  const makeField = (label, type, value, required) => {
    const wrap = make("label", "arrival-field");
    wrap.append(make("span", "", label));
    const control = document.createElement(type === "textarea" ? "textarea" : "input");
    if (type !== "textarea") control.type = type || "text";
    if (value !== undefined) control.value = value;
    if (required) control.required = true;
    control.autocomplete = "off";
    wrap.append(control);
    return { wrap, control };
  };
  const card = (title, subtitle) => {
    const node = make("section", "arrival-card");
    node.append(make("h3", "", title));
    if (subtitle) node.append(make("p", "arrival-muted", subtitle));
    return node;
  };
  const empty = (message) => make("p", "arrival-empty", message);
  const formatDate = value => value ? new Date(value + "T12:00:00").toLocaleDateString() : "Not set";
  const safeText = value => String(value || "").trim();
  const uid = () => "st-" + Date.now().toString(36) + "-" + Math.random().toString(36).slice(2,7);

  function mount(root, options) {
    const notify = options && typeof options.toast === "function" ? options.toast : () => {};
    const state = loadState();
    let active = options && modules.some(module => module[0] === options.initialModule) ? options.initialModule : "home";
    const save = () => {
      try { localStorage.setItem(STORE_KEY, JSON.stringify(state)); notify("Saved on this device"); }
      catch { notify("Local storage is unavailable"); }
    };
    const stat = (label, value) => {
      const item = make("div", "arrival-stat");
      item.append(make("strong", "", value), make("span", "", label));
      return item;
    };
    const shell = make("div", "arrival-shell");
    const header = make("div", "arrival-header");
    const brand = make("div", "arrival-brand");
    brand.append(make("span", "arrival-kicker", "DAK ANTHEM / GUEST OPERATIONS"), make("h2", "", "ARRIVAL"));
    const localFlag = make("span", "arrival-local", "LOCAL");
    header.append(brand, localFlag);
    const intro = make("p", "arrival-lead", "The arrival desk for small hotels, rentals and welcoming people well.");
    const nav = make("div", "arrival-module-grid");
    const body = make("div", "arrival-body");
    shell.append(header, intro, nav, body);
    root.replaceChildren(shell);

    function addModuleButtons() {
      nav.replaceChildren();
      modules.forEach(([id, name, label]) => {
        const b = makeButton(name, () => { active = id; render(); }, "arrival-module" + (active === id ? " is-active" : ""));
        b.append(make("small", "", label));
        nav.append(b);
      });
    }
    function addPropertyForm(parent) {
      const c = card("Add a property", "Keep only the information needed to manage a stay.");
      const name = makeField("Property name","text","",true);
      const city = makeField("City / area","text","",true);
      const address = makeField("Address or meeting point","text","",false);
      const units = makeField("Rooms / units","number","1",true);
      units.control.min = "1"; units.control.max = "500"; units.control.step = "1";
      const form = document.createElement("form"); form.className = "arrival-form";
      [name,city,address,units].forEach(f => form.append(f.wrap));
      form.append(makeButton("SAVE PROPERTY", () => {}, "arrival-button arrival-primary"));
      form.addEventListener("submit", e => {
        e.preventDefault();
        if (!name.control.value.trim() || !city.control.value.trim()) return;
        state.properties.push({id:uid(),name:safeText(name.control.value),city:safeText(city.control.value),address:safeText(address.control.value),units:Math.max(1,Math.min(500,Number(units.control.value)||1)),createdAt:new Date().toISOString()});
        save(); render();
      });
      form.querySelector("button").type = "submit";
      c.append(form); parent.append(c);
    }
    function propertyOptions(select) {
      state.properties.forEach(p => { const o = document.createElement("option"); o.value=p.id; o.textContent=p.name+" · "+p.city; select.append(o); });
    }
    function addBookingForm(parent) {
      const c = card("Create a reservation", "No channel sync is active. Enter a reservation manually.");
      if (!state.properties.length) { c.append(empty("Create a property in STAYDESK before adding reservations.")); parent.append(c); return; }
      const form=document.createElement("form"); form.className="arrival-form";
      const guest=makeField("Guest name","text","",true), email=makeField("Guest email (optional)","email","",false);
      const arrival=makeField("Arrival","date","",true), departure=makeField("Departure","date","",true), count=makeField("Guests","number","1",true);
      count.control.min="1";count.control.max="40";
      const propWrap=make("label","arrival-field");propWrap.append(make("span","","Property"));
      const prop=document.createElement("select");prop.required=true;propertyOptions(prop);propWrap.append(prop);
      [guest,email].forEach(f=>form.append(f.wrap));form.append(propWrap);
      [arrival,departure,count].forEach(f=>form.append(f.wrap));
      const submit=makeButton("CREATE RESERVATION",()=>{},"arrival-button arrival-primary");submit.type="submit";form.append(submit);
      form.addEventListener("submit",e=>{
        e.preventDefault();
        if(!guest.control.value.trim()||!arrival.control.value||!departure.control.value||departure.control.value<=arrival.control.value)return notify("Check the guest name and dates");
        state.bookings.push({id:uid(),code:"DV-"+Math.random().toString(36).slice(2,7).toUpperCase(),propertyId:prop.value,guest:safeText(guest.control.value),email:safeText(email.control.value),arrival:arrival.control.value,departure:departure.control.value,guests:Math.max(1,Math.min(40,Number(count.control.value)||1)),status:"reserved",registered:false,idReviewed:false,rulesAccepted:false,keyHandedOff:false,createdAt:new Date().toISOString()});
        save();render();
      });
      c.append(form);parent.append(c);
    }
    function bookingCard(parent,b,actions) {
      const p=state.properties.find(x=>x.id===b.propertyId);
      const c=card(b.guest+" · "+b.code,(p?p.name:"Unknown property")+" · "+formatDate(b.arrival)+" → "+formatDate(b.departure)+" · "+b.guests+" guests");
      const badges=make("div","arrival-badges");
      badges.append(make("span","arrival-badge",b.status.toUpperCase()));
      if(b.registered)badges.append(make("span","arrival-badge is-good","REGISTERED"));
      if(b.idReviewed)badges.append(make("span","arrival-badge is-good","HOST REVIEWED"));
      if(b.rulesAccepted)badges.append(make("span","arrival-badge is-good","RULES ACCEPTED"));
      c.append(badges);
      if(actions) actions(c,b);
      parent.append(c);
    }
    function renderHome(parent) {
      const overview=make("div","arrival-stats");
      overview.append(stat("PROPERTIES",state.properties.length),stat("RESERVATIONS",state.bookings.length),stat("ARRIVING",state.bookings.filter(b=>b.status==="reserved").length),stat("IN HOUSE",state.bookings.filter(b=>b.status==="checked-in").length));
      parent.append(overview);
      const introCard=card("13 focused workbenches","One connected arrival workflow, without pretending unconnected providers are live.");
      introCard.append(make("p","arrival-muted","Property setup → reservation → guest registration → host review → arrival → guest guide → check-out → room turnover."));
      parent.append(introCard);
      const c=card("Next arrivals","Reservations waiting for arrival.");
      const rows=state.bookings.filter(b=>b.status==="reserved").slice(0,3);
      if(!rows.length)c.append(empty("No upcoming reservations yet."));
      rows.forEach(b=>bookingCard(c,b));
      parent.append(c);
    }
    function renderProperties(parent) {
      addPropertyForm(parent);
      const c=card("Your properties","Stored locally on this device.");
      if(!state.properties.length)c.append(empty("No properties yet. Add your first property above."));
      state.properties.forEach(p=>{
        const row=make("div","arrival-row");row.append(make("strong","",p.name),make("span","",p.city+" · "+p.units+" units"));
        c.append(row);
      });
      parent.append(c);
    }
    function renderBookings(parent) {
      addBookingForm(parent);
      const c=card("Reservations","Manual reservations are usable offline; external PMS connections remain separate.");
      if(!state.bookings.length)c.append(empty("No reservations yet."));
      state.bookings.slice().reverse().forEach(b=>bookingCard(c,b,(box,booking)=>{
        if(booking.status==="reserved")box.append(makeButton("OPEN GUESTPASS",()=>{active="guestpass";render();},"arrival-button"));
        if(booking.status==="checked-in")box.append(makeButton("OPEN CHECKOUT",()=>{active="checkout";render();},"arrival-button"));
      }));
      parent.append(c);
    }
    function renderGuestPass(parent) {
      const c=card("GuestPass","Collect only the minimum details needed for arrival.");
      const pending=state.bookings.filter(b=>b.status==="reserved");
      if(!pending.length)c.append(empty("No guests are awaiting check-in."));
      pending.forEach(b=>{
        const box=card(b.guest,b.code+" · "+formatDate(b.arrival));
        const name=makeField("Guest name","text",b.guest,true),email=makeField("Contact email","email",b.email,false);
        const consent=document.createElement("label");consent.className="arrival-consent";
        const check=document.createElement("input");check.type="checkbox";check.checked=b.rulesAccepted;
        consent.append(check,document.createTextNode(" Guest received and accepted the house rules."));
        const saveBtn=makeButton("SAVE REGISTRATION",()=>{
          b.guest=safeText(name.control.value)||b.guest;b.email=safeText(email.control.value);b.registered=true;b.rulesAccepted=check.checked;save();render();
        },"arrival-button arrival-primary");
        box.append(name.wrap,email.wrap,consent,saveBtn);c.append(box);
      });
      c.append(make("p","arrival-note","This local form does not collect passport numbers, document images, facial templates or payment credentials."));
      parent.append(c);
    }
    function renderIdReview(parent) {
      const c=card("Host identity review","A human checklist only. Do not photograph, upload or type identity-document numbers here.");
      const items=state.bookings.filter(b=>b.status!=="checked-out");
      if(!items.length)c.append(empty("No active guests."));
      items.forEach(b=>{
        const row=make("div","arrival-row");
        const copy=make("div","arrival-row-copy");copy.append(make("strong","",b.guest),make("span","",b.code+" · "+(b.idReviewed?"Reviewed by host":"Review still needed")));
        row.append(copy,makeButton(b.idReviewed?"UNDO":"MARK REVIEWED",()=>{b.idReviewed=!b.idReviewed;save();render();},"arrival-button"));
        c.append(row);
      });
      c.append(make("p","arrival-note","No biometric match, liveness check or document authenticity claim is made. Connect a qualified identity provider before using regulated verification."));
      parent.append(c);
    }
    function renderRules(parent) {
      const c=card("House rules","Write simple arrival and property instructions for your guests.");
      const rules=makeField("Rules and arrival instructions","textarea",state.rules,false);
      rules.control.rows=6;
      c.append(rules.wrap,makeButton("SAVE HOUSE RULES",()=>{state.rules=rules.control.value;save();},"arrival-button arrival-primary"));
      const acknowledgements=card("Guest acknowledgements","Guests confirm the rules in GUESTPASS.");
      state.bookings.forEach(b=>acknowledgements.append(make("div","arrival-row",b.guest+" · "+(b.rulesAccepted?"ACCEPTED":"NOT CONFIRMED"))));
      parent.append(c,acknowledgements);
    }
    function renderFees(parent) {
      const c=card("FeeDesk","A configurable estimate only. This does not calculate statutory taxes or collect money.");
      const amount=makeField("Fee per guest / per night","number",String(state.feePerGuestNight||0),true);amount.control.min="0";amount.control.step="0.01";
      const result=make("div","arrival-fee","Set a rate to calculate an estimate for a reservation.");
      const selector=document.createElement("select");
      state.bookings.forEach(b=>{const o=document.createElement("option");o.value=b.id;o.textContent=b.guest+" · "+b.code;selector.append(o)});
      const calculate=()=>{
        const b=state.bookings.find(x=>x.id===selector.value);
        if(!b){result.textContent="Create a reservation first.";return}
        const nights=Math.max(0,(Date.parse(b.departure)-Date.parse(b.arrival))/86400000);
        result.textContent=(nights*b.guests*(Number(amount.control.value)||0)).toFixed(2)+" · estimate for "+nights+" nights";
      };
      selector.addEventListener("change",calculate);amount.control.addEventListener("input",calculate);
      c.append(amount.wrap,make("label","arrival-field","Reservation"),selector,makeButton("SAVE RATE",()=>{state.feePerGuestNight=Number(amount.control.value)||0;save();calculate()},"arrival-button"),result);
      parent.append(c);
    }
    function renderKeys(parent) {
      const c=card("KeyDesk","A handoff log for physical keys or a connected smart-lock provider.");
      c.append(make("p","arrival-muted","Smart-lock APIs are not connected. Never store door PINs, master keys or recovery codes in this local workspace."));
      const list=state.bookings.filter(b=>b.status!=="checked-out");
      if(!list.length)c.append(empty("No active reservations."));
      list.forEach(b=>{
        const row=make("div","arrival-row");row.append(make("div","arrival-row-copy",b.guest+" · "+b.code),makeButton(b.keyHandedOff?"UNDO HANDOFF":"MARK HANDOFF",()=>{b.keyHandedOff=!b.keyHandedOff;save();render()},"arrival-button"));
        c.append(row);
      });
      parent.append(c);
    }
    function renderInbox(parent) {
      const c=card("GuestInbox","Private notes and reply drafts stored only on this device.");
      const form=document.createElement("form");form.className="arrival-form";
      const guest=makeField("Guest / reservation","text","",true),note=makeField("Message or note","textarea","",true);
      const saveBtn=makeButton("SAVE NOTE",()=>{},"arrival-button arrival-primary");saveBtn.type="submit";
      form.append(guest.wrap,note.wrap,saveBtn);
      form.addEventListener("submit",e=>{e.preventDefault();if(!guest.control.value.trim()||!note.control.value.trim())return;state.notes.push({id:uid(),guest:safeText(guest.control.value),body:safeText(note.control.value),at:new Date().toISOString()});save();render()});
      c.append(form);
      const notes=card("Local notes");
      if(!state.notes.length)notes.append(empty("No notes yet."));
      state.notes.slice().reverse().forEach(n=>notes.append(make("div","arrival-row",n.guest+" · "+n.body)));
      parent.append(c,notes);
    }
    function renderGuide(parent) {
      const c=card("LocalGuide","A guest-ready guide can blend property information with the DVIZ city layer.");
      c.append(make("p","arrival-muted","Offer a few clear suggestions: quiet places, accessible routes, local food, public art, AR walks and open community activities."));
      const actions=make("div","arrival-actions");
      actions.append(makeButton("OPEN DVIZ CITY CULTURE",()=>{if(window.DAKDVIZ&&window.DAKDVIZ.mount){window.DAKDVIZ.mount(parent,{toast:notify});}else notify("DVIZ module not loaded");},"arrival-button arrival-primary"));
      c.append(actions,parent.appendChild(make("p","arrival-note","DVIZ activities are optional and separate from the guest's stay obligations.")));
      parent.append(c);
    }
    function renderCheckout(parent) {
      const c=card("Check-out","Close a stay and create room-turnover work.");
      const activeBookings=state.bookings.filter(b=>b.status==="checked-in");
      if(!activeBookings.length)c.append(empty("No guests are currently checked in."));
      activeBookings.forEach(b=>{
        const row=make("div","arrival-row");
        row.append(make("div","arrival-row-copy",b.guest+" · "+b.code),makeButton("CHECK OUT",()=>{
          b.status="checked-out";b.checkedOutAt=new Date().toISOString();
          state.tasks.push({id:uid(),title:"Prepare "+(state.properties.find(p=>p.id===b.propertyId)?.name||"room")+" after "+b.guest,done:false,bookingId:b.id});
          save();render();
        },"arrival-button arrival-primary"));
        c.append(row);
      });
      parent.append(c);
    }
    function renderTurnover(parent) {
      const c=card("Turnover","A small room-ready checklist for the next arrival.");
      const form=document.createElement("form");form.className="arrival-form";
      const title=makeField("Task","text","Inspect and prepare room",true);
      const submit=makeButton("ADD TASK",()=>{},"arrival-button");submit.type="submit";form.append(title.wrap,submit);
      form.addEventListener("submit",e=>{e.preventDefault();if(!title.control.value.trim())return;state.tasks.push({id:uid(),title:safeText(title.control.value),done:false});save();render()});
      c.append(form);
      if(!state.tasks.length)c.append(empty("No turnover tasks."));
      state.tasks.forEach(t=>{
        const row=make("div","arrival-row");const label=make("label","arrival-task");
        const check=document.createElement("input");check.type="checkbox";check.checked=t.done;check.addEventListener("change",()=>{t.done=check.checked;save();render()});
        label.append(check,document.createTextNode(t.title));row.append(label);c.append(row);
      });
      parent.append(c);
    }
    function renderChannels(parent) {
      const c=card("ChannelBridge","Integration registry. No external account is connected by this PWA.");
      ["PMS / property manager","Booking marketplace","Payment provider","Identity provider","Smart-lock provider","Authority reporting"].forEach(label=>{
        const row=make("div","arrival-row");row.append(make("span","",label),make("span","arrival-badge","NOT CONNECTED"));c.append(row);
      });
      c.append(make("p","arrival-note","To enable real synchronization, payments, legal reporting or door access, implement authenticated provider adapters, consent scopes, webhook verification, audit logs and server-side secrets."));
      parent.append(c);
    }
    function renderInsights(parent) {
      const checked=state.bookings.filter(b=>b.status==="checked-in").length;
      const out=state.bookings.filter(b=>b.status==="checked-out").length;
      const pending=state.bookings.filter(b=>b.status==="reserved").length;
      const c=card("Insights","Derived only from records saved in this browser profile.");
      const stats=make("div","arrival-stats");
      stats.append(stat("ARRIVAL PENDING",pending),stat("IN HOUSE",checked),stat("CHECKED OUT",out),stat("TURNOVER OPEN",state.tasks.filter(t=>!t.done).length));
      c.append(stats,make("p","arrival-note","No occupancy projections or revenue forecasts are produced from missing external data."));
      const exportBtn=makeButton("EXPORT MY WORKSPACE",()=>{
        const blob=new Blob([JSON.stringify(state,null,2)],{type:"application/json"});
        const url=URL.createObjectURL(blob);const a=make("a","","");a.href=url;a.download="anthem-arrival-workspace.json";a.click();URL.revokeObjectURL(url);
      },"arrival-button arrival-primary");
      c.append(exportBtn);parent.append(c);
    }
    const renderers={home:renderHome,staydesk:renderProperties,bookingflow:renderBookings,guestpass:renderGuestPass,idreview:renderIdReview,houserules:renderRules,feedesk:renderFees,keydesk:renderKeys,guestinbox:renderInbox,localguide:renderGuide,checkout:renderCheckout,turnover:renderTurnover,channelbridge:renderChannels,insights:renderInsights};
    function render() {
      addModuleButtons();body.replaceChildren();
      const current=modules.find(m=>m[0]===active);
      body.append(make("div","arrival-screen-title",active==="home"?"OVERVIEW":(current?current[1]:"ARRIVAL")));
      (renderers[active]||renderHome)(body);
    }
    render();
  }
  window.DAKArrivalSuite = Object.freeze({ mount });
})();