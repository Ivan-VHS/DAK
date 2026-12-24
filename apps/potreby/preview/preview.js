(() => {
  "use strict";

  const arena = document.querySelector("#arena-frame");
  const impactButton = document.querySelector("#impact-button");
  const statusNote = document.querySelector("#status-note");
  const modeDescription = document.querySelector("#mode-description");
  const modeButtons = Array.from(document.querySelectorAll("[data-mode]"));

  if (!arena || !impactButton || !statusNote || !modeDescription || modeButtons.length === 0) {
    return;
  }

  const modes = {
    arcade: {
      description: "STORY ROUTE <b>／</b> NINE STAGES <b>／</b> ONE DESTINY",
      status: "Arcade layout selected. This showcase does not launch or advance a match."
    },
    versus: {
      description: "LOCAL DUEL <b>／</b> TWO SIDES <b>／</b> ONE SHARED SCREEN",
      status: "Versus layout selected. Player input is not connected in this visual preview."
    },
    dojo: {
      description: "TRAINING STUDY <b>／</b> READ THE SHAPE <b>／</b> STUDY THE IMPACT",
      status: "Dojo layout selected. Frame data and hitboxes are not simulated here."
    }
  };

  let impactTimer = 0;

  for (const button of modeButtons) {
    button.addEventListener("click", () => {
      const mode = button.dataset.mode;
      const selected = modes[mode];
      if (!selected) return;

      for (const candidate of modeButtons) {
        const active = candidate === button;
        candidate.classList.toggle("is-active", active);
        candidate.setAttribute("aria-pressed", String(active));
      }

      modeDescription.innerHTML = selected.description;
      statusNote.textContent = selected.status;
    });
  }

  impactButton.addEventListener("click", () => {
    window.clearTimeout(impactTimer);
    arena.classList.remove("is-impact");
    // Force a style boundary so the short preview animation can be replayed.
    void arena.offsetWidth;
    arena.classList.add("is-impact");

    statusNote.textContent = "Impact flash previewed. No combat state, health or simulation data was changed.";
    impactTimer = window.setTimeout(() => {
      arena.classList.remove("is-impact");
    }, 800);
  });
})();
