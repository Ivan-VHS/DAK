# Shared source layer

This directory is the canonical home for source modules intentionally shared by DAK OS and DAK Anthem.

A module may be added here only after its public contract, owner, compatibility policy, error model and independent tests are defined. Keep this layer architecture-neutral: no desktop shell, mobile shell, vendor HAL, boot implementation, device-specific driver or product release logic.

The initial directory is deliberately small. Existing cross-product dependencies still under legacy product paths are listed in [the product boundary contract](../../products/shared/contracts/product-boundary.v1.json); they are not silently treated as clean shared modules.
