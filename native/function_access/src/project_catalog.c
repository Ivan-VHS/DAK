#include "ivh/function_access.h"

const fa_item fa_project_items[] = {
    {"mora-shell", "Mora desktop shell", "Desktop", FA_STATUS_PARTIAL, FA_ROUTE_GUI, "ecosystem/mora/index.html → app.js", "Browser shell is not a kernel compositor; browser panels must not claim host privileges."},
    {"application-registry", "Unified app registry", "Desktop", FA_STATUS_PARTIAL, FA_ROUTE_C_API, "mora/apps.json + desktop-native/src/application_catalog.cpp", "Current registry is cross-checked against separate browser and native launch tables."},
    {"native-app-launch", "Allowlisted application launch", "Desktop", FA_STATUS_PARTIAL, FA_ROUTE_GUI, "desktop-native/src/application_launcher.cpp", "No shell command execution; native target and user approval are required."},
    {"duckboot", "Duck boot and ELF services", "Boot", FA_STATUS_C_NATIVE, FA_ROUTE_C_API, "duckboot/ and foundation/", "Boot and ABI leaf libraries are C; they are not a complete user desktop."},
    {"desktop-ipc", "Desktop IPC contract", "Desktop", FA_STATUS_C_NATIVE, FA_ROUTE_C_API, "foundation/desktop_ipc.c", "IPC contract does not imply every app panel has an attached handler."},
    {"reaper-workbench", "Reaper workbench", "Developer tools", FA_STATUS_HOST_ONLY, FA_ROUTE_GUI, "Reaper Studio entry point", "Current Studio host is not yet a C-native desktop shell."},
    {"pytyliki-workbench", "Pytyliki workbench", "Developer tools", FA_STATUS_C_NATIVE, FA_ROUTE_GUI, "Pytyliki native Win32 GUI", "Windows-native C GUI; platform and build availability apply."},
    {"oplague-workbench", "OPlague workbench", "System", FA_STATUS_HOST_ONLY, FA_ROUTE_GUI, "oplague_app.py", "Current application shell is not C; C migration remains outstanding."},
    {"ventusample-workbench", "VentuSample workbench", "Audio", FA_STATUS_HOST_ONLY, FA_ROUTE_GUI, "VentuSample Qt desktop", "The desktop host is C++; C DSP leaf modules do not make the full GUI C-native."},
    {"kaskad-workbench", "Kaskad research workbench", "Research", FA_STATUS_PLANNED, FA_ROUTE_DOCUMENTATION, "Kaskad source corpus", "No native C workbench is currently shipped."},
    {"newsroom", "Вечерний курьер", "Information", FA_STATUS_HOST_ONLY, FA_ROUTE_GUI, "desktop/newsroom + native/services", "The local feed service is Python and the browser front end is not C."},
    {"sentinel", "Sentinel capability preferences", "Security", FA_STATUS_PARTIAL, FA_ROUTE_GUI, "Mora Sentinel panel", "Stored preferences are not OS-enforced process permissions."},
    {"restore", "Mora Restore checkpoints", "Recovery", FA_STATUS_PARTIAL, FA_ROUTE_GUI, "Mora local recovery panel", "Browser settings snapshots are not atomic OS image updates."},
    {"app-sector-validate", "Validate DAK application-sector contract", "Desktop ABI", FA_STATUS_C_NATIVE, FA_ROUTE_C_API, "foundation/app_sector.c", "Request: app_id|sector_id|kind|flags|offset|length|alignment|permissions|digest_hex_64|generation|image_bytes. Validates required metadata and one bounded descriptor; does not write an image."},
    {"native-function-access", "C function access registry", "Developer tools", FA_STATUS_C_NATIVE, FA_ROUTE_C_API, "native/function_access", "Native C actions are connected only where a backend is implemented; kernel IPC and OS app launch remain separate services."}
};

const size_t fa_project_item_count = sizeof(fa_project_items) / sizeof(fa_project_items[0]);
