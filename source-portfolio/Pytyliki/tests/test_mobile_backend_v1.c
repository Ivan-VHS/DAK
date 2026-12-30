#include "mobile_backend_v1.h"
#include <assert.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>
int main(void) {
    uint64_t required=0u; char small[1]={'x'}; char *json;
    assert(pytyliki_mobile_backend_abi_v1()==PYTYLIKI_MOBILE_BACKEND_ABI_V1);
    assert(pytyliki_mobile_device_snapshot_json_v1(small,sizeof small,&required)
           ==PYTYLIKI_ABI_BUFFER_TOO_SMALL);
    assert(small[0]=='\0' && required>1u);
    json=(char *)malloc((size_t)required); assert(json!=NULL);
    assert(pytyliki_mobile_device_snapshot_json_v1(json,required,&required)
           ==PYTYLIKI_ABI_OK);
    assert(strstr(json,"\"schema\":\"pytyliki.mobile.device.v1\"")!=NULL);
    assert(strstr(json,"\"cpu_count\":")!=NULL);
    assert(strstr(json,"\"evidence\":")!=NULL);
    free(json);
    assert(pytyliki_mobile_device_snapshot_json_v1(NULL,0u,&required)
           ==PYTYLIKI_ABI_BUFFER_TOO_SMALL);
    assert(pytyliki_mobile_device_snapshot_json_v1(NULL,1u,NULL)
           ==PYTYLIKI_ABI_INVALID_ARGUMENT);
    return 0;
}
