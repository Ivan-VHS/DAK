(function(root) {
  "use strict";
  const VERSION = "1.1.0";
  const MAX_BYTES = 16 * 1024;
  const TIMEOUT_MS = 12000;
  const KEY = "DAKAnthemHost";
  let sequence = 0;
  const allowed = new Set([
    "system.identity.read", "system.session.status",
    "pytyliki.processor.snapshot", "oplague.evidence.inspect",
    "ventusample.asset.render", "kaskad.expression.evaluate",
    "reaper.policy.evaluate"
  ]);
  function host() {
    const candidate = root && root[KEY];
    return candidate && typeof candidate.invoke === "function" ? candidate : null;
  }
  function state() {
    const current = host();
    return Object.freeze({
      bridgeVersion: VERSION,
      connected: !!current,
      hostVersion: current && typeof current.version === "string" ? current.version : null,
      mode: current ? "native-host" : "browser-preview",
      sessionEpoch: current && Number.isSafeInteger(current.sessionEpoch) ? current.sessionEpoch : null,
      capabilities: current && Array.isArray(current.capabilities) ? current.capabilities.filter(id => allowed.has(id)) : []
    });
  }
  function byteLength(value) {
    let serialized;
    try { serialized = JSON.stringify(value); } catch (_) { throw new Error("NON_SERIALIZABLE_PAYLOAD"); }
    if (typeof serialized !== "string") throw new Error("NON_SERIALIZABLE_PAYLOAD");
    return new TextEncoder().encode(serialized).length;
  }
  async function invoke(capability, args) {
    if (!allowed.has(capability)) throw new Error("CAPABILITY_NOT_IN_CONTRACT");
    const current = host();
    if (!current) throw new Error("NATIVE_HOST_UNAVAILABLE");
    if (!Array.isArray(current.capabilities) || !current.capabilities.includes(capability)) throw new Error("CAPABILITY_NOT_GRANTED");
    const payload = args == null ? {} : args;
    if (typeof payload !== "object" || Array.isArray(payload)) throw new TypeError("ARGS_MUST_BE_OBJECT");
    if (byteLength(payload) > MAX_BYTES) throw new RangeError("ARGS_TOO_LARGE");
    const requestId = Date.now().toString(36) + "-" + (++sequence).toString(36);
    const epoch = Number.isSafeInteger(current.sessionEpoch) ? current.sessionEpoch : null;
    const request = Object.freeze({ contract: "dak-anthem.mobile.v1", requestId, sessionEpoch: epoch, capability, args: payload });
    let timer;
    const timeout = new Promise((_, reject) => {
      timer = setTimeout(() => reject(new Error("NATIVE_HOST_TIMEOUT")), TIMEOUT_MS);
    });
    try {
      const response = await Promise.race([Promise.resolve().then(() => current.invoke(request)), timeout]);
      if (!response || typeof response !== "object" || typeof response.ok !== "boolean") throw new Error("INVALID_HOST_RESPONSE");
      if (response.requestId !== requestId) throw new Error("HOST_RESPONSE_ID_MISMATCH");
      if (epoch !== null && response.sessionEpoch !== epoch) throw new Error("HOST_SESSION_EPOCH_MISMATCH");
      if (byteLength(response) > MAX_BYTES) throw new RangeError("HOST_RESPONSE_TOO_LARGE");
      return response;
    } finally {
      clearTimeout(timer);
    }
  }
  root.DAKAnthemBridge = Object.freeze({ version: VERSION, state, invoke });
})(typeof window !== "undefined" ? window : globalThis);
