# DAK Game Sprite Import v1

**Contract:** `dak.game-sprite-import/v1`  
**Owner:** DAK  
**Implementation:** C17 user-space asset importer  
**Public API:** `include/dak/game/sprite_import.h`  
**Source:** `src/game_sprite_import.c`  
**Tests:** `tests/test_game_sprite_import.c`

## Purpose

The importer connects image files and decoded RGBA data to the existing DAK asset registry and render catalog. It is deliberately a user-space operation: the importer allocates and decodes image buffers, asks a platform texture provider to create a resident texture-array layer, registers the stable asset identity with the generation-safe asset registry, and publishes a render frame/page record.

It does not run in the kernel or in the render hot path.

## Supported source formats

| Format | Support | Details |
|---|---|---|
| BMP | Built in | 24-bit `BI_RGB`, bottom-up or top-down |
| TGA | Built in | 24/32-bit true-colour, uncompressed and RLE |
| PNG | Optional system codec | Enabled when CMake finds libpng |
| WebP | Optional system codec | Enabled when CMake finds libwebp through pkg-config |
| JPEG, GIF, indexed BMP/TGA | Not supported | Rejected as unsupported format |

The host may query build/runtime capabilities separately; format support must not be inferred from a filename extension. Decode entry points inspect the encoded bytes.

## Import limits

| Resource | Limit |
|---|---:|
| Encoded file or memory input | 64 MiB |
| Maximum dimension | 4096 × 4096 |
| Maximum decoded image | 16,777,216 pixels / 64 MiB RGBA |
| Maximum import batch | 128 images |
| Maximum decoded batch payload | 256 MiB |
| Render frame/page storage | Caller-provided bounded arrays |
| Asset registry | Caller-provided bounded slots |

The caller owns registry slots, frame/page arrays and platform GPU resources. The importer owns only temporary decode/premultiplication buffers. All image dimensions and byte arithmetic are checked before allocation or copy.

## Runtime path

1. A host file picker or asset pipeline selects a file; the kernel is not asked to open arbitrary game-asset paths.
2. `dak_game_sprite_decode_memory()` or `dak_game_sprite_import_file()` decodes the input to straight-alpha RGBA8. `dak_game_sprite_decoded_image_free()` releases decoded buffers.
3. The importer copies the pixels into a bounded batch, premultiplies RGB by alpha and computes a deterministic FNV-1a 64-bit content fingerprint.
4. The importer registers each asset identity/version with `DakGameAssetRegistry`, requests a load token, calls the platform texture provider and completes the asset lifecycle.
5. A sorted `DakGameRenderFrame` and `DakGameRenderPage` record is prepared. The complete catalog is validated before metadata is published.
6. At a frame boundary, the host obtains a `DakGameRenderCatalog` snapshot with `dak_game_sprite_importer_catalog()`.
7. The existing `dak_game_render_build_frame()` resolves asset IDs and emits sorted sprite instances/batches. The platform renderer consumes those batches.

The importer is transactional for catalog/registry publication: if a batch upload or catalog validation fails, previously uploaded layers are released and registered assets are failed/unregistered. If the platform provider cannot release a partially created resource after returning an error, that provider must clean its own partial allocation before returning.

## Platform texture provider

The platform host supplies two callbacks:

- `upload_rgba8` accepts premultiplied RGBA8 and returns a non-zero texture-array set ID, layer and mip count. The returned layer must already be resident and addressable by the render backend.
- `destroy_rgba8` releases exactly the texture-array layer returned by the upload callback.

A provider must enforce the render catalog's texture-array compatibility rules: layers in one set share dimensions, mip count, alpha mode and pixel format; layer identity is unique within the set. The importer declares imported pages as premultiplied RGBA8. It does not guess or fake GPU residency.

**The importer now connects asset ingestion to the existing CPU render-packet builder, but it is not a Vulkan/Direct3D renderer.** A host still has to implement these callbacks against its actual graphics device and submit `DakGameRenderBatch` records. No direct GPU upload or on-screen presentation is claimed by this import contract alone.

## Reaper Sprite Forge hand-off

Reaper's `reaper_sprite_forge_batch()` produces decoded, straight-alpha RGBA8 output buffers. The host can pass each output directly to `dak_game_sprite_import_rgba8()`:

```c
DakGameSpritePixelsView sprite = {
    .asset_id = stable_asset_id,
    .version = asset_version,
    .width = forged.width,
    .height = forged.height,
    .stride_bytes = forged.stride_bytes,
    .rgba = forged.rgba
};

DakGameSpriteImportResult imported;
DakGameSpriteImportStatus status =
    dak_game_sprite_import_rgba8(&dak_importer, &sprite, &imported);
```

After successful registration, use `imported.asset_id` to construct the existing Reaper `sprite.set` command. The output is already decoded, so this path does not encode and decode the image again. The host keeps the Reaper style-profile provenance with its project/asset manifest.

## Safe lifecycle

- The importer is initialized with a valid DAK asset registry, caller-owned catalog arrays, a non-zero first page ID and both texture callbacks.
- Import/upload/catalog mutation must happen outside `dak_game_render_build_frame()`. Publish the updated catalog only at a frame boundary.
- Asset removal is rejected while a live asset reference exists or a reload is pending.
- The registry prevents stale handles from referring to a recycled slot.
- Decoder errors, unsupported formats, size/capacity failures, registry failures and upload failures are distinct return statuses.
- No encoded source or decoded pixel buffer is implicitly persisted to disk by the importer.

## Build and verification

CMake builds `dak_game_engine` with its asset, animation and render modules, then builds `dak_game_sprite_import` above that library. BMP/TGA decode support has no additional dependency. PNG and WebP are compiled in when libpng/libwebp are present; the DAK game workflow installs both on Ubuntu before configuring CMake.

Focused CTest: `dak-game-sprite-import`  
Sanitizers: AddressSanitizer and UndefinedBehaviorSanitizer through the existing DAK game-engine workflow.

The texture callbacks are host-provided. A passing importer test proves CPU decoding, asset lifecycle, catalog integration and callback sequencing—not GPU driver upload, swapchain creation or a real displayed frame.
