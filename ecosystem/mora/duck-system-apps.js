const STORAGE_KEY = "duckos.mora.system-suite.v1";
const WALLPAPERS = Object.freeze([
  ["mora-expedition","Экспедиция за горизонтом","00-mora-expedition.svg","Золотая панорама"],
  ["quiet-orbit","Тихая орбита","01-quiet-orbit.svg","Орбиты и золотое ядро"],
  ["soft-eclipse","Мягкое затмение","02-soft-eclipse.svg","Тень и световой пояс"],
  ["asteroid-survey","Карта астероидов","03-asteroid-survey.svg","Координаты и траектории"],
  ["deep-field","Глубокое поле","04-deep-field.svg","Звёздное поле"],
  ["monolith-geometry","Геометрия монолита","05-monolith-geometry.svg","Чёрный камень"],
  ["lunar-contours","Лунные контуры","06-lunar-contours.svg","Топографические линии"],
  ["binary-horizon","Двойной горизонт","07-binary-horizon.svg","Две планетарные формы"],
  ["navigation-mesh","Навигационная сетка","08-navigation-mesh.svg","Маршрутные узлы"],
  ["signal-circuit","Тихая схема","09-signal-circuit.svg","Электронные дорожки"],
  ["nebula-drift","Туманность","10-nebula-drift.svg","Мягкие облачные слои"],
  ["solar-compass","Солнечный компас","11-solar-compass.svg","Компас и меридианы"],
  ["dark-matter","Тёмная материя","12-dark-matter.svg","Дуги и поток частиц"]
]);
const DEFAULT_STATE = Object.freeze({
  schema:"duckos.mora.system-suite.v1", version:1, activeProfileId:"primary",
  profiles:[{id:"primary",name:"Основной пользователь",role:"owner",createdAt:"2026-12-25T00:00:00.000Z"}],
  wallpaper:"mora-expedition",
  appearance:{theme:"dark",scale:100,density:"comfortable",reducedMotion:false,highContrast:false}
});
export const DUCK_SYSTEM_APP_IDS = Object.freeze(["general-settings","accounts","rescue-scan","emergency","live-wallpapers","personalization"]);
export const DUCK_SYSTEM_APP_DEFINITIONS = Object.freeze({
  "general-settings":{name:"Общие настройки",subtitle:"Состояние и параметры Duck",icon:"settings"},
  accounts:{name:"Пользовательские логины",subtitle:"Профили Mora и доступ",icon:"security"},
  "rescue-scan":{name:"Duck Rescue Scan",subtitle:"Проверка и безопасное исправление",icon:"sestem"},
  emergency:{name:"Duck Emergency",subtitle:"Аварийное восстановление",icon:"updates"},
  "live-wallpapers":{name:"Динамические обои",subtitle:"Коллекция рабочего стола",icon:"desktop"},
  personalization:{name:"Персонализация",subtitle:"Темы, масштаб и эффекты",icon:"settings"}
});
export function createDefaultDuckSystemState(){return JSON.parse(JSON.stringify(DEFAULT_STATE));}
const isObject = value => value !== null && typeof value === "object" && !Array.isArray(value);
export function validateDuckSystemState(value){
  if(!isObject(value)||value.schema!==DEFAULT_STATE.schema||value.version!==1) return false;
  if(!Array.isArray(value.profiles)||value.profiles.length<1||value.profiles.length>12) return false;
  const ids=new Set();
  for(const p of value.profiles){
    if(!isObject(p)||typeof p.id!=="string"||!/^[a-z0-9-]{1,48}$/u.test(p.id)||ids.has(p.id)) return false;
    if(typeof p.name!=="string"||!p.name.trim()||p.name.length>48||!["owner","standard","profile-admin"].includes(p.role)) return false;
    ids.add(p.id);
  }
  const a=value.appearance;
  return ids.has(value.activeProfileId)&&WALLPAPERS.some(w=>w[0]===value.wallpaper)&&isObject(a)&&
    ["dark","light"].includes(a.theme)&&Number.isInteger(a.scale)&&a.scale>=90&&a.scale<=120&&
    ["comfortable","compact"].includes(a.density)&&typeof a.reducedMotion==="boolean"&&typeof a.highContrast==="boolean";
}
function readState(){
  try{
    const raw=localStorage.getItem(STORAGE_KEY);
    if(raw===null) return {state:createDefaultDuckSystemState(),corrupt:false,available:true};
    const value=JSON.parse(raw);
    return validateDuckSystemState(value)?{state:value,corrupt:false,available:true}:{state:createDefaultDuckSystemState(),corrupt:true,available:true};
  }catch{return {state:createDefaultDuckSystemState(),corrupt:false,available:false};}
}
function saveState(state){
  if(!validateDuckSystemState(state)) return false;
  try{localStorage.setItem(STORAGE_KEY,JSON.stringify(state));return true;}catch{return false;}
}
function selectedWallpaper(id){return WALLPAPERS.find(w=>w[0]===id)||WALLPAPERS[0];}
function applyState(state){
  if(typeof document==="undefined") return;
  const root=document.documentElement;
  root.dataset.duckTheme=state.appearance.theme;
  root.dataset.duckDensity=state.appearance.density;
  root.dataset.duckReducedMotion=String(state.appearance.reducedMotion);
  root.dataset.duckHighContrast=String(state.appearance.highContrast);
  root.style.setProperty("--duck-ui-scale",String(state.appearance.scale/100));
  const desktop=document.querySelector(".desktop");
  if(desktop) desktop.style.fontSize=state.appearance.scale+"%";
  const wallpaper=document.querySelector(".wallpaper");
  if(wallpaper) wallpaper.style.backgroundImage='url("../../desktop/wallpapers/'+selectedWallpaper(state.wallpaper)[2]+'")';
}
export function restoreDuckSystemAppearance(){applyState(readState().state);}
restoreDuckSystemAppearance();

