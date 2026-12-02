"""DuckOS desktop runtime contracts."""

from .service import DesktopService, StartupManager, audit_desktop, host_snapshot, move_desktop_items_to_inbox
from .reaper import ReaperIntegrationError, ReaperWorkbench
from .native_apps import NativeApplicationError, NativeApplicationHub

__all__ = [
    "DesktopService", "StartupManager", "audit_desktop",
    "host_snapshot", "move_desktop_items_to_inbox",
    "ReaperIntegrationError", "ReaperWorkbench",
    "NativeApplicationError", "NativeApplicationHub",
]
