(() => {
  "use strict";
  const $ = (selector) => document.querySelector(selector);
  const labels = {
    planned: "Planned",
    specified: "Specified",
    host_tested: "Host tested",
    native_partial: "Native partial",
    native_implemented: "Native implemented",
    qemu_verified: "QEMU verified",
    hardware_qualified: "Hardware qualified",
    native_partially_verified: "Native partial",
    policy_only: "Policy only",
    host_only: "Host only"
  };
  let domains = [];
  let releaseGates = [];

  function element(tag, className, content) {
    const node = document.createElement(tag);
    if (className) node.className = className;
    if (content !== undefined) node.textContent = content;
    return node;
  }
  function append(parent, tag, className, content) {
    const node = element(tag, className, content);
    parent.appendChild(node);
    return node;
  }

  function cardFor(domain) {
    const card = element("article", "domain-card");
    const top = append(card, "div", "card-top");
    const heading = append(top, "div");
    append(heading, "span", "card-number", "DOMAIN / " + String(domain.id).toUpperCase());
    append(heading, "h3", "", domain.title);
    append(top, "span", "stage", labels[domain.qualification] || domain.qualification);
    append(card, "p", "maturity", "Source maturity: " + (labels[domain.maturity] || domain.maturity));
    append(card, "p", "boundary", domain.current_boundary);

    const meta = append(card, "div", "card-meta");
    append(meta, "span", "meta-chip", "Depends on: " + (domain.depends_on.length ? domain.depends_on.join(", ") : "none"));
    append(meta, "span", "meta-chip", "Evidence files: " + domain.current_evidence.length);
    append(meta, "span", "meta-chip", "Recorded blockers: " + domain.blockers.length);

    const counts = domain.criteria_counts;
    const percentage = counts.total ? Math.round((counts.verified / counts.total) * 100) : 0;
    const meterHead = append(card, "div", "meter-head");
    append(meterHead, "span", "", "Acceptance evidence");
    append(meterHead, "span", "", counts.verified + " / " + counts.total + " verified");
    const meter = append(card, "div", "meter");
    const fill = append(meter, "span");
    fill.style.width = percentage + "%";
    fill.setAttribute("aria-label", percentage + "% acceptance criteria verified");

    const next = append(card, "div", "next-gate");
    append(next, "b", "", "NEXT IMPLEMENTATION GATE");
    append(next, "p", "", domain.next_gate);
    const details = append(card, "details");
    append(details, "summary", "", "Acceptance checklist (" + counts.not_started + " open · " + counts.in_progress + " in progress · " + counts.verified + " verified)");
    const list = append(details, "ul", "criteria");
    for (const criterion of domain.criteria) {
      const item = append(list, "li", criterion.status === "verified" ? "verified" : "");
      append(item, "span", "", criterion.requirement);
      append(item, "em", "", criterion.status.replaceAll("_", " "));
    }
    if (domain.blockers.length) {
      append(card, "div", "blockers", "Recorded blockers: " + domain.blockers.join(" · "));
    }
    return card;
  }

  function renderDomains() {
    const host = $("#domains");
    host.replaceChildren();
    const query = $("#search").value.trim().toLowerCase();
    const filter = $("#filter").value;
    const visible = domains.filter((domain) => {
      const haystack = [
        domain.id, domain.title, domain.current_boundary, domain.next_gate,
        domain.depends_on.join(" "), domain.criteria.map((item) => item.requirement).join(" ")
      ].join(" ").toLowerCase();
      return (filter === "all" || domain.qualification === filter) && (!query || haystack.includes(query));
    });
    if (!visible.length) {
      append(host, "p", "empty", "No domains match the current filters.");
      return;
    }
    for (const domain of visible) host.appendChild(cardFor(domain));
  }

  function renderReleaseGates() {
    const host = $("#release-gates");
    host.replaceChildren();
    for (const gate of releaseGates) {
      const card = append(host, "article", "gate");
      const top = append(card, "div", "gate-top");
      append(top, "h3", "", gate.title);
      append(top, "span", "gate-status" + (gate.status === "verified" ? " verified" : ""), gate.status.replaceAll("_", " ").toUpperCase());
      append(card, "p", "", gate.detail);
    }
  }

  async function load() {
    const responses = await Promise.all([
      fetch("../.architecture/full-system-roadmap.v1.json"),
      fetch("../.architecture/os-readiness-progress.v1.json"),
      fetch("../contracts/os/os_component_inventory.v1.meta.json")
    ]);
    for (const response of responses) {
      if (!response.ok) throw new Error("Could not load a canonical readiness register (" + response.status + ").");
    }
    const [roadmap, progress, inventory] = await Promise.all(responses.map((response) => response.json()));
    const progressDomains = progress.domains || {};
    const defaults = {
      native_partially_verified: "native_partial",
      policy_only: "specified",
      host_only: "host_tested",
      planned: "planned"
    };
    domains = roadmap.domains.map((domain) => {
      const state = progressDomains[domain.id] || {};
      const criteriaState = state.criteria || {};
      const criteria = domain.acceptance.map((requirement) => ({
        requirement,
        status: (criteriaState[requirement] || {}).status || "not_started"
      }));
      const counts = { total: criteria.length, not_started: 0, in_progress: 0, verified: 0 };
      for (const criterion of criteria) counts[criterion.status] = (counts[criterion.status] || 0) + 1;
      return {
        ...domain,
        qualification: state.qualification || defaults[domain.maturity] || "planned",
        blockers: state.blockers || [],
        criteria,
        criteria_counts: counts
      };
    });
    const releaseDefinitions = [
      ["boot_to_native_session", "Boot to a native interactive session", "A clean boot reaches the kernel-launched native session."],
      ["persistent_storage_reboot", "Persistent storage survives reboot", "User data is written, synced and read after a full reboot."],
      ["device_baseline", "Supported device baseline", "Firmware, PCI and baseline device support pass documented tests."],
      ["installer_bios_uefi", "Installer on BIOS and UEFI", "Disposable-disk install flows pass with explicit disk selection."],
      ["secure_boot_chain", "Authenticated boot chain", "Signatures, key enrollment and tamper rejection are verified."],
      ["atomic_update_rollback", "Atomic update and rollback", "Interrupted updates return to the last known-good slot."],
      ["recovery_data_preservation", "Recovery preserves user data", "System recovery does not overwrite user data by default."],
      ["hardware_qualification", "Hardware qualification matrix", "Supported devices and firmware have repeatable qualification evidence."],
      ["release_provenance", "Reproducible release provenance", "Hashes, SBOM, licenses and build provenance are published."]
    ];
    releaseGates = releaseDefinitions.map(([id, title, detail]) => ({
      id, title, detail,
      status: (progress.release_gates[id] || {}).status || "not_started"
    }));

    const acceptanceTotal = domains.reduce((sum, domain) => sum + domain.criteria_counts.total, 0);
    const acceptanceVerified = domains.reduce((sum, domain) => sum + domain.criteria_counts.verified, 0);
    const gatesVerified = releaseGates.filter((gate) => gate.status === "verified").length;
    const releaseReady = domains.every((domain) => ["qemu_verified", "hardware_qualified"].includes(domain.qualification))
      && acceptanceVerified === acceptanceTotal && gatesVerified === releaseGates.length;

    $("#release-state").textContent = releaseReady ? "RELEASE READY" : "NOT RELEASE READY";
    $("#release-state").parentElement.classList.toggle("ready", releaseReady);
    $("#generated-at").textContent = "Register snapshot · " + (progress.updated || "date not recorded");
    $("#metric-domains").textContent = String(domains.length);
    $("#metric-acceptance").textContent = acceptanceVerified + " / " + acceptanceTotal;
    $("#metric-acceptance-detail").textContent = (acceptanceTotal - acceptanceVerified) + " criteria still open or in progress";
    $("#metric-release").textContent = gatesVerified + " / " + releaseGates.length;
    $("#metric-release-detail").textContent = (releaseGates.length - gatesVerified) + " final gates not yet verified";
    $("#metric-components").textContent = Number(inventory.item_count || 0).toLocaleString("en-US");
    renderDomains();
    renderReleaseGates();
  }

  $("#search").addEventListener("input", renderDomains);
  $("#filter").addEventListener("change", renderDomains);
  load().catch((error) => {
    $("#domains").replaceChildren(element("p", "empty", "Readiness data could not be loaded: " + error.message));
    $("#release-state").textContent = "DATA ERROR";
    $("#generated-at").textContent = "Run the dashboard from the repository root with a local HTTP server.";
  });
})();
