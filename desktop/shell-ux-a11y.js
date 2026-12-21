(() => {
  "use strict";

  const FOCUSABLE_SELECTOR = [
    "button:not([disabled])",
    "input:not([disabled])",
    "select:not([disabled])",
    "textarea:not([disabled])",
    "a[href]",
    '[tabindex]:not([tabindex="-1"])'
  ].join(",");

  function focusableElements(root) {
    if (!root || typeof root.querySelectorAll !== "function") return [];

    return Array.from(root.querySelectorAll(FOCUSABLE_SELECTOR)).filter((node) => {
      return node.hidden !== true
        && node.getAttribute("aria-hidden") !== "true"
        && node.getAttribute("aria-disabled") !== "true"
        && node.getAttribute("tabindex") !== "-1";
    });
  }

  function trapTab(event, root, activeElement) {
    if (!event || event.key !== "Tab" || !root) return false;

    const focusable = focusableElements(root);
    if (focusable.length === 0) {
      event.preventDefault();
      root.setAttribute("tabindex", "-1");
      root.focus();
      return true;
    }

    const first = focusable[0];
    const last = focusable[focusable.length - 1];
    const focusIsOutside = activeElement
      && typeof root.contains === "function"
      && !root.contains(activeElement);

    if ((event.shiftKey && (activeElement === first || focusIsOutside))) {
      event.preventDefault();
      last.focus();
      return true;
    }

    if (!event.shiftKey && (activeElement === last || focusIsOutside)) {
      event.preventDefault();
      first.focus();
      return true;
    }

    return false;
  }

  window.DAKShellUXA11y = Object.freeze({ focusableElements, trapTab });
})();
