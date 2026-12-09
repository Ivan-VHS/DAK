#include "vhs_polyglot.h"
#include <stddef.h>
#include <stdio.h>
#define CHECK(x) do { if (!(x)) { (void)fprintf(stderr, "failed: %s:%d: %s\n", __FILE__, __LINE__, #x); return 1; } } while (0)
int main(void) {
  const char id[] = "vhs.polyglot.c-smoke", version[] = "1.0.0";
  vhs_polyglot_module_v1 m = {1u, (uint32_t)sizeof(vhs_polyglot_module_v1), id, version, UINT64_C(0)};
  CHECK(vhs_polyglot_abi_version() == 1u);
  CHECK(vhs_polyglot_validate_module_v1(&m) == VHS_POLYGLOT_OK);
  CHECK(vhs_polyglot_validate_module_v1(NULL) == VHS_POLYGLOT_E_NULL_ARGUMENT);
  m.abi_version = 2u; CHECK(vhs_polyglot_validate_module_v1(&m) == VHS_POLYGLOT_E_ABI_MISMATCH);
  m.abi_version = 1u; m.struct_size = (uint32_t)offsetof(vhs_polyglot_module_v1, capabilities);
  CHECK(vhs_polyglot_validate_module_v1(&m) == VHS_POLYGLOT_E_STRUCT_TOO_SMALL);
  m.struct_size = (uint32_t)sizeof(vhs_polyglot_module_v1); m.module_id_utf8 = "";
  CHECK(vhs_polyglot_validate_module_v1(&m) == VHS_POLYGLOT_E_EMPTY_MODULE_ID);
  m.module_id_utf8 = id; m.module_version_utf8 = "";
  CHECK(vhs_polyglot_validate_module_v1(&m) == VHS_POLYGLOT_E_EMPTY_MODULE_VERSION);
  CHECK(vhs_polyglot_status_name(0)[0] == 'o');
  CHECK(vhs_polyglot_status_name((vhs_polyglot_status)999)[0] == 'u');
  return 0;
}
