from __future__ import annotations

import ctypes
import ctypes.util
import json
import logging
import os
import secrets
import shutil
import subprocess
import sys
import threading
import time
from pathlib import Path
from typing import Any

LOG = logging.getLogger(__name__)


def _initialize_x11_threads() -> None:
    """Enable Xlib's thread safety before Tk creates its first X connection."""
    if not sys.platform.startswith("linux"):
        return
    try:
        name = ctypes.util.find_library("X11")
        if name:
            library = ctypes.CDLL(name)
            init_threads = getattr(library, "XInitThreads", None)
            if init_threads is not None and not init_threads():
                LOG.debug("XInitThreads reported that Xlib threading was already initialized")
    except Exception:
        LOG.debug("Xlib thread initialization is unavailable", exc_info=True)


# noi.app imports this module before constructing Tk's native root window.
_initialize_x11_threads()

REMOTE_PREFIXES = ("http://", "https://", "rtsp://", "rtmp://", "udp://", "tcp://")


def _application_roots() -> list[Path]:
    roots: list[Path] = []
    override = os.environ.get("NOI_FFMPEG_DIR")
    if override:
        roots.append(Path(override).expanduser())
    meipass = getattr(sys, "_MEIPASS", None)
    if meipass:
        roots.append(Path(meipass))
    executable_dir = Path(sys.executable).resolve().parent
    roots.extend((executable_dir, executable_dir / "bin", executable_dir / "ffmpeg", executable_dir.parent / "Resources" / "bin"))
    module_dir = Path(__file__).resolve().parent
    roots.extend((module_dir / "bin", module_dir.parent / "bin"))
    unique: list[Path] = []
    seen: set[str] = set()
    for root in roots:
        marker = str(root)
        if marker not in seen:
            seen.add(marker)
            unique.append(root)
    return unique


def find_ffplay() -> str | None:
    """Find the FFmpeg SDL player, preferring a private application bundle."""
    executable = "ffplay.exe" if os.name == "nt" else "ffplay"
    for root in _application_roots():
        candidate = root / executable
        if candidate.is_file():
            return str(candidate)
    return shutil.which(executable)


def find_ffmpeg() -> str | None:
    executable = "ffmpeg.exe" if os.name == "nt" else "ffmpeg"
    for root in _application_roots():
        candidate = root / executable
        if candidate.is_file():
            return str(candidate)
    return shutil.which(executable)


def find_ffprobe() -> str | None:
    executable = "ffprobe.exe" if os.name == "nt" else "ffprobe"
    for root in _application_roots():
        candidate = root / executable
        if candidate.is_file():
            return str(candidate)
    return shutil.which(executable)


def _filter_text(value: Any) -> str:
    """Convert the old lavfi wrapper to FFmpeg's native filter-graph syntax."""
    text = str(value or "").strip()
    if text.startswith("lavfi=[") and text.endswith("]"):
        return text[7:-1]
    return text


def _probe_media(path: str, ffprobe: str | None) -> tuple[float, list[dict[str, Any]]]:
    if not ffprobe:
        return 0.0, []
    try:
        result = subprocess.run(
            [ffprobe, "-v", "error", "-show_format", "-show_streams", "-of", "json", path],
            capture_output=True,
            text=True,
            timeout=12,
            check=False,
        )
        if result.returncode != 0:
            return 0.0, []
        payload = json.loads(result.stdout or "{}")
        duration = float((payload.get("format") or {}).get("duration") or 0.0)
        tracks: list[dict[str, Any]] = []
        for stream in payload.get("streams", []):
            kind = stream.get("codec_type")
            if kind not in {"video", "audio", "subtitle"}:
                continue
            tags = stream.get("tags") or {}
            tracks.append(
                {
                    "id": stream.get("index"),
                    "type": "sub" if kind == "subtitle" else kind,
                    "lang": tags.get("language") or "und",
                    "title": tags.get("title") or stream.get("codec_name") or f"Track {stream.get('index')}",
                    "codec": stream.get("codec_name", "—"),
                    "default": bool((stream.get("disposition") or {}).get("default", 0)),
                }
            )
        return max(0.0, duration), tracks
    except (OSError, subprocess.SubprocessError, ValueError, json.JSONDecodeError):
        LOG.debug("Could not probe %s", path, exc_info=True)
        return 0.0, []


class _XKeyEvent(ctypes.Structure):
    _fields_ = [
        ("type", ctypes.c_int),
        ("serial", ctypes.c_ulong),
        ("send_event", ctypes.c_int),
        ("display", ctypes.c_void_p),
        ("window", ctypes.c_ulong),
        ("root", ctypes.c_ulong),
        ("subwindow", ctypes.c_ulong),
        ("time", ctypes.c_ulong),
        ("x", ctypes.c_int),
        ("y", ctypes.c_int),
        ("x_root", ctypes.c_int),
        ("y_root", ctypes.c_int),
        ("state", ctypes.c_uint),
        ("keycode", ctypes.c_uint),
        ("same_screen", ctypes.c_int),
    ]


class _XEvent(ctypes.Union):
    _fields_ = [("xkey", _XKeyEvent), ("pad", ctypes.c_long * 24)]


class _XErrorEvent(ctypes.Structure):
    _fields_ = [
        ("type", ctypes.c_int),
        ("display", ctypes.c_void_p),
        ("resourceid", ctypes.c_ulong),
        ("serial", ctypes.c_ulong),
        ("error_code", ctypes.c_ubyte),
        ("request_code", ctypes.c_ubyte),
        ("minor_code", ctypes.c_ubyte),
    ]