function shortcut(id,title,copy,glyph){
  return '<button class="duck-system-shortcut" type="button" data-app="'+id+'"><b>'+glyph+'</b><span><strong>'+title+'</strong><small>'+copy+'</small></span><i>↗</i></button>';
}
function wallpaperTiles(){
  return WALLPAPERS.map(w=>'<button class="duck-wallpaper-card" type="button" data-wallpaper="'+w[0]+'" aria-pressed="false" style="--wallpaper-preview:url(../../desktop/wallpapers/'+w[2]+')"><span class="duck-wallpaper-image"></span><strong>'+w[1]+'</strong><small>'+w[3]+'</small><i>✓</i></button>').join("");
}
export function duckSystemPanelMarkup(id){
  if(!DUCK_SYSTEM_APP_IDS.includes(id)) return "";
  const hero=(kicker,title,copy,glyph)=>'<header class="duck-system-hero"><div><small>'+kicker+'</small><h2>'+title+'</h2><p>'+copy+'</p></div><b>'+glyph+'</b></header>';
  const section=(eyebrow,title,content)=>'<section class="duck-system-section"><header><div><small>'+eyebrow+'</small><h3>'+title+'</h3></div></header>'+content+'</section>';
  if(id==="general-settings") return '<div class="duck-system-page">'+hero("DUCK OS · SYSTEM OVERVIEW","Общие настройки","Ключевые параметры устройства и оболочки Mora.","D")+
    '<div class="duck-system-metrics"><article><small>HOST-ПЛАТФОРМА</small><strong data-duck-platform>—</strong><em>Доступная подсказка среды</em></article><article><small>ЛОГИЧЕСКИЕ CPU</small><strong data-duck-cpu>—</strong><em>Значение navigator</em></article><article><small>ПАМЯТЬ</small><strong data-duck-memory>—</strong><em>Оценка браузера</em></article><article><small>ЭКРАН</small><strong data-duck-display>—</strong><em>Разрешение и масштаб</em></article></div>'+
    section("БЫСТРЫЙ ДОСТУП","Центры управления",'<div class="duck-system-shortcuts">'+shortcut("settings","Настройки","13 системных доменов","⚙")+shortcut("accounts","Пользователи","Локальные профили Mora","◉")+shortcut("rescue-scan","Проверка Duck","Диагностика компонентов","✓")+shortcut("personalization","Персонализация","Тема и эффекты","✦")+'</div>')+
    '<p class="duck-system-boundary">Показываются только сведения, раскрываемые host-сеансом. Панель не изменяет BIOS, ядро, драйверы, сеть или системное питание.</p></div>';
  if(id==="accounts") return '<div class="duck-system-page">'+hero("DUCK ACCOUNTS · LOCAL PROFILES","Пользовательские логины","Управление раздельными профилями рабочего пространства Mora.","◉")+
    '<div class="duck-account-current" data-account-current><span class="duck-avatar">U</span><span><small>АКТИВНЫЙ ПРОФИЛЬ</small><strong>Основной пользователь</strong><em>Владелец профиля</em></span><label>ACTIVE</label></div>'+
    section("ПРОФИЛИ","Пользователи",'<div class="duck-account-list" data-account-list></div><form class="duck-account-create" data-account-form><label>Имя профиля<input data-account-name maxlength="48" required placeholder="Например, Студия"></label><label>Тип<select data-account-role><option value="standard">Стандартный</option><option value="profile-admin">Администратор профиля</option></select></label><button class="duck-system-action">＋ Создать профиль</button></form><p class="duck-inline-status" data-account-status></p>')+
    '<p class="duck-system-boundary">Это локальные профили Mora, а не системные учётные записи Duck. Пароли, вход в ОС и полномочия ядра здесь не создаются и не меняются.</p></div>';
  if(id==="rescue-scan") return '<div class="duck-system-page duck-rescue">'+hero("DUCK RESCUE SCAN · READ ONLY","Проверка Duck OS","Быстрая диагностика манифестов, оригинальных обоев и пользовательских параметров.","✓")+
    '<div class="duck-rescue-summary"><b>✓</b><span><strong data-rescue-title>Готово к проверке</strong><small data-rescue-summary>Проверка не меняет файлы и настройки.</small></span><label data-rescue-status>READY</label></div>'+
    section("ДИАГНОСТИКА","Состояние компонентов",'<ul class="duck-rescue-list" data-rescue-results><li>Манифест приложений Mora <em>Ожидает</em></li><li>Каталог обоев <em>Ожидает</em></li><li>Локальные настройки <em>Ожидает</em></li><li>Хранилище профиля <em>Ожидает</em></li></ul><div class="duck-rescue-actions"><button class="duck-system-action" data-rescue-run type="button">Проверить Duck</button><button class="duck-system-secondary" data-rescue-fix type="button" disabled>Сбросить повреждённые настройки Mora</button></div>')+
    '<p class="duck-system-boundary">Сканер работает в пользовательском контексте. Проверка системных файлов, служб, дисков и загрузчика требует привилегированного Duck Diagnostics Service; здесь эти функции не имитируются.</p></div>';
  if(id==="emergency") return '<div class="duck-system-page duck-emergency">'+hero("DUCK EMERGENCY · RECOVERY WORKSPACE","Режим восстановления","Безопасные операции с профилем Mora и резервными копиями.","!")+
    '<div class="duck-emergency-badge">EMERGENCY MODE</div><div class="duck-emergency-grid">'+
    '<article><b>↻</b><strong>Безопасный режим Mora</strong><p>Отключить эффекты, включить уменьшение движения и вернуть стандартные обои.</p><button data-emergency-safe>Включить</button></article>'+
    '<article><b>▱</b><strong>Резервная копия</strong><p>Сохранить параметры оформления в JSON.</p><button data-emergency-export>Экспортировать</button></article>'+
    '<article><b>⇧</b><strong>Восстановить настройки</strong><p>Проверить файл копии перед импортом.</p><label class="duck-system-file">Выбрать копию<input type="file" accept="application/json,.json" data-emergency-import></label></article>'+
    '<article><b>⟳</b><strong>Перезапуск Mora</strong><p>Перезагрузить только текущую оболочку.</p><button data-emergency-reload>Перезапустить</button></article></div>'+
    '<p class="duck-inline-status" data-emergency-status>Действия ограничены профилем Mora. Диски, разделы и загрузчик не изменяются.</p><p class="duck-system-boundary">Это панель восстановления пользовательской оболочки, а не отдельная загрузочная recovery-среда Duck.</p></div>';
  if(id==="live-wallpapers") return '<div class="duck-system-page">'+hero("DUCK LIVE WALLPAPERS · ORIGINAL ART","Динамические обои","13 оригинальных SVG-сцен Duck, хранящихся локально.","✦")+
    '<div class="duck-wallpaper-feature"><div data-wallpaper-feature></div><span><small>ТЕКУЩАЯ СЦЕНА</small><strong data-wallpaper-current>Экспедиция за горизонтом</strong><em>Локальные векторные обои</em></span></div>'+
    section("DUCK SIGNATURE COLLECTION","Выберите обои",'<div class="duck-wallpaper-grid" data-wallpaper-grid>'+wallpaperTiles()+'</div>')+
    '<p class="duck-system-boundary">Выбор применяется к фону Mora и сохраняется локально. Анимация сцен, реакция на курсор и синхронизация с композитором требуют отдельного native wallpaper engine.</p></div>';
  if(id==="personalization") return '<div class="duck-system-page">'+hero("DUCK PERSONALIZATION · APPEARANCE STUDIO","Персонализация","Настройте внешний вид Duck и сразу увидьте результат.","✦")+
    '<form class="duck-personal-layout" data-personal-form><div>'+section("ТЕМА","Режим оформления",'<div class="duck-theme-options"><label><input type="radio" name="duck-theme" value="dark" data-personal-theme><span class="duck-swatch dark"></span><b>Тёмная</b></label><label><input type="radio" name="duck-theme" value="light" data-personal-theme><span class="duck-swatch light"></span><b>Светлая</b></label></div>')+
    section("МАСШТАБ","Размер интерфейса",'<input type="range" min="90" max="120" step="5" value="100" data-personal-scale><output data-personal-scale-value>100%</output>')+
    section("ПЛОТНОСТЬ","Размещение элементов",'<select data-personal-density><option value="comfortable">Комфортная</option><option value="compact">Компактная</option></select>')+
    section("ДОСТУПНОСТЬ","Эффекты и читаемость",'<label class="duck-check"><input type="checkbox" data-personal-motion> Уменьшить анимацию</label><label class="duck-check"><input type="checkbox" data-personal-contrast> Высокая контрастность</label>')+
    '<button class="duck-system-action" type="submit">Применить оформление</button><p class="duck-inline-status" data-personal-status>Палитра Duck остаётся чёрно-бело-жёлтой.</p></div>'+
    '<aside class="duck-personal-preview"><small>LIVE PREVIEW</small><div><span>Duck OS</span><span>19:24</span></div><figure></figure><footer>▦　▤　⚙　◉</footer><strong>Рабочий стол Mora</strong></aside></form><p class="duck-system-boundary">Палитра Duck фиксирует чёрный, белый и жёлтый цвета. Настройки действуют в оболочке Mora и не меняют оформление сторонних приложений.</p></div>';
  return "";
}
function setText(root,selector,value){const el=root.querySelector(selector);if(el)el.textContent=value;}
function profileId(){return "user-"+(globalThis.crypto&&crypto.randomUUID?crypto.randomUUID().replace(/-/gu,"").slice(0,20):Date.now().toString(36));}
function renderAccounts(root,state){
  const list=root.querySelector("[data-account-list]");if(!list)return;list.replaceChildren();
  for(const profile of state.profiles){
    const row=document.createElement("article");row.className="duck-account-row";
    const avatar=document.createElement("b");avatar.className="duck-avatar";avatar.textContent=profile.name.slice(0,1).toUpperCase();
    const copy=document.createElement("span");copy.className="duck-account-copy";
    const name=document.createElement("strong");name.textContent=profile.name;
    const role=document.createElement("small");role.textContent=profile.role==="owner"?"Владелец профиля":profile.role==="profile-admin"?"Администратор профиля":"Стандартный профиль";
    copy.append(name,role);const actions=document.createElement("span");actions.className="duck-account-actions";
    const activate=document.createElement("button");activate.type="button";activate.dataset.accountActivate=profile.id;activate.textContent=profile.id===state.activeProfileId?"Активен":"Переключить";activate.disabled=profile.id===state.activeProfileId;actions.append(activate);
    if(profile.id!=="primary"&&profile.id!==state.activeProfileId){const remove=document.createElement("button");remove.type="button";remove.dataset.accountRemove=profile.id;remove.textContent="Удалить";actions.append(remove);}
    row.append(avatar,copy,actions);list.append(row);
  }
  const active=state.profiles.find(p=>p.id===state.activeProfileId);
  if(active){setText(root,"[data-account-current] strong",active.name);setText(root,"[data-account-current] em",active.role==="owner"?"Владелец профиля":active.role==="profile-admin"?"Администратор профиля":"Стандартный профиль");}
}
function initAccounts(root,state,persist){
  const form=root.querySelector("[data-account-form]"),name=root.querySelector("[data-account-name]"),role=root.querySelector("[data-account-role]");
  form?.addEventListener("submit",event=>{
    event.preventDefault();const value=name.value.trim().replace(/\s+/gu," ");
    if(!value||value.length>48||state.profiles.length>=12){setText(root,"[data-account-status]","Имя: 1–48 символов. Максимум 12 профилей.");return;}
    if(state.profiles.some(p=>p.name.toLowerCase()===value.toLowerCase())){setText(root,"[data-account-status]","Такой профиль уже существует.");return;}
    state.profiles.push({id:profileId(),name:value,role:role.value==="profile-admin"?"profile-admin":"standard",createdAt:new Date().toISOString()});
    if(!persist()){state.profiles.pop();setText(root,"[data-account-status]","Не удалось сохранить локальный профиль.");return;}
    name.value="";renderAccounts(root,state);setText(root,"[data-account-status]","Профиль создан в Mora.");
  });
  root.addEventListener("click",event=>{
    const activate=event.target.closest("[data-account-activate]");
    if(activate){state.activeProfileId=activate.dataset.accountActivate;if(persist())renderAccounts(root,state);return;}
    const remove=event.target.closest("[data-account-remove]");
    if(remove){const profile=state.profiles.find(p=>p.id===remove.dataset.accountRemove);if(!profile||profile.id==="primary"||profile.id===state.activeProfileId)return;
      if(!confirm("Удалить локальный профиль «"+profile.name+"»?"))return;state.profiles=state.profiles.filter(p=>p.id!==profile.id);if(persist())renderAccounts(root,state);}
  });renderAccounts(root,state);
}
async function fetchAsset(path,name,verify){
  try{const response=await fetch(path,{cache:"no-store",credentials:"same-origin"});if(!response.ok)return{name,ok:false,detail:"HTTP "+response.status};
    const doc=await response.json();const ok=verify(doc);return{name,ok,detail:ok?"Манифест доступен и структура корректна":"Не пройдена проверка структуры"};
  }catch{return{name,ok:false,detail:"Файл недоступен в текущем host-сеансе"};}
}
async function runScan(root){
  const run=root.querySelector("[data-rescue-run]"),fix=root.querySelector("[data-rescue-fix]");if(run)run.disabled=true;
  setText(root,"[data-rescue-title]","Проверка выполняется");setText(root,"[data-rescue-summary]","Читаем только файлы манифестов и локальный профиль.");setText(root,"[data-rescue-status]","SCANNING");
  const checks=[
    await fetchAsset("../../mora/apps.json","Манифест приложений Mora",v=>isObject(v)&&Array.isArray(v.built_in_apps)&&v.built_in_apps.some(x=>x&&x.id==="settings")),
    await fetchAsset("../../desktop/wallpapers/wallpapers.v1.json","Каталог оригинальных обоев",v=>isObject(v)&&Array.isArray(v.wallpapers)&&v.wallpapers.length>=13)
  ];
  const stored=readState();checks.push({name:"Локальные параметры приложений",ok:stored.available&&!stored.corrupt,detail:!stored.available?"Хранилище недоступно":stored.corrupt?"Повреждён JSON настроек":"Схема и параметры корректны"});
  let storageOk=stored.available,storageDetail="Хранилище браузера доступно";
  try{if(navigator.storage?.estimate){const usage=await navigator.storage.estimate();if(Number.isFinite(usage.usage)&&Number.isFinite(usage.quota))storageDetail=Math.round(usage.usage/1048576)+" МБ из "+Math.round(usage.quota/1048576)+" МБ";}}
  catch{storageOk=false;storageDetail="Не удалось прочитать квоту";}
  checks.push({name:"Хранилище профиля",ok:storageOk,detail:storageDetail});
  const list=root.querySelector("[data-rescue-results]");list?.replaceChildren();
  for(const check of checks){const li=document.createElement("li");li.className=check.ok?"is-good":"is-warning";const dot=document.createElement("i"),name=document.createElement("span"),detail=document.createElement("em");name.textContent=check.name;detail.textContent=check.detail;li.append(dot,name,detail);list?.append(li);}
  const passed=checks.filter(c=>c.ok).length;setText(root,"[data-rescue-title]",passed===checks.length?"Проверка завершена успешно":"Проверка завершена с замечаниями");
  setText(root,"[data-rescue-summary]",passed+" из "+checks.length+" проверок пройдены. Системные файлы не изменялись.");
  setText(root,"[data-rescue-status]",passed===checks.length?"HEALTHY":"REVIEW");
  root.dataset.rescueCorrupt=String(stored.available&&stored.corrupt);if(fix)fix.disabled=root.dataset.rescueCorrupt!=="true";if(run)run.disabled=false;
}
function initRescue(root){
  root.querySelector("[data-rescue-run]")?.addEventListener("click",()=>void runScan(root));
  root.querySelector("[data-rescue-fix]")?.addEventListener("click",()=>{
    if(root.dataset.rescueCorrupt!=="true"||!confirm("Повреждён только локальный документ Mora. Заменить его значениями по умолчанию?"))return;
    const defaults=createDefaultDuckSystemState();if(!saveState(defaults)){setText(root,"[data-rescue-summary]","Хранилище недоступно: исправление не выполнено.");return;}
    applyState(defaults);root.dataset.rescueCorrupt="false";root.querySelector("[data-rescue-fix]").disabled=true;
    setText(root,"[data-rescue-title]","Параметры Mora восстановлены");setText(root,"[data-rescue-summary]","Создан новый документ настроек. Файлы ОС не затронуты.");setText(root,"[data-rescue-status]","FIXED");
  });
}
function downloadJson(name,value){
  const blob=new Blob([JSON.stringify(value,null,2)],{type:"application/json"}),url=URL.createObjectURL(blob),link=document.createElement("a");
  link.href=url;link.download=name;link.hidden=true;document.body.append(link);link.click();link.remove();setTimeout(()=>URL.revokeObjectURL(url),1000);
}
function recoverySnapshot(state){return{schema:"duckos.mora.recovery.v1",version:1,createdAt:new Date().toISOString(),wallpaper:state.wallpaper,appearance:{...state.appearance}};}
function validRecovery(value){
  if(!isObject(value)||value.schema!=="duckos.mora.recovery.v1"||value.version!==1||typeof value.createdAt!=="string"||!Number.isFinite(Date.parse(value.createdAt)))return false;
  const a=value.appearance;return WALLPAPERS.some(w=>w[0]===value.wallpaper)&&isObject(a)&&["dark","light"].includes(a.theme)&&Number.isInteger(a.scale)&&a.scale>=90&&a.scale<=120&&["comfortable","compact"].includes(a.density)&&typeof a.reducedMotion==="boolean"&&typeof a.highContrast==="boolean";
}
function initEmergency(root,state,persist){
  root.querySelector("[data-emergency-safe]")?.addEventListener("click",()=>{
    if(!confirm("Включить безопасное оформление Mora?"))return;
    state.wallpaper="mora-expedition";state.appearance={theme:"dark",scale:100,density:"comfortable",reducedMotion:true,highContrast:true};
    if(persist()){applyState(state);setText(root,"[data-emergency-status]","Безопасный режим оформления включён. Изменён только профиль Mora.");}
    else setText(root,"[data-emergency-status]","Не удалось сохранить параметры.");
  });
  root.querySelector("[data-emergency-export]")?.addEventListener("click",()=>{
    downloadJson("duck-mora-recovery.v1.json",recoverySnapshot(state));setText(root,"[data-emergency-status]","Резервная копия параметров Mora подготовлена.");
  });
  root.querySelector("[data-emergency-import]")?.addEventListener("change",async event=>{
    const file=event.target.files?.[0];if(!file)return;
    try{if(file.size>65536)throw new Error("Файл превышает лимит 64 КиБ.");const backup=JSON.parse(await file.text());
      if(!validRecovery(backup))throw new Error("Файл не соответствует схеме резервной копии Duck Mora.");
      if(!confirm("Восстановить настройки из копии от "+new Date(backup.createdAt).toLocaleString()+"?"))return;
      state.wallpaper=backup.wallpaper;state.appearance={...backup.appearance};if(!persist())throw new Error("Локальное хранилище недоступно.");
      applyState(state);setText(root,"[data-emergency-status]","Оформление Mora восстановлено. Пользовательские файлы не затронуты.");
    }catch(error){setText(root,"[data-emergency-status]",error.message||"Не удалось прочитать копию.");}finally{event.target.value="";}
  });
  root.querySelector("[data-emergency-reload]")?.addEventListener("click",()=>{if(confirm("Перезапустить только оболочку Mora?"))location.reload();});
}
function applyWallpaper(root,state){
  const current=selectedWallpaper(state.wallpaper);applyState(state);setText(root,"[data-wallpaper-current]",current[1]);
  const preview=root.querySelector("[data-wallpaper-feature]");if(preview)preview.style.backgroundImage='url("../../desktop/wallpapers/'+current[2]+'")';
  root.querySelectorAll("[data-wallpaper]").forEach(button=>{const active=button.dataset.wallpaper===state.wallpaper;button.classList.toggle("is-selected",active);button.setAttribute("aria-pressed",String(active));});
}
function initWallpapers(root,state,persist){
  applyWallpaper(root,state);root.addEventListener("click",event=>{const button=event.target.closest("[data-wallpaper]");if(!button)return;const found=WALLPAPERS.find(w=>w[0]===button.dataset.wallpaper);if(!found)return;
    const previous=state.wallpaper;state.wallpaper=found[0];if(!persist()){state.wallpaper=previous;setText(root,"[data-wallpaper-current]","Не удалось сохранить выбор");return;}applyWallpaper(root,state);
  });
}
function initPersonalization(root,state,persist){
  const form=root.querySelector("[data-personal-form]"),scale=root.querySelector("[data-personal-scale]"),output=root.querySelector("[data-personal-scale-value]");
  const themes=Array.from(root.querySelectorAll("[data-personal-theme]")),density=root.querySelector("[data-personal-density]"),motion=root.querySelector("[data-personal-motion]"),contrast=root.querySelector("[data-personal-contrast]");
  if(!form||!scale||!density||!motion||!contrast)return;
  themes.forEach(input=>input.checked=input.value===state.appearance.theme);scale.value=String(state.appearance.scale);output.value=state.appearance.scale+"%";density.value=state.appearance.density;motion.checked=state.appearance.reducedMotion;contrast.checked=state.appearance.highContrast;
  scale.addEventListener("input",()=>output.value=scale.value+"%");
  form.addEventListener("submit",event=>{event.preventDefault();const chosen=themes.find(x=>x.checked);const old={...state.appearance};
    state.appearance={theme:chosen?chosen.value:"dark",scale:Number(scale.value),density:density.value==="compact"?"compact":"comfortable",reducedMotion:motion.checked,highContrast:contrast.checked};
    if(!persist()){state.appearance=old;setText(root,"[data-personal-status]","Не удалось сохранить параметры.");return;}
    applyState(state);setText(root,"[data-personal-status]","Оформление применено. Фирменный жёлтый акцент Duck сохранён.");
  });
}
function populateGeneral(root){
  const nav=globalThis.navigator||{};setText(root,"[data-duck-platform]",nav.platform||"Недоступно");
  setText(root,"[data-duck-cpu]",Number.isInteger(nav.hardwareConcurrency)?String(nav.hardwareConcurrency):"Недоступно");
  setText(root,"[data-duck-memory]",Number.isFinite(nav.deviceMemory)?nav.deviceMemory+" ГБ · оценка":"Недоступно");
  setText(root,"[data-duck-display]",globalThis.screen?screen.width+" × "+screen.height+" · "+(devicePixelRatio||1)+"×":"Недоступно");
}
export function initializeDuckSystemPanel(root,id){
  if(!root||root.dataset.duckSystemInitialized==="true"||!DUCK_SYSTEM_APP_IDS.includes(id))return;
  root.dataset.duckSystemInitialized="true";const state=readState().state,persist=()=>saveState(state);applyState(state);
  if(id==="general-settings")populateGeneral(root);
  if(id==="accounts")initAccounts(root,state,persist);
  if(id==="rescue-scan")initRescue(root);
  if(id==="emergency")initEmergency(root,state,persist);
  if(id==="live-wallpapers")initWallpapers(root,state,persist);
  if(id==="personalization")initPersonalization(root,state,persist);
}
export function disposeDuckSystemPanel(root){if(root)root.dataset.duckSystemInitialized="false";}
