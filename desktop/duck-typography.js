(() => {
  "use strict";
  const STORAGE_KEY = "duck.mora.typography.v1";
  const DEFAULT_ID = "ubuntu-evo";
  const choices = [
    ["ubuntu-neo-humanist","Duck Ubuntu Neo-Humanist","Классический гуманистический гротеск"],
    ["volna-fluid","Duck Volna Fluid","Плавная волнообразная пластика"],
    ["kirov-tech","Duck Kirov Tech","Техническая модульная геометрия"],
    ["strela-condensed","Duck Strela Condensed","Узкий динамичный гротеск"],
    ["svarog-chiseled","Duck Svarog Chiseled","Гранёный скульптурный контур"],
    ["duna-rounded","Duck Duna Rounded","Мягкая округлая пластика"],
    ["nordic-slab","Duck Nordic Slab","Мягкий книжный сериф"],
    ["aura-thin","Duck Aura Thin","Сверхлёгкий тонкий рисунок"],
    ["veles-mono","Duck Veles Mono","Моноширинный гуманистический шрифт"],
    ["ritm-display","Duck Ritm Display","Контрастный акцидентный шрифт"],
    ["pixel-humanist","Duck Pixel Humanist","Сглаженная пиксельная геометрия"],
    ["taiga-woods","Duck Taiga Woods","Органический ремесленный сериф"],
    ["cyber-nexus","Duck Cyber Nexus","Сегментированный кибер-гротеск"],
    ["raduga-script","Duck Raduga Script","Наклонный рукописный характер"],
    ["steel-heavy","Duck Steel Heavy","Сверхтяжёлый акцидентный гротеск"],
    ["ubuntu-evo","Duck Ubuntu Evo","Сбалансированная системная гуманистика"],
    ["volna-soft-slab","Duck Volna Soft Slab","Мягкий сериф с текучим ритмом"],
    ["taiga-ultra-black","Duck Taiga Ultra-Black","Максимально плотное начертание"],
    ["siberia-light-compressed","Duck Siberia Light Compressed","Высокий узкий лёгкий гротеск"],
    ["kinetic-script","Duck Kinetic Script","Энергичный наклонный рисунок"],
    ["polis-geo-stencil","Duck Polis Geo-Stencil","Геометрический трафарет"],
    ["chrono-monospace","Duck Chrono Monospace","Технический моноширинный шрифт"],
    ["veles-round-deco","Duck Veles Round-Deco","Округлый декоративный гротеск"],
    ["krystal-inline","Duck Krystal Inline","Линейный дисплейный контур"],
    ["drevo-branched","Duck Drevo Branched","Органический сериф с ветвистым ритмом"],
    ["metro-brutal","Duck Metro Brutal","Архитектурный тяжёлый гротеск"],
    ["aura-ultra-light","Duck Aura Ultra-Light","Невесомое тонкое начертание"],
    ["raduga-cartoon","Duck Raduga Cartoon","Дружелюбный округлый дисплей"],
    ["sputnik-reverse-contrast","Duck Sputnik Reverse-Contrast","Сериф с обратным контрастом"],
    ["cyber-spliced","Duck Cyber Spliced","Фрагментированная кибер-геометрия"]
  ].map(([id,family,description]) => Object.freeze({id,family,description}));
  const byId = new Map(choices.map((choice) => [choice.id, choice]));

  function readSavedId() {
    try {
      const saved = window.localStorage.getItem(STORAGE_KEY);
      return byId.has(saved) ? saved : DEFAULT_ID;
    } catch {
      return DEFAULT_ID;
    }
  }

  function current() {
    const id = document.documentElement.dataset.duckFont || DEFAULT_ID;
    return byId.get(id) || byId.get(DEFAULT_ID);
  }

  function select(id) {
    const choice = byId.get(id);
    if (!choice) return false;
    document.documentElement.dataset.duckFont = choice.id;
    document.documentElement.style.setProperty(
      "--duck-system-font",
      \`"\${choice.family}", "Noto Sans", "DejaVu Sans", sans-serif\`
    );
    try {
      window.localStorage.setItem(STORAGE_KEY, choice.id);
    } catch {
      // The current session still changes when browser storage is unavailable.
    }
    document.dispatchEvent(new CustomEvent("duck:typographychange", {
      detail: {id:choice.id,family:choice.family}
    }));
    return true;
  }

  function initialize() {
    select(readSavedId());
  }

  window.DuckTypography = Object.freeze({
    choices: Object.freeze(choices),
    current,
    select
  });
  if (document.readyState === "loading") {
    document.addEventListener("DOMContentLoaded", initialize, {once:true});
  } else {
    initialize();
  }
})();