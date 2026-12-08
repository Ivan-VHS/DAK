export const NOO_LAN_PROFILE_KEY = "dak.mora.noo-lan.profile.v1";
export const NOO_LAN_PROFILE_SCHEMA = "dak.noo-lan-profile.v1";

export function normalizeNooLanProfile(value) {
  const source = value && typeof value === "object" ? value : {};
  return Object.freeze({
    schema: NOO_LAN_PROFILE_SCHEMA,
    version: 1,
    enabled: source.enabled === true
  });
}

/*
 * This decision helper is deliberately scoped to the MORA PWA. It does not
 * classify real IP routes or replace the kernel-owned native network policy.
 */
export function decidePwaRequest(profileValue, request, origin, scopePath, hasCachedResponse) {
  const profile = normalizeNooLanProfile(profileValue);
  if (!profile.enabled) {
    return { action: "network", reason: "profile-disabled" };
  }

  if (!request || typeof request.method !== "string" || typeof request.url !== "string" ||
      typeof origin !== "string" || typeof scopePath !== "string" || scopePath.length === 0) {
    return { action: "block", reason: "invalid-request-or-scope" };
  }

  if (request.method.toUpperCase() !== "GET") {
    return { action: "block", reason: "non-read-request" };
  }

  let target;
  try {
    target = new URL(request.url, origin);
  } catch {
    return { action: "block", reason: "invalid-url" };
  }

  if (target.origin !== origin) {
    return { action: "block", reason: "external-origin" };
  }

  const normalizedScope = scopePath.endsWith("/") ? scopePath : scopePath + "/";
  const withinScope = target.pathname === normalizedScope.slice(0, -1) ||
    target.pathname.startsWith(normalizedScope);
  if (!withinScope) {
    return { action: "block", reason: "outside-shell-scope" };
  }

  if (hasCachedResponse === true) {
    return { action: "cache", reason: "cached-local-response" };
  }

  if (request.mode === "navigate") {
    return { action: "fallback", reason: "cached-shell-navigation" };
  }

  return { action: "miss", reason: "not-in-local-cache" };
}
