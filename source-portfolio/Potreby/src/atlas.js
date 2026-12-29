import { PotrebyAssetError } from "./errors.js";

const isFinitePositive = (value) => Number.isFinite(value) && value > 0;

export function validateAtlasManifest(manifest) {
  const errors = [];

  if (!manifest || typeof manifest !== "object") {
    return ["Manifest must be an object."];
  }

  if (manifest.schemaVersion !== 1) {
    errors.push("schemaVersion must be 1.");
  }

  if (!manifest.image || typeof manifest.image !== "string") {
    errors.push("image must be a non-empty asset path.");
  }

  if (!Number.isInteger(manifest.width) || !isFinitePositive(manifest.width)) {
    errors.push("width must be a positive integer.");
  }

  if (!Number.isInteger(manifest.height) || !isFinitePositive(manifest.height)) {
    errors.push("height must be a positive integer.");
  }

  if (!manifest.frames || typeof manifest.frames !== "object" || Array.isArray(manifest.frames)) {
    errors.push("frames must be an object keyed by frame id.");
  }

  if (!Array.isArray(manifest.characters)) {
    errors.push("characters must be an array.");
  }

  if (errors.length) return errors;

  const knownFrameIds = new Set(Object.keys(manifest.frames));
  const characterIds = new Set();

  for (const character of manifest.characters) {
    if (!character || typeof character.id !== "string" || !character.id.trim()) {
      errors.push("Every character needs a non-empty id.");
      continue;
    }

    if (characterIds.has(character.id)) {
      errors.push(`Duplicate character id: ${character.id}.`);
    }
    characterIds.add(character.id);

    if (!character.animations || typeof character.animations !== "object") {
      errors.push(`${character.id}: animations must be an object.`);
      continue;
    }

    for (const [animationId, animation] of Object.entries(character.animations)) {
      if (!animation || !Array.isArray(animation.frames) || animation.frames.length === 0) {
        errors.push(`${character.id}/${animationId}: frames must contain at least one frame id.`);
        continue;
      }

      if (!isFinitePositive(animation.fps)) {
        errors.push(`${character.id}/${animationId}: fps must be a positive number.`);
      }

      for (const frameId of animation.frames) {
        if (!knownFrameIds.has(frameId)) {
          errors.push(`${character.id}/${animationId}: unknown frame id '${frameId}'.`);
        }
      }
    }
  }

  for (const [frameId, frame] of Object.entries(manifest.frames)) {
    if (!frame || ![frame.x, frame.y, frame.w, frame.h].every(Number.isFinite)) {
      errors.push(`${frameId}: x, y, w and h must be finite numbers.`);
      continue;
    }

    if (frame.x < 0 || frame.y < 0 || !isFinitePositive(frame.w) || !isFinitePositive(frame.h)) {
      errors.push(`${frameId}: rectangle coordinates and dimensions are invalid.`);
    }

    if (frame.x + frame.w > manifest.width || frame.y + frame.h > manifest.height) {
      errors.push(`${frameId}: rectangle exceeds atlas bounds (${manifest.width}x${manifest.height}).`);
    }

    if (frame.pivotX !== undefined && !Number.isFinite(frame.pivotX)) {
      errors.push(`${frameId}: pivotX must be finite when provided.`);
    }
    if (frame.pivotY !== undefined && !Number.isFinite(frame.pivotY)) {
      errors.push(`${frameId}: pivotY must be finite when provided.`);
    }
  }

  return errors;
}

export class SpriteAtlas {
  constructor({ manifest, image }) {
    const errors = validateAtlasManifest(manifest);
    if (errors.length) {
      throw new PotrebyAssetError("Atlas manifest is invalid.", { errors });
    }
    if (!image) {
      throw new PotrebyAssetError("Atlas image is required.");
    }

    const imageWidth = image.naturalWidth || image.width;
    const imageHeight = image.naturalHeight || image.height;
    if (imageWidth && imageWidth !== manifest.width) {
      throw new PotrebyAssetError("Atlas image width does not match manifest.", {
        expected: manifest.width,
        actual: imageWidth
      });
    }
    if (imageHeight && imageHeight !== manifest.height) {
      throw new PotrebyAssetError("Atlas image height does not match manifest.", {
        expected: manifest.height,
        actual: imageHeight
      });
    }

    this.manifest = manifest;
    this.image = image;
    this.characters = new Map(manifest.characters.map((entry) => [entry.id, entry]));
  }

  getCharacter(characterId) {
    const character = this.characters.get(characterId);
    if (!character) {
      throw new PotrebyAssetError(`Unknown character '${characterId}'.`, { characterId });
    }
    return character;
  }

  getAnimation(characterId, animationId) {
    const character = this.getCharacter(characterId);
    const animation = character.animations[animationId];
    if (!animation) {
      throw new PotrebyAssetError(`Unknown animation '${animationId}' for '${characterId}'.`, {
        characterId,
        animationId
      });
    }
    return animation;
  }

  drawFrame(ctx, frameId, x, y, options = {}) {
    const frame = this.manifest.frames[frameId];
    if (!frame) {
      throw new PotrebyAssetError(`Unknown frame '${frameId}'.`, { frameId });
    }

    const scaleX = options.scaleX ?? options.scale ?? 1;
    const scaleY = options.scaleY ?? options.scale ?? 1;
    const flipX = Boolean(options.flipX);
    const destinationWidth = (options.width ?? frame.w) * Math.abs(scaleX);
    const destinationHeight = (options.height ?? frame.h) * Math.abs(scaleY);
    const pivotX = frame.pivotX ?? 0.5;
    const pivotY = frame.pivotY ?? 1;

    ctx.save();
    ctx.translate(x, y);
    ctx.scale(flipX ? -1 : 1, 1);
    ctx.scale(scaleX, scaleY);
    ctx.drawImage(
      this.image,
      frame.x,
      frame.y,
      frame.w,
      frame.h,
      -pivotX * (options.width ?? frame.w),
      -pivotY * (options.height ?? frame.h),
      options.width ?? frame.w,
      options.height ?? frame.h
    );
    ctx.restore();

    return { width: destinationWidth, height: destinationHeight };
  }

  static async load({ manifestUrl, imageFactory = () => new Image(), fetchImpl = globalThis.fetch }) {
    if (typeof fetchImpl !== "function") {
      throw new PotrebyAssetError("fetch is not available; provide fetchImpl.");
    }

    const response = await fetchImpl(manifestUrl);
    if (!response.ok) {
      throw new PotrebyAssetError(`Failed to load atlas manifest (${response.status}).`, {
        manifestUrl,
        status: response.status
      });
    }

    const manifest = await response.json();
    const manifestUrlObject = new URL(manifestUrl, globalThis.location?.href ?? "http://localhost/");
    const imageUrl = new URL(manifest.image, manifestUrlObject).href;
    const image = imageFactory();

    await new Promise((resolve, reject) => {
      image.onload = resolve;
      image.onerror = () => reject(new PotrebyAssetError("Failed to load atlas image.", { imageUrl }));
      image.src = imageUrl;
    });

    return new SpriteAtlas({ manifest, image });
  }
}
