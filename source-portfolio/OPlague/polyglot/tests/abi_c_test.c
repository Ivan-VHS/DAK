#include "vhs_polyglot.h"
#include <stddef.h>
#include <stdio.h>
#define CHECK(x) do { if (!(x)) { (void)fprintf(stderr, "check failed: %s:%d: %s\n", __FILE__, __LINE__, #x); return 1; } } while (0)
int main(void)
{
  const char id[] = "vhs.polyglot.c-smoke";
  const char version[] = "1.0.0";
  vhs_polyglot_module_v1 module = {VHS_POLYGLOT_ABI_VERSION, (uint32_t)sizeof(vhs_polyglot_module_v1), id, version, UINT64_C(0)};
  CHECK(vhs_polyglot_abi_version() == 1u);
  CHECK(vhs_polyglot_validate_module_v1(&module) == VHS_POLYGLOT_OK);
  CHECK(vhs_polyglot_validate_module_v1(NULL) == VHS_POLYGLOT_E_NULL_ARGUMENT);
  module.abi_version = 2u;
  CHECK(vhs_polyglot_validate_module_v1(&module) == VHS_POLYGLOT_E_ABI_MISMATCH);
  module.abi_version = 1u;
  module.struct_size = (uint32_t)offsetof(vhs_polyglot_module_v1, capabilities);
  CHECK(vhs_polyglot_validate_module_v1(&module) == VHS_POLYGLOT_E_STRUCT_TOO_SMALL);
  module.struct_size = (uint32_t)sizeof(vhs_polyglot_module_v1);
  module.module_id_utf8 = "";
  CHECK(vhs_polyglot_validate_module_v1(&module) == VHS_POLYGLOT_E_EMPTY_MODULE_ID);
  module.module_id_utf8 = id; module.module_version_utf8 = "";
  CHECK(vhs_polyglot_validate_module_v1(&module) == VHS_POLYGLOT_E_EMPTY_MODULE_VERSION);
  CHECK(vhs_polyglot_status_name(VHS_POLYGLOT_OK)[0] == 'o');
  CHECK(vhs_polyglot_status_name((vhs_polyglot_status)999)[0] == 'u');
  return 0;
}