_XErrorHandler = ctypes.CFUNCTYPE(ctypes.c_int, ctypes.c_void_p, ctypes.POINTER(_XErrorEvent))


class _X11Embed:
    """Embed an SDL/FFplay X11 window into a Tk native child window."""

    KEY_SYMBOLS = {
        "space": 0x20,
        "9": 0x39,
        "0": 0x30,
        "m": 0x6D,
        "f": 0x66,
        "s": 0x73,
        "q": 0x71,
        "c": 0x63,
        "v": 0x76,
        "t": 0x74,
        "left": 0xFF51,
        "up": 0xFF52,
        "right": 0xFF53,
        "down": 0xFF54,
        "pageup": 0xFF55,
        "pagedown": 0xFF56,
    }

    def __init__(self) -> None:
        library = ctypes.util.find_library("X11")
        if not library:
            raise RuntimeError("X11 client library is unavailable")
        self.x11 = ctypes.CDLL(library)
        # Install a handler because windows may disappear between XQueryTree and
        # XFetchName while SDL is creating/replacing its native surface. The stock
        # Xlib handler terminates the whole process on BadWindow.
        def handle_x_error(_display, event_ptr):
            event = event_ptr.contents
            if event.error_code not in (3, 8, 9):  # BadWindow, BadMatch, BadDrawable
                LOG.debug("X11 error %d on request %d", event.error_code, event.request_code)
            return 0

        self._x_error_callback = _XErrorHandler(handle_x_error)
        self.x11.XSetErrorHandler.argtypes = [ctypes.c_void_p]
        self.x11.XSetErrorHandler.restype = ctypes.c_void_p
        self._previous_error_handler = self.x11.XSetErrorHandler(
            ctypes.cast(self._x_error_callback, ctypes.c_void_p)
        )
        self.x11.XSync.argtypes = [ctypes.c_void_p, ctypes.c_int]
        self.x11.XOpenDisplay.argtypes = [ctypes.c_char_p]
        self.x11.XOpenDisplay.restype = ctypes.c_void_p
        self.display = self.x11.XOpenDisplay(None)
        if not self.display:
            raise RuntimeError("Could not open the X11 display")
        self.x11.XDefaultRootWindow.argtypes = [ctypes.c_void_p]
        self.x11.XDefaultRootWindow.restype = ctypes.c_ulong
        self.x11.XQueryTree.argtypes = [
            ctypes.c_void_p,
            ctypes.c_ulong,
            ctypes.POINTER(ctypes.c_ulong),
            ctypes.POINTER(ctypes.c_ulong),
            ctypes.POINTER(ctypes.POINTER(ctypes.c_ulong)),
            ctypes.POINTER(ctypes.c_uint),
        ]
        self.x11.XFetchName.argtypes = [ctypes.c_void_p, ctypes.c_ulong, ctypes.POINTER(ctypes.c_void_p)]
        self.x11.XFetchName.restype = ctypes.c_int
        self.x11.XFree.argtypes = [ctypes.c_void_p]
        self.x11.XReparentWindow.argtypes = [ctypes.c_void_p, ctypes.c_ulong, ctypes.c_ulong, ctypes.c_int, ctypes.c_int]
        self.x11.XMoveResizeWindow.argtypes = [ctypes.c_void_p, ctypes.c_ulong, ctypes.c_int, ctypes.c_int, ctypes.c_uint, ctypes.c_uint]
        self.x11.XMapRaised.argtypes = [ctypes.c_void_p, ctypes.c_ulong]
        self.x11.XSetWindowBorderWidth.argtypes = [ctypes.c_void_p, ctypes.c_ulong, ctypes.c_uint]
        self.x11.XKeysymToKeycode.argtypes = [ctypes.c_void_p, ctypes.c_ulong]
        self.x11.XKeysymToKeycode.restype = ctypes.c_uint
        self.x11.XSendEvent.argtypes = [ctypes.c_void_p, ctypes.c_ulong, ctypes.c_int, ctypes.c_long, ctypes.POINTER(_XEvent)]
        self.x11.XFlush.argtypes = [ctypes.c_void_p]
        self.root_window = self.x11.XDefaultRootWindow(self.display)
        self.child_window: int | None = None

    def _window_name(self, window: int) -> str:
        raw = ctypes.c_void_p()
        if not self.x11.XFetchName(self.display, window, ctypes.byref(raw)) or not raw.value:
            return ""
        try:
            return ctypes.string_at(raw.value).decode("utf-8", errors="replace")
        finally:
            self.x11.XFree(raw)

    def _find_window(self, parent: int, title: str, depth: int = 0) -> int | None:
        if depth > 12:
            return None
        root = ctypes.c_ulong()
        parent_out = ctypes.c_ulong()
        children = ctypes.POINTER(ctypes.c_ulong)()
        count = ctypes.c_uint()
        if not self.x11.XQueryTree(
            self.display, parent, ctypes.byref(root), ctypes.byref(parent_out), ctypes.byref(children), ctypes.byref(count)
        ):
            self.x11.XSync(self.display, 0)
            return None
        try:
            for index in range(count.value):
                child = int(children[index])
                if self._window_name(child) == title:
                    return child
                nested = self._find_window(child, title, depth + 1)
                if nested:
                    return nested
        finally:
            if children:
                self.x11.XFree(children)
        return None

    def attach(self, title: str, parent: int, width: int, height: int, timeout: float = 5.0) -> bool:
        deadline = time.monotonic() + timeout
        while time.monotonic() < deadline:
            window = self._find_window(self.root_window, title)
            if window:
                self.child_window = window
                self.x11.XReparentWindow(self.display, window, parent, 0, 0)
                self.x11.XSetWindowBorderWidth(self.display, window, 0)
                self.resize(width, height)
                self.x11.XMapRaised(self.display, window)
                self.x11.XFlush(self.display)
                return True
            time.sleep(0.04)
        return False

    def resize(self, width: int, height: int) -> None:
        if self.child_window:
            self.x11.XMoveResizeWindow(self.display, self.child_window, 0, 0, max(1, width), max(1, height))
            self.x11.XFlush(self.display)

    def send_key(self, key: str) -> bool:
        if not self.child_window:
            return False
        keysym = self.KEY_SYMBOLS.get(key.lower())
        if keysym is None:
            return False
        keycode = self.x11.XKeysymToKeycode(self.display, keysym)
        if not keycode:
            return False
        for event_type, event_mask in ((2, 1), (3, 2)):
            event = _XEvent()
            event.xkey.type = event_type
            event.xkey.display = self.display
            event.xkey.window = self.child_window
            event.xkey.root = self.root_window
            event.xkey.keycode = keycode
            event.xkey.same_screen = 1
            self.x11.XSendEvent(self.display, self.child_window, 0, event_mask, ctypes.byref(event))
        self.x11.XFlush(self.display)
        return True

    def forget_child(self) -> None:
        self.child_window = None

    def close(self) -> None:
        if self.display:
            # XSetErrorHandler is process-global. Restore the previous callback
            # before this instance (and its ctypes callback object) is released;
            # otherwise Tk may call a dangling function pointer on root.destroy.
            try:
                self.x11.XSetErrorHandler(self._previous_error_handler)
                self.x11.XSync(self.display, 0)
            except Exception:
                LOG.debug("Could not restore the original X11 error handler", exc_info=True)
            self.x11.XCloseDisplay.argtypes = [ctypes.c_void_p]
            self.x11.XCloseDisplay(self.display)
            self.display = None
        self._x_error_callback = None


