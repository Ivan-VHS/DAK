export class PotrebyAssetError extends Error {
  constructor(message, details = {}) {
    super(message);
    this.name = "PotrebyAssetError";
    this.details = details;
  }
}

export class PotrebyStateError extends Error {
  constructor(message, details = {}) {
    super(message);
    this.name = "PotrebyStateError";
    this.details = details;
  }
}
