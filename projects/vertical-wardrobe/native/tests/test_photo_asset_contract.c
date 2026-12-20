#include "photo_asset_contract.h"
#include <assert.h>
#include <stddef.h>
int main(void) {
    const vws_photo_asset photo={1048576u,1200u,1800u,VWS_IMAGE_JPEG};
    const vws_photo_asset garment={262144u,800u,900u,VWS_IMAGE_PNG};
    const vws_photo_asset empty={0u,1200u,1800u,VWS_IMAGE_JPEG};
    const vws_photo_asset huge={VWS_PHOTO_MAX_BYTES+1u,1200u,1800u,VWS_IMAGE_JPEG};
    const vws_photo_asset tiny={1024u,320u,480u,VWS_IMAGE_PNG};
    const vws_photo_asset bad={1024u,1200u,1800u,(vws_image_format)99};
    const vws_photo_asset wide={1024u,VWS_IMAGE_MAX_SIDE+1u,1800u,VWS_IMAGE_WEBP};
    const vws_photo_asset big_garment={VWS_GARMENT_MAX_BYTES+1u,800u,900u,VWS_IMAGE_PNG};
    assert(vws_validate_photo_asset(&photo)==VWS_ASSET_OK);
    assert(vws_validate_garment_asset(&garment)==VWS_ASSET_OK);
    assert(vws_validate_photo_asset(NULL)==VWS_ASSET_NULL_DESCRIPTOR);
    assert(vws_validate_photo_asset(&empty)==VWS_ASSET_EMPTY);
    assert(vws_validate_photo_asset(&huge)==VWS_ASSET_TOO_LARGE);
    assert(vws_validate_photo_asset(&tiny)==VWS_ASSET_DIMENSIONS_TOO_SMALL);
    assert(vws_validate_photo_asset(&bad)==VWS_ASSET_UNSUPPORTED_FORMAT);
    assert(vws_validate_photo_asset(&wide)==VWS_ASSET_DIMENSIONS_TOO_LARGE);
    assert(vws_validate_garment_asset(&big_garment)==VWS_ASSET_TOO_LARGE);
    return 0;
}