class _WindowsEmbed:
    KEY_CODES = {
        "space": 0x20,
        "9": 0x39,
        "0": 0x30,
        "m": 0x4D,
        "f": 0x46,
        "s": 0x53,
        "q": 0x51,
        "c": 0x43,
        "v": 0x56,
        "t": 0x54,
        "left": 0x25,
        "up": 0x26,
        "right": 0x27,
        "down": 0x28,
        "pageup": 0x21,
        "pagedown": 0x22,
    }

    def __init__(self) -> None:
        self.user32 = ctypes.WinDLL("user32", use_last_error=True)
        self.user32.FindWindowW.argtypes = [ctypes.c_wchar_p, ctypes.c_wchar_p]
        self.user32.FindWindowW.restype = ctypes.c_void_p
        self.user32.SetParent.argtypes = [ctypes.c_void_p, ctypes.c_void_p]
        self.user32.SetParent.restype = ctypes.c_void_p
        self.user32.SetWindowLongPtrW.argtypes = [ctypes.c_void_p, ctypes.c_int, ctypes.c_ssize_t]
        self.user32.SetWindowLongPtrW.restype = ctypes.c_ssize_t
        self.user32.SetWindowPos.argtypes = [ctypes.c_void_p, ctypes.c_void_p, ctypes.c_int, ctypes.c_int, ctypes.c_int, ctypes.c_int, ctypes.c_uint]
        self.user32.PostMessageW.argtypes = [ctypes.c_void_p, ctypes.c_uint, ctypes.c_size_t, ctypes.c_ssize_t]
        self.window: int | None = None

    def attach(self, title: str, parent: int, width: int, height: int, timeout: float = 5.0) -> bool:
        deadline = time.monotonic() + timeout
        while time.monotonic() < deadline:
            hwnd = self.user32.FindWindowW(None, title)
            if hwnd:
                self.window = int(hwnd)
                self.user32.SetParent(hwnd, ctypes.c_void_p(parent))
                # GWL_STYLE = -16; WS_CHILD | WS_VISIBLE | WS_CLIPSIBLINGS.
                self.user32.SetWindowLongPtrW(hwnd, -16, 0x40000000 | 0x10000000 | 0x04000000)
                self.resize(width, height)
                return True
            time.sleep(0.04)
        return False

    def resize(self, width: int, height: int) -> None:
        if self.window:
            # SWP_NOZORDER | SWP_NOACTIVATE
            # NOZORDER | NOACTIVATE | FRAMECHANGED | SHOWWINDOW
            self.user32.SetWindowPos(self.window, None, 0, 0, max(1, width), max(1, height), 0x0004 | 0x0010 | 0x0020 | 0x0040)

    def send_key(self, key: str) -> bool:
        if not self.window or key.lower() not in self.KEY_CODES:
            return False
        virtual_key = self.KEY_CODES[key.lower()]
        self.user32.PostMessageW(self.window, 0x0100, virtual_key, 1)
        self.user32.PostMessageW(self.window, 0x0101, virtual_key, 0xC0000001)
        return True

    def forget_child(self) -> None:
        self.window = None

    def close(self) -> None:
        self.window = None


