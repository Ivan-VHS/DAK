/** Wire-level TypeScript types for user-space Duck IPC adapters.
 * These types do not grant authority. Native services validate every request.
 */

export const DUCK_PLATFORM_ABI_VERSION = 2 as const;

export type DuckModuleFlags = "hosted" | "freestanding";

export interface DuckModuleDescriptorV2 {
  readonly abiVersion: typeof DUCK_PLATFORM_ABI_VERSION;
  readonly moduleId: string;
  readonly moduleVersion: string;
  readonly requiredCapabilities: bigint;
  readonly optionalCapabilities: bigint;
  readonly flags: DuckModuleFlags;
}

export type DuckPlatformEventV2 =
  | { readonly kind: "device"; readonly sequence: bigint; readonly timestampNs: bigint; readonly actorId: bigint; readonly objectId: bigint; readonly payload: Uint8Array }
  | { readonly kind: "display"; readonly sequence: bigint; readonly timestampNs: bigint; readonly actorId: bigint; readonly objectId: bigint; readonly payload: Uint8Array }
  | { readonly kind: "input"; readonly sequence: bigint; readonly timestampNs: bigint; readonly actorId: bigint; readonly objectId: bigint; readonly payload: Uint8Array }
  | { readonly kind: "window"; readonly sequence: bigint; readonly timestampNs: bigint; readonly actorId: bigint; readonly objectId: bigint; readonly payload: Uint8Array }
  | { readonly kind: "service"; readonly sequence: bigint; readonly timestampNs: bigint; readonly actorId: bigint; readonly objectId: bigint; readonly payload: Uint8Array };

const MODULE_ID = /^[A-Za-z0-9][A-Za-z0-9._-]{0,127}$/;
const MODULE_VERSION = /^[A-Za-z0-9][A-Za-z0-9.+-]{0,63}$/;
const MAX_EVENT_BYTES = 1024 * 1024;

export function validateModuleDescriptor(value: DuckModuleDescriptorV2): string[] {
  const errors: string[] = [];
  if (value.abiVersion !== DUCK_PLATFORM_ABI_VERSION) errors.push("abi-version");
  if (!MODULE_ID.test(value.moduleId)) errors.push("module-id");
  if (!MODULE_VERSION.test(value.moduleVersion)) errors.push("module-version");
  const maxMask = (1n << 64n) - 1n;
  if (value.requiredCapabilities < 0n || value.requiredCapabilities > maxMask) errors.push("required-capability-range");
  if (value.optionalCapabilities < 0n || value.optionalCapabilities > maxMask) errors.push("optional-capability-range");
  if ((value.requiredCapabilities & value.optionalCapabilities) !== 0n) errors.push("capability-overlap");
  if (value.flags !== "hosted" && value.flags !== "freestanding") errors.push("module-flags");
  return errors;
}

export function validateEvent(event: DuckPlatformEventV2): string[] {
  const errors: string[] = [];
  if (event.sequence <= 0n) errors.push("sequence");
  if (event.timestampNs <= 0n) errors.push("timestamp");
  const maxId = (1n << 64n) - 1n;
  if (event.actorId < 0n || event.actorId > maxId) errors.push("actor-id");
  if (event.objectId < 0n || event.objectId > maxId) errors.push("object-id");
  if (event.payload.byteLength > MAX_EVENT_BYTES) errors.push("payload-limit");
  return errors;
}