class FFmpegPlayer:
    """Noi's playback control plane, backed by FFplay/FFmpeg rather than MPV.

    FFplay owns decoding, audio output, A/V sync and the native video surface.
    Noi embeds that SDL surface into its viewport and owns its lifecycle, queue,
    seek state, filter graph, track catalogue and user-facing controls.
    """

    def __init__(self, video_widget_id: int | None = None, on_event=None) -> None:
        self.video_widget_id = video_widget_id
        self.on_event = on_event
        self.binary: str | None = None
        self.ffprobe = find_ffprobe()
        self.process: subprocess.Popen | None = None
        self.running = False
        self.events: Any = __import__("queue").Queue()
        self.path = ""
        self.duration = 0.0
        self.position = 0.0
        self.volume = 70.0
        self.muted = False
        self.speed = 1.0
        self.paused = False
        self.scaler = "bicubic"
        self.interpolation = False
        self.frame_rate = 24.0
        self.hwaccel = "software"
        self.video_filters: list[str] = []
        self.audio_filters: list[str] = []
        self.audio_track: int | str = "auto"
        self.subtitle_track: int | str = "auto"
        self.subtitle_path: str | None = None
        self.audio_path: str | None = None
        self.audio_delay = 0.0
        self.subtitle_delay = 0.0
        self.subtitle_visible = True
        self.aspect_ratio: float | None = None
        self.rotation = 0
        self.zoom = 0.0
        self.ab_loop_a: float | None = None
        self.ab_loop_b: float | None = None
        self.track_list: list[dict[str, Any]] = []
        self._started_at = 0.0
        self._position_base = 0.0
        self._title = ""
        self._embed: Any = None
        self._monitor_thread: threading.Thread | None = None
        self._stderr_thread: threading.Thread | None = None
        self._lock = threading.RLock()
        # XSetErrorHandler is process-global; serialize all X11/Win32 surface
        # attach, resize, key and detach operations across FFplay restarts.
        self._embed_lock = threading.RLock()
        self._embed_generation = 0
        self._stopping = False
        self._restart_timer: threading.Timer | None = None
        self._restart_generation = 0
        self._last_exit_code: int | None = None
        self._last_error = ""
        self._volume_applied = 70.0

    def start(self, ffplay_path: str | None = None) -> None:
        binary = ffplay_path or find_ffplay()
        if not binary:
            raise FileNotFoundError("FFplay was not found. Install FFmpeg or bundle ffplay beside Noi.")
        self.binary = str(binary)
        self.ffprobe = find_ffprobe()
        self.running = True
        self._stopping = False
        if os.name == "nt":
            self._embed = _WindowsEmbed()
        elif sys.platform.startswith("linux") and os.environ.get("DISPLAY"):
            try:
                self._embed = _X11Embed()
            except Exception:
                LOG.debug("X11 embedding unavailable; FFplay will use its native window", exc_info=True)
                self._embed = None

    def set_video_filters(self, filters: list[str] | tuple[str, ...]) -> bool:
        """Replace the active graph atomically and restart only when it changed.

        Reapplying the same metadata-derived graph must not reopen FFplay. This
        matters at startup, where the asynchronous rich probe can finish shortly
        after the first frame has already been presented.
        """
        normalized: list[str] = []
        for raw in filters:
            value = _filter_text(raw)
            if not value or len(value) > 4096 or "\n" in value or "\r" in value:
                continue
            normalized.append(value)
        with self._lock:
            # The quality scaler is negotiated independently from the user
            # filter graph. Preserve its current stage when replacing that graph.
            scale_stages = [item for item in self.video_filters if item.startswith("scale=iw:ih:flags=")]
            desired = normalized + [item for item in scale_stages if item not in normalized]
            if desired == self.video_filters:
                return False
            self.video_filters = desired
            if self.path:
                self._schedule_restart()
            return True

    def load(self, path: str) -> None:
        if not self.running:
            raise RuntimeError("Noi FFmpeg playback core has not been started")
        with self._lock:
            self._stop_process()
            self.path = path
            self.position = 0.0
            self._position_base = 0.0
            self.paused = False
            self._last_error = ""
            self.duration, self.track_list = _probe_media(path, self.ffprobe) if not path.startswith(REMOTE_PREFIXES) else (0.0, [])
            self.frame_rate = self._probe_frame_rate(path) or 24.0
            self._spawn(start_at=0.0)

    def _probe_frame_rate(self, path: str) -> float | None:
        if not self.ffprobe or path.startswith(REMOTE_PREFIXES):
            return None
        try:
            result = subprocess.run(
                [self.ffprobe, "-v", "error", "-select_streams", "v:0", "-show_entries", "stream=avg_frame_rate,r_frame_rate", "-of", "json", path],
                capture_output=True, text=True, timeout=8, check=False
            )
            payload = json.loads(result.stdout or "{}")
            streams = payload.get("streams", [])
            if not streams:
                return None
            rate = streams[0].get("avg_frame_rate") or streams[0].get("r_frame_rate") or "24/1"
            numerator, denominator = rate.split("/", 1)
            value = float(numerator) / max(1.0, float(denominator))
            return value if 1.0 <= value <= 240.0 else None
        except (OSError, subprocess.SubprocessError, ValueError, ZeroDivisionError, json.JSONDecodeError):
            return None

    @staticmethod
    def _atempo_filters(speed: float) -> list[str]:
        remaining = max(0.25, min(4.0, float(speed)))
        result: list[str] = []
        while remaining < 0.5:
            result.append("atempo=0.5")
            remaining /= 0.5
        while remaining > 2.0:
            result.append("atempo=2.0")
            remaining /= 2.0
        if abs(remaining - 1.0) > 0.001:
            result.append(f"atempo={remaining:.4f}")
        return result

    def _build_args(self, start_at: float) -> list[str]:
        if not self.binary or not self.path:
            raise RuntimeError("No FFmpeg media source is loaded")
        self._title = f"Noi Playback {os.getpid()} {secrets.token_hex(4)}"
        args = [
            self.binary,
            "-hide_banner",
            "-loglevel", "error",
            "-nostats",
            "-window_title", self._title,
            "-noborder",
            "-autoexit",
            "-autorotate",
            "-x", str(max(320, self._widget_width())),
            "-y", str(max(180, self._widget_height())),
            "-left", "80",
            "-top", "80",
            "-volume", str(max(0, min(100, int(round(0 if self.muted else self.volume))))),
        ]
        if self.hwaccel not in {"", "no", "none", "disabled", "software", "auto-safe"}:
            args.extend(("-hwaccel", "auto" if self.hwaccel == "auto" else self.hwaccel))
        if start_at > 0.05:
            args.extend(("-ss", f"{start_at:.3f}"))
        video_filters = list(self.video_filters)
        if self.subtitle_path and self.subtitle_visible:
            subtitle_path = self.subtitle_path.replace("\\", "/").replace(":", r"\:").replace("'", r"\'")
            video_filters.append(f"subtitles='{subtitle_path}'")
        if self.rotation in {90, 180, 270}:
            rotation_filter = {90: "transpose=1", 180: "hflip,vflip", 270: "transpose=2"}[self.rotation]
            video_filters.append(rotation_filter)
        if self.aspect_ratio and self.aspect_ratio > 0:
            video_filters.append(f"setdar={self.aspect_ratio:.6f}")
        if self.speed != 1.0:
            video_filters.append(f"setpts=PTS/{self.speed:.6f}")
        if self.interpolation:
            video_filters.append("minterpolate=fps=60:mi_mode=mci:mc_mode=aobmc:me_mode=bidir")
        if video_filters:
            args.extend(("-vf", ",".join(video_filters)))
        audio_filters = list(self.audio_filters)
        if self.audio_delay > 0:
            audio_filters.insert(0, f"adelay={int(round(self.audio_delay * 1000))}|{int(round(self.audio_delay * 1000))}")
        elif self.audio_delay < 0:
            audio_filters.insert(0, f"atrim=start={abs(self.audio_delay):.3f},asetpts=PTS-STARTPTS")
        if self.speed != 1.0:
            audio_filters = self._atempo_filters(self.speed) + audio_filters
        if audio_filters:
            args.extend(("-af", ",".join(audio_filters)))
        if self.audio_track not in ("auto", None, ""):
            args.extend(("-ast", str(self.audio_track)))
        if self.subtitle_track not in ("auto", None, ""):
            args.extend(("-sst", str(self.subtitle_track)))
        args.extend(("-i", self.path))
        return args

    def _widget_width(self) -> int:
        return max(320, int(getattr(self, "_viewport_size", (1280, 720))[0]))

    def _widget_height(self) -> int:
        return max(180, int(getattr(self, "_viewport_size", (1280, 720))[1]))

    def set_viewport_size(self, width: int, height: int) -> None:
        self._viewport_size = (max(320, int(width)), max(180, int(height)))
        # Never block the UI thread while a worker is discovering/reparenting
        # the native SDL window. The attach worker applies the latest dimensions.
        if not self._embed_lock.acquire(blocking=False):
            return
        try:
            if self._embed:
                self._embed.resize(*self._viewport_size)
        except Exception:
            LOG.debug("Could not resize the embedded FFplay surface", exc_info=True)
        finally:
            self._embed_lock.release()

    def _spawn(self, start_at: float) -> None:
        if not self.binary or not self.path:
            return
        with self._embed_lock:
            self._embed_generation += 1
            embed_generation = self._embed_generation
            if self._embed:
                try:
                    self._embed.forget_child()
                except Exception:
                    LOG.debug("Could not detach the previous FFplay surface", exc_info=True)
        args = self._build_args(start_at)
        env = os.environ.copy()
        # Select a renderer with a predictable SDL surface. Linux software output
        # also works under XWayland and headless compositors; hardware decode can
        # still be enabled separately through FFmpeg's -hwaccel option.
        if sys.platform.startswith("linux"):
            env.setdefault("SDL_RENDER_DRIVER", "software")
            if os.environ.get("DISPLAY"):
                env.setdefault("SDL_VIDEODRIVER", "x11")
        elif os.name == "nt":
            env.setdefault("SDL_RENDER_DRIVER", "direct3d11")
        elif sys.platform == "darwin":
            env.setdefault("SDL_RENDER_DRIVER", "metal")
        creationflags = 0
        startupinfo = None
        if os.name == "nt":
            creationflags = getattr(subprocess, "CREATE_NO_WINDOW", 0)
            startupinfo = subprocess.STARTUPINFO()
            startupinfo.dwFlags |= subprocess.STARTF_USESHOWWINDOW
        LOG.info("Starting Noi FFmpeg playback core: %s", args)
        self._started_at = time.monotonic()
        self._position_base = max(0.0, start_at)
        self._volume_applied = 0.0 if self.muted else self.volume
        self.process = subprocess.Popen(
            args,
            stdin=subprocess.DEVNULL,
            stdout=subprocess.DEVNULL,
            stderr=subprocess.PIPE,
            env=env,
            creationflags=creationflags,
            startupinfo=startupinfo,
        )
        self._last_exit_code = None
        self._stopping = False
        self._stderr_thread = threading.Thread(target=self._drain_stderr, args=(self.process,), name="Noi-ffplay-log", daemon=True)
        self._stderr_thread.start()
        self._monitor_thread = threading.Thread(target=self._monitor, args=(self.process,), name="Noi-ffplay-monitor", daemon=True)
        self._monitor_thread.start()
        if self._embed and self.video_widget_id:
            width, height = getattr(self, "_viewport_size", (1280, 720))
            embed_thread = threading.Thread(
                target=self._attach_window,
                args=(self._title, int(self.video_widget_id), width, height, self.process, embed_generation),
                name="Noi-ffplay-embed",
                daemon=True,
            )
            embed_thread.start()
        self.events.put({"event": "file-loaded"})
        self.events.put({"event": "playback-restart"})

    def _attach_window(
        self, title: str, parent: int, width: int, height: int,
        process: subprocess.Popen, generation: int,
    ) -> None:
        try:
            with self._embed_lock:
                if generation != self._embed_generation or process is not self.process or process.poll() is not None:
                    return
                embed = self._embed
                if embed is None:
                    return
                current_width, current_height = getattr(self, "_viewport_size", (width, height))
                attached = embed.attach(title, parent, current_width, current_height, timeout=3.0)
                # Resize once more after discovery so a live window resize that
                # happened during attach is not lost.
                if attached:
                    latest_width, latest_height = getattr(self, "_viewport_size", (current_width, current_height))
                    embed.resize(latest_width, latest_height)
                # A new seek/filter restart can invalidate this attach while the
                # platform window is being discovered. Never leave a stale child bound.
                if generation != self._embed_generation or process is not self.process or process.poll() is not None:
                    embed.forget_child()
                    return
                if attached:
                    LOG.info("FFplay video surface embedded in Noi")
                else:
                    LOG.warning("FFplay window could not be embedded; keeping its native video window")
        except Exception:
            LOG.exception("FFplay surface embedding failed")

    def _drain_stderr(self, process: subprocess.Popen) -> None:
        if process.stderr is None:
            return
        try:
            for raw in iter(process.stderr.readline, b""):
                line = raw.decode("utf-8", errors="replace").strip()
                if line:
                    self._last_error = line
                    LOG.warning("FFplay: %s", line)
        except (OSError, ValueError):
            pass

    def _monitor(self, process: subprocess.Popen) -> None:
        while process.poll() is None:
            if self.ab_loop_b is not None and self.ab_loop_a is not None and not self.paused:
                if self.get_property("time-pos", 0.0) >= self.ab_loop_b:
                    self.seek(self.ab_loop_a, absolute=True)
                    return
            time.sleep(0.15)
        code = process.returncode
        with self._lock:
            if process is not self.process or self._stopping:
                return
            self._last_exit_code = code
            if not self.paused:
                elapsed = max(0.0, time.monotonic() - self._started_at) * self.speed
                final_position = self._position_base + elapsed
                if self.duration > 0:
                    final_position = min(self.duration, final_position)
                self.position = max(0.0, final_position)
        reason = "eof" if self.duration > 0 and self.position >= self.duration - 0.8 else "error"
        if code not in (0, None) and self._last_error:
            LOG.error("FFplay exited with %s: %s", code, self._last_error)
        self.events.put({"event": "end-file", "reason": reason, "code": code, "error": self._last_error})

    def _stop_process(self) -> None:
        # Invalidate any queued filter/seek restart before detaching the SDL
        # child window. This prevents an old timer from resurrecting a stopped
        # media generation.
        self._restart_generation += 1
        if self._restart_timer is not None:
            self._restart_timer.cancel()
            self._restart_timer = None
        with self._embed_lock:
            self._embed_generation += 1
            if self._embed:
                try:
                    self._embed.forget_child()
                except Exception:
                    LOG.debug("Could not detach FFplay child window", exc_info=True)
        if self._restart_timer:
            self._restart_timer.cancel()
            self._restart_timer = None
        process = self.process
        if process and process.poll() is None:
            self._stopping = True
            try:
                process.terminate()
                process.wait(timeout=1.5)
            except subprocess.TimeoutExpired:
                process.kill()
                process.wait(timeout=1.0)
            except OSError:
                pass
        self.process = None

    def stop(self) -> None:
        with self._lock:
            self._stop_process()
            self.running = False
            self.path = ""
            self.paused = False
            self._last_exit_code = None
        with self._embed_lock:
            if self._embed:
                try:
                    self._embed.close()
                except Exception:
                    LOG.debug("Could not close the FFplay embedding backend", exc_info=True)
                self._embed = None

    def loadfile(self, path: str) -> None:
        self.load(path)

    def _send_key(self, key: str) -> bool:
        if not self.process or self.process.poll() is not None or not self._embed:
            return False
        try:
            if not self._embed_lock.acquire(blocking=False):
                return False
            try:
                return bool(self._embed.send_key(key))
            finally:
                self._embed_lock.release()
        except Exception:
            LOG.debug("Could not send FFplay key %s", key, exc_info=True)
            return False

    def _restart_at(self, position: float) -> None:
        if not self.path or not self.running:
            return
        with self._lock:
            was_paused = self.paused
            self._stop_process()
            self._spawn(max(0.0, min(float(position), self.duration if self.duration > 0 else float(position))))
            if was_paused:
                self.paused = False
                timer = threading.Timer(0.45, self._send_key, args=("space",))
                timer.daemon = True
                timer.start()
                self.paused = True

    def _schedule_restart_at(self, position: float, delay: float = 0.12) -> None:
        """Queue a decoder restart off the UI thread and coalesce rapid changes."""
        if not self.path or not self.running:
            return
        target = max(0.0, min(float(position), self.duration if self.duration > 0 else float(position)))
        with self._lock:
            self._restart_generation += 1
            generation = self._restart_generation
            if self._restart_timer is not None:
                self._restart_timer.cancel()
            timer = threading.Timer(max(0.0, delay), self._run_scheduled_restart, args=(generation, target))
            timer.daemon = True
            self._restart_timer = timer
            timer.start()

    def _run_scheduled_restart(self, generation: int, position: float) -> None:
        with self._lock:
            if generation != self._restart_generation or not self.running or not self.path:
                return
            self._restart_timer = None
        try:
            self._restart_at(position)
        except Exception:
            LOG.exception("Asynchronous FFplay restart failed")
            self.events.put({"event": "end-file", "reason": "error", "error": self._last_error})

    def _schedule_restart(self) -> None:
        if not self.path:
            return
        self._schedule_restart_at(float(self.get_property("time-pos", self.position) or 0.0), delay=0.28)

    def command(self, payload: list[Any], wait: bool = False, timeout: float = 0.35) -> dict[str, Any] | None:
        if not payload:
            return None
        action = str(payload[0])
        if action == "loadfile" and len(payload) > 1:
            self.load(str(payload[1]))
        elif action == "stop":
            with self._lock:
                self._stop_process()
                self.path = ""
                self.position = 0.0
                self.paused = False
        elif action == "seek" and len(payload) > 1:
            mode = str(payload[2]) if len(payload) > 2 else "relative"
            self.seek(float(payload[1]), absolute=mode == "absolute")
        elif action == "cycle" and len(payload) > 1 and payload[1] == "pause":
            self.toggle_pause()
        elif action == "frame-step":
            self._send_key("s")
        elif action == "frame-back-step":
            self.seek(max(0.0, self.get_property("time-pos", 0.0) - 1.0 / max(1.0, self.frame_rate)), absolute=True)
        elif action == "screenshot":
            self._save_screenshot()
        elif action == "vf" and len(payload) > 1:
            operation = str(payload[1])
            if operation in {"clr", "clear"}:
                self.video_filters.clear()
                self._schedule_restart()
            elif operation == "add" and len(payload) > 2:
                value = _filter_text(payload[2])
                if value:
                    self.video_filters.append(value)
                    self._schedule_restart()
        elif action == "af" and len(payload) > 1:
            operation = str(payload[1])
            if operation in {"clr", "clear"}:
                self.audio_filters.clear()
                self._schedule_restart()
            elif operation == "add" and len(payload) > 2:
                value = _filter_text(payload[2])
                if value:
                    self.audio_filters.append(value)
                    self._schedule_restart()
        elif action == "sub-add" and len(payload) > 1:
            self.subtitle_path = str(payload[1])
            self._schedule_restart()
        elif action == "audio-add" and len(payload) > 1:
            self.audio_path = str(payload[1])
            # FFplay cannot add a second source stream dynamically; make that boundary explicit.
            self._last_error = "External audio sources are not supported by the current FFplay backend."
        elif action == "set_property" and len(payload) > 2:
            self.set_property(str(payload[1]), payload[2])
        elif action == "observe_property":
            pass
        return {"error": "success"}

    def seek(self, value: float, absolute: bool = False) -> None:
        """Update the visible playhead immediately; reopen FFplay asynchronously.

        FFplay's SDL child-window attach/detach is serialized with an X11/Win32
        lock. A seek must never wait for that lock on Tk's input thread.
        """
        current = self.get_property("time-pos", self.position)
        target = max(0.0, float(value) if absolute else float(current) + float(value))
        if self.duration > 0:
            target = min(target, self.duration)
        self.position = target
        self._position_base = target
        self._started_at = time.monotonic()
        self._schedule_restart_at(target, delay=0.08)

    def toggle_pause(self) -> None:
        if not self.process or self.process.poll() is not None:
            return
        current = self.get_property("time-pos", self.position)
        if not self.paused:
            self.position = current
            self.paused = True
            self._send_key("space")
        else:
            self._started_at = time.monotonic()
            self._position_base = self.position
            self.paused = False
            self._send_key("space")
        self.events.put({"event": "property-change", "name": "pause", "data": self.paused})

    def get_property(self, name: str, default: Any = None) -> Any:
        process_alive = bool(self.process and self.process.poll() is None)
        if self.paused or not process_alive:
            time_position = self.position
        else:
            time_position = self._position_base + max(0.0, time.monotonic() - self._started_at) * self.speed
            if self.duration > 0:
                time_position = min(self.duration, time_position)
        aliases = {
            "pause": self.paused,
            "time-pos": max(0.0, time_position),
            "duration": self.duration,
            "volume": self.volume,
            "mute": self.muted,
            "speed": self.speed,
            "track-list": self.track_list,
            "path": self.path,
            "hwdec-current": "FFmpeg auto" if self.hwaccel not in {"no", "none", "disabled", "software"} else "software",
            "estimated-vf-fps": None,
            "decoder-frame-drop-count": 0,
            "video-params": {},
            "aid": self.audio_track,
            "sid": self.subtitle_track,
            "audio-delay": self.audio_delay,
            "sub-delay": self.subtitle_delay,
            "sub-visibility": self.subtitle_visible,
            "video-zoom": self.zoom,
            "video-rotate": self.rotation,
            "video-aspect-override": "no" if self.aspect_ratio is None else self.aspect_ratio,
            "ab-loop-a": "no" if self.ab_loop_a is None else self.ab_loop_a,
            "ab-loop-b": "no" if self.ab_loop_b is None else self.ab_loop_b,
        }
        if name in aliases:
            value = aliases[name]
            return default if value is None and default is not None else value
        return default

    def set_property(self, name: str, value: Any, wait: bool = False) -> dict[str, Any] | None:
        if name in {"pause"}:
            desired = bool(value)
            if desired != self.paused:
                self.toggle_pause()
        elif name in {"volume"}:
            target = max(0.0, min(100.0, float(value)))
            if self.process and self.process.poll() is None:
                import math
                previous = max(0.01, self._volume_applied)
                next_value = max(0.01, target)
                delta_db = 20.0 * math.log10(next_value / previous)
                steps = max(-24, min(24, int(round(delta_db / 0.75))))
                key = "0" if steps > 0 else "9"
                for _ in range(abs(steps)):
                    self._send_key(key)
                if steps:
                    self._volume_applied = max(0.0, min(100.0, previous * (10.0 ** (steps * 0.75 / 20.0))))
            else:
                self._volume_applied = target
            self.volume = target
        elif name == "mute":
            target = bool(value)
            if target != self.muted:
                self._send_key("m")
            self.muted = target
        elif name == "speed":
            target = max(0.25, min(4.0, float(value)))
            if abs(target - self.speed) > 0.001:
                self.position = float(self.get_property("time-pos", 0.0) or 0.0)
                self._position_base = self.position
                self._started_at = time.monotonic()
                self.speed = target
                self._schedule_restart_at(self.position, delay=0.12)
        elif name in {"aid", "sid"}:
            if name == "aid":
                self.audio_track = value
            else:
                self.subtitle_track = value
            self._schedule_restart()
        elif name == "audio-delay":
            self.audio_delay = float(value)
            self._schedule_restart()
        elif name == "sub-delay":
            self.subtitle_delay = float(value)
        elif name == "sub-visibility":
            self.subtitle_visible = bool(value)
            self._schedule_restart()
        elif name == "video-aspect-override":
            self.aspect_ratio = None if value in (None, "no", "auto") else float(value)
            self._schedule_restart()
        elif name == "video-zoom":
            self.zoom = float(value)
            self._schedule_restart()
        elif name == "video-rotate":
            self.rotation = int(value) % 360
            self._schedule_restart()
        elif name in {"ab-loop-a", "ab-loop-b"}:
            if value in (None, "no", ""):
                if name == "ab-loop-a":
                    self.ab_loop_a = None
                else:
                    self.ab_loop_b = None
            else:
                current = self.get_property("time-pos", 0.0) if value == "current" else float(value)
                if name == "ab-loop-a":
                    self.ab_loop_a = current
                else:
                    self.ab_loop_b = current
        elif name == "options/interpolation":
            self.interpolation = bool(value)
            self.video_filters = [item for item in self.video_filters if not item.startswith("minterpolate=")]
            self._schedule_restart()
        elif name in {"options/hwdec", "hwdec"}:
            selected = str(value)
            target = "software" if selected == "auto-safe" else selected
            if target != self.hwaccel:
                self.hwaccel = target
                self._schedule_restart()
        elif name == "options/scale":
            scaler = str(value).lower()
            mapping = {"spline36": "spline", "lanczos": "lanczos", "bicubic": "bicubic", "ewa_lanczos": "lanczos", "ewa_lanczossharp": "lanczos", "mitchell": "bicubic", "bilinear": "bilinear"}
            target = mapping.get(scaler, "bicubic")
            scale_filter = f"scale=iw:ih:flags={target}"
            has_target = scale_filter in self.video_filters
            if target != self.scaler or not has_target:
                self.scaler = target
                self.video_filters = [item for item in self.video_filters if not item.startswith("scale=iw:ih:flags=")]
                self.video_filters.append(scale_filter)
                self._schedule_restart()
        elif name.startswith("options/"):
            # Output FBO and MPV GLSL hook options are intentionally not emulated.
            LOG.debug("Playback backend does not expose MPV-only property: %s", name)
        else:
            LOG.debug("Ignoring unsupported FFplay property: %s", name)
        return {"error": "success"} if wait else None

    def _save_screenshot(self) -> None:
        if not self.path or self.path.startswith(REMOTE_PREFIXES):
            return
        ffmpeg_path = find_ffmpeg()
        if not ffmpeg_path:
            self._last_error = "FFmpeg command-line binary is required for clean screenshots."
            return
        destination = Path.home() / "Pictures" / "Noi Screenshots"
        try:
            destination.mkdir(parents=True, exist_ok=True)
            filename = destination / f"Noi-{time.strftime('%Y%m%d-%H%M%S')}.png"
            subprocess.Popen(
                [ffmpeg_path, "-hide_banner", "-loglevel", "error", "-ss", f"{self.get_property('time-pos', 0.0):.3f}", "-i", self.path, "-frames:v", "1", "-y", str(filename)],
                stdin=subprocess.DEVNULL, stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL,
            )
        except OSError:
            LOG.exception("Could not save a clean screenshot")

    def close(self) -> None:
        self.stop()
