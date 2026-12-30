from __future__ import annotations

import math
import tkinter as tk
from tkinter import font as tkfont
import time
from typing import Callable

from .ui_runtime import SpringValue, modifier_step
from .ui_contract import load_ui_tokens

try:
    _MATERIAL_COLORS = load_ui_tokens()["color"]
except Exception:  # safe bootstrap when packaged tokens are unavailable
    _MATERIAL_COLORS = {
        "canvas": "#0A0A0C", "surface": "#121214", "surface_raised": "#19191C",
        "surface_hover": "#252529", "border": "#343438", "text": "#ECE9E1",
        "text_muted": "#E3DFD5", "accent_primary": "#F7E5B7",
        "accent_hover": "#FFE2A4", "accent_metal": "#C5A059", "focus": "#FFE2A4",
        "state_pending": "#8DAEC0", "video_base": "#070709", "shadow": "#030304",
    }
SURFACE = _MATERIAL_COLORS.get("surface", "#121214")
SURFACE_RAISED = _MATERIAL_COLORS.get("surface_raised", "#19191C")
SURFACE_HOVER = _MATERIAL_COLORS.get("surface_hover", "#252529")
BORDER = _MATERIAL_COLORS.get("border", "#343438")
TEXT_PRIMARY = _MATERIAL_COLORS.get("text", "#ECE9E1")
TEXT_MUTED = _MATERIAL_COLORS.get("text_muted", "#E3DFD5")
ACCENT = _MATERIAL_COLORS.get("accent_primary", "#F7E5B7")
ACCENT_HOVER = _MATERIAL_COLORS.get("accent_hover", "#FFE2A4")
METAL_GOLD = _MATERIAL_COLORS.get("accent_metal", "#C5A059")
FOCUS = _MATERIAL_COLORS.get("focus", "#FFE2A4")
SHADOW = _MATERIAL_COLORS.get("shadow", "#030304")
VIDEO_BASE = _MATERIAL_COLORS.get("video_base", "#070709")
STATE_PENDING = _MATERIAL_COLORS.get("state_pending", "#8DAEC0")


REDUCED_MOTION = False
HIGH_CONTRAST = False
MOTION_SUSPENDED = False


def set_accessibility_preferences(
    *, reduced_motion: bool | None = None, high_contrast: bool | None = None, motion_suspended: bool | None = None
) -> None:
    global REDUCED_MOTION, HIGH_CONTRAST, MOTION_SUSPENDED
    if reduced_motion is not None:
        REDUCED_MOTION = bool(reduced_motion)
    if high_contrast is not None:
        HIGH_CONTRAST = bool(high_contrast)
    if motion_suspended is not None:
        MOTION_SUSPENDED = bool(motion_suspended)


def _mix(a: str, b: str, t: float) -> str:
    """Interpolate color in perceptual OKLCH rather than gamma-encoded RGB.

    Shortest-hue interpolation avoids muddy intermediate bevel and focus colors.
    Out-of-gamut values are softly clipped at the final sRGB conversion boundary.
    """
    amount = max(0.0, min(1.0, float(t)))

    def decode(value: str) -> tuple[float, float, float]:
        raw = value.lstrip("#")
        channels = [int(raw[index:index + 2], 16) / 255.0 for index in (0, 2, 4)]
        return tuple(channel / 12.92 if channel <= 0.04045 else ((channel + 0.055) / 1.055) ** 2.4
                     for channel in channels)  # type: ignore[return-value]

    def to_oklch(rgb: tuple[float, float, float]) -> tuple[float, float, float]:
        red, green, blue = rgb
        l = (0.4122214708 * red + 0.5363325363 * green + 0.0514459929 * blue) ** (1.0 / 3.0)
        m = (0.2119034982 * red + 0.6806995451 * green + 0.1073969566 * blue) ** (1.0 / 3.0)
        s = (0.0883024619 * red + 0.2817188376 * green + 0.6299787005 * blue) ** (1.0 / 3.0)
        lightness = 0.2104542553 * l + 0.7936177850 * m - 0.0040720468 * s
        aa = 1.9779984951 * l - 2.4285922050 * m + 0.4505937099 * s
        bb = 0.0259040371 * l + 0.7827717662 * m - 0.8086757660 * s
        chroma = math.hypot(aa, bb)
        hue = math.atan2(bb, aa) if chroma > 1e-8 else 0.0
        return lightness, chroma, hue

    def encode_oklch(lch: tuple[float, float, float]) -> str:
        lightness, chroma, hue = lch
        aa = chroma * math.cos(hue)
        bb = chroma * math.sin(hue)
        l = (lightness + 0.3963377774 * aa + 0.2158037573 * bb) ** 3
        m = (lightness - 0.1055613458 * aa - 0.0638541728 * bb) ** 3
        ss = (lightness - 0.0894841775 * aa - 1.2914855480 * bb) ** 3
        linear = (
            4.0767416621 * l - 3.3077115913 * m + 0.2309699292 * ss,
            -1.2684380046 * l + 2.6097574011 * m - 0.3413193965 * ss,
            -0.0041960863 * l - 0.7034186147 * m + 1.7076147010 * ss,
        )
        srgb = [12.92 * channel if channel <= 0.0031308 else 1.055 * max(0.0, channel) ** (1.0 / 2.4) - 0.055
                for channel in linear]
        values = [round(max(0.0, min(1.0, channel)) * 255) for channel in srgb]
        return "#%02x%02x%02x" % tuple(values)

    left = to_oklch(decode(a))
    right = to_oklch(decode(b))
    hue_delta = (right[2] - left[2] + math.pi) % (2.0 * math.pi) - math.pi
    mixed = (
        left[0] + (right[0] - left[0]) * amount,
        left[1] + (right[1] - left[1]) * amount,
        left[2] + hue_delta * amount,
    )
    return encode_oklch(mixed)


def _rounded_points(x1: float, y1: float, x2: float, y2: float, radius: float) -> list[float]:
    r = max(2.0, min(radius, (x2 - x1) / 2, (y2 - y1) / 2))
    return [
        x1 + r, y1, x2 - r, y1, x2, y1, x2, y1 + r,
        x2, y2 - r, x2, y2, x2 - r, y2, x1 + r, y2,
        x1, y2, x1, y2 - r, x1, y1 + r, x1, y1,
    ]


class MaterialButton(tk.Canvas):
    """A tactile, animated button built from native Canvas primitives.

    It uses layered highlights and shadow lines instead of platform-dependent
    bitmap skins, so it stays sharp at every Windows DPI scale.
    """

    def __init__(
        self,
        parent: tk.Widget,
        text: str,
        command: Callable[[], None] | None = None,
        *,
        width: int = 58,
        height: int = 38,
        accent: bool = False,
        active: bool = False,
        font: tuple = ("Segoe UI Semibold", 9),
        background: str = SURFACE,
        foreground: str = TEXT_PRIMARY,
        radius: int = 8,
        variant: str = "glass",
        padx: int = 6,
        pady: int = 4,
        wraplength: int = 0,
        **kwargs,
    ) -> None:
        self.label = text
        self.command = command
        self.accent = accent
        self.active = active
        self.font_spec = font
        self.base_background = background
        self.foreground = foreground
        self.radius = radius
        self.variant = variant
        self.pulse = 0.0
        self.padx = padx
        self.pady = pady
        self.wraplength = wraplength
        self._hover = 0.0
        self._hover_target = 0.0
        self._hover_spring = SpringValue(0.0, 0.0, 0.0)
        self._pressed = False
        self._focused = False
        self._last_invoke_at = 0.0
        self.debounce_seconds = 0.05
        self._animation_job: str | None = None
        self._font = tkfont.Font(parent, font=font)
        super().__init__(
            parent,
            width=width,
            height=height,
            bg=parent.cget("bg") if "bg" not in kwargs else kwargs.pop("bg"),
            highlightthickness=0,
            bd=0,
            relief="flat",
            takefocus=1,
            cursor="hand2",
            **kwargs,
        )
        self.bind("<Configure>", self._redraw, add="+")
        self.bind("<Enter>", self._on_enter, add="+")
        self.bind("<Leave>", self._on_leave, add="+")
        self.bind("<ButtonPress-1>", self._on_press, add="+")
        self.bind("<ButtonRelease-1>", self._on_release, add="+")
        self.bind("<FocusIn>", self._on_focus_in, add="+")
        self.bind("<FocusOut>", self._on_focus_out, add="+")
        self.bind("<Return>", self._invoke, add="+")
        self.bind("<space>", self._invoke, add="+")
        self._redraw()

    def configure(self, cnf=None, **kwargs):  # type: ignore[override]
        custom_text = kwargs.pop("text", None)
        custom_active = kwargs.pop("active", None)
        custom_accent = kwargs.pop("accent", None)
        custom_foreground = kwargs.pop("foreground", kwargs.pop("fg", None))
        kwargs.pop("activeforeground", None)
        kwargs.pop("activebackground", None)
        kwargs.pop("relief", None)
        kwargs.pop("bd", None)
        custom_font = kwargs.pop("font", None)
        result = super().configure(cnf, **kwargs)
        if custom_text is not None:
            self.label = str(custom_text)
        if custom_active is not None:
            self.active = bool(custom_active)
        if custom_accent is not None:
            self.accent = bool(custom_accent)
        if custom_foreground is not None:
            self.foreground = str(custom_foreground)
        if custom_font is not None:
            self.font_spec = custom_font
            self._font.configure(font=custom_font)
        if any(value is not None for value in (custom_text, custom_active, custom_accent, custom_foreground, custom_font)):
            self._redraw()
        return result

    config = configure

    def set_active(self, active: bool) -> None:
        self.active = bool(active)
        self._redraw()

    def set_pulse(self, value: float) -> None:
        self.pulse = max(0.0, min(1.0, float(value)))
        if self.accent:
            self._redraw()

    def _on_enter(self, _event=None) -> None:
        self._set_hover(1.0)

    def _on_leave(self, _event=None) -> None:
        self._pressed = False
        self._set_hover(1.0 if self._focused else 0.0)

    def _on_focus_in(self, _event=None) -> None:
        self._focused = True
        self._set_hover(1.0)

    def _on_focus_out(self, _event=None) -> None:
        self._focused = False
        self._set_hover(1.0 if self._hover_target > 0.5 else 0.0)

    def _set_hover(self, target: float) -> None:
        self._hover_target = target
        self._hover_spring.target = target
        if REDUCED_MOTION or MOTION_SUSPENDED:
            self._hover = target
            self._hover_spring.value = target
            self._hover_spring.velocity = 0.0
            self._redraw()
            return
        if self._animation_job is None:
            self._animate_hover()

    def _animate_hover(self) -> None:
        self._hover_spring.target = self._hover_target
        self._hover = self._hover_spring.step(0.016, stiffness=300.0, damping=20.0, mass=1.0)
        delta = self._hover_target - self._hover
        if abs(delta) < 0.004 and abs(self._hover_spring.velocity) < 0.02:
            self._hover = self._hover_target
            self._hover_spring.value = self._hover_target
            self._hover_spring.velocity = 0.0
            self._animation_job = None
            self._redraw()
            return
        self._redraw()
        self._animation_job = self.after(16, self._animate_hover)

    def _on_press(self, _event=None) -> None:
        self._pressed = True
        self.focus_set()
        self._redraw()

    def _on_release(self, event=None) -> None:
        was_pressed = self._pressed
        self._pressed = False
        self._redraw()
        if was_pressed and event is not None:
            if 0 <= event.x <= self.winfo_width() and 0 <= event.y <= self.winfo_height():
                self._invoke()

    def _invoke(self, _event=None):
        now = time.monotonic()
        if self.command and now - self._last_invoke_at >= self.debounce_seconds:
            self._last_invoke_at = now
            self.command()
        return "break"

    def _draw_round(self, x1: float, y1: float, x2: float, y2: float, fill: str, outline: str = "", width: int = 1, radius: float | None = None) -> None:
        self.create_polygon(
            _rounded_points(x1, y1, x2, y2, self.radius if radius is None else radius),
            smooth=True,
            splinesteps=16,
            fill=fill,
            outline=outline,
            width=width,
        )

    def _redraw(self, _event=None) -> None:
        if not self.winfo_exists():
            return
        self.delete("all")
        width = max(20, self.winfo_width())
        height = max(20, self.winfo_height())
        if HIGH_CONTRAST:
            x1, y1, x2, y2 = 2, 2, width - 3, height - 3
            self._draw_round(x1, y1, x2, y2, "#000000", "#FFFFFF", width=2, radius=self.radius)
            if self.active or self._hover > 0.01:
                self._draw_round(x1 + 3, y1 + 3, x2 - 3, y2 - 3, "", "#00E5FF", width=2,
                                 radius=max(3, self.radius - 3))
            self.create_text(width / 2, height / 2, text=self.label, fill=TEXT_PRIMARY,
                             font=self.font_spec, anchor="center", width=max(20, width - 10))
            if self._focused:
                self._draw_round(1, 1, width - 2, height - 2, "", "#00E5FF", width=2,
                                 radius=max(3, self.radius - 2))
            return
        inset = 1 if self._pressed else 0
        # A pressed control moves into its recessed track by two logical pixels.
        # The visible label follows the same transform rather than floating.
        press_y = 2 if self._pressed else 0
        x1, y1, x2, y2 = 2 + inset, 2 + inset + press_y, width - 3 - inset, height - 4 - inset + press_y
        accent_mix = max(self._hover * 0.85, 0.72 if self.active else 0.0)

        if self.variant == "orb":
            # A small physical-feeling transport dial: dark titanium shell,
            # champagne bezel, concentric glass face and a breathing halo.
            diameter = max(20, min(width, height) - 7)
            radius = diameter / 2
            cx, cy = width / 2, height / 2
            halo = self.pulse if self.accent else self._hover
            halo_r = radius + 2 + halo * 2.4
            self.create_oval(cx-halo_r, cy-halo_r, cx+halo_r, cy+halo_r,
                             fill=_mix("#171719", METAL_GOLD, 0.20 + halo * 0.18),
                             outline=_mix(BORDER, ACCENT, 0.38 + halo * 0.48), width=1)
            self.create_oval(cx-radius+1, cy-radius+3, cx+radius+1, cy+radius+3,
                             fill=SHADOW, outline="")
            self.create_oval(cx-radius, cy-radius, cx+radius, cy+radius,
                             fill=METAL_GOLD, outline=ACCENT_HOVER, width=1)
            rim = radius - 2
            self.create_oval(cx-rim, cy-rim, cx+rim, cy+rim,
                             fill="#171719", outline=ACCENT_HOVER, width=1)
            face = radius - 5
            # Radial-looking nested tones emulate a machined, enamelled control.
            layers = ["#F7E5B7", "#EBD39A", "#D7B875", "#C5A059", "#936B37"]
            for index, color in enumerate(layers):
                inset = index * max(1.0, radius * 0.075)
                r = max(3, face - inset)
                self.create_oval(cx-r, cy-r, cx+r, cy+r, fill=color,
                                 outline=_mix(color, "#5B452B", 0.28), width=1)
            # Top-arc glint and lower machined shadow make the button read as metal.
            self.create_arc(cx-radius+2, cy-radius+2, cx+radius-2, cy+radius-2,
                            start=25, extent=130, style="arc", outline=ACCENT_HOVER, width=2)
            self.create_arc(cx-radius+3, cy-radius+3, cx+radius-3, cy+radius-3,
                            start=205, extent=130, style="arc", outline="#80603C", width=2)
            label_color = "#171512"
        elif self.variant == "tab":
            if self.active or self._hover > 0.08:
                tint = SURFACE_HOVER if self._hover > 0.08 and not self.active else SURFACE_RAISED
                self._draw_round(x1, y1, x2, y2, tint, ACCENT if self.active else BORDER, width=1, radius=self.radius)
                self.create_line(x1 + 11, y2 - 2, x2 - 11, y2 - 2,
                                 fill=ACCENT if self.active else BORDER, width=2 if self.active else 1)
            label_color = ACCENT if self.active else (_mix(self.foreground, TEXT_MUTED, self._hover * 0.25) if self._hover > .1 else TEXT_MUTED)
        elif self.variant == "rail":
            rim_top = _mix(BORDER, ACCENT, 0.85 if self.active else self._hover * 0.18)
            rim_bottom = SHADOW
            face = SURFACE_HOVER if self._hover > .06 else SURFACE
            self._draw_round(x1, y1, x2, y2, rim_bottom, rim_top if self.active or self._hover > .06 else BORDER, width=1, radius=self.radius)
            self._draw_round(x1 + 1.5, y1 + 1.5, x2 - 1.5, y2 - 1.5, face, SURFACE_RAISED, width=1, radius=max(4, self.radius - 1))
            self.create_line(x1 + self.radius, y1 + 3, x2 - self.radius, y1 + 3, fill=TEXT_MUTED, width=1)
            if self.active:
                self.create_line(x1 + 7, y1 + 7, x1 + 7, y2 - 7, fill=ACCENT, width=2)
            label_color = ACCENT if self.active or self.accent else self.foreground
        else:
            if self.accent:
                pulse = self.pulse * 0.16
                rim_top, rim_bottom = ACCENT_HOVER, "#80603C"
                top, bottom = ACCENT, METAL_GOLD
                face = _mix(_mix(METAL_GOLD, ACCENT, accent_mix), ACCENT_HOVER, pulse)
                label_color = "#171512"
            else:
                rim_top = _mix(BORDER, TEXT_MUTED, accent_mix * 0.35)
                rim_bottom = SHADOW
                top = _mix(SURFACE_RAISED, SURFACE_HOVER, self._hover)
                bottom = _mix(SURFACE, SURFACE_RAISED, self._hover)
                face = _mix(top, bottom, 0.50)
                label_color = self.foreground

            self._draw_round(x1 + 1, y1 + 2, x2 + 1, y2 + 2, SHADOW, "", radius=self.radius + 1)
            self._draw_round(x1, y1, x2, y2, rim_bottom, rim_top, width=1, radius=self.radius)
            self._draw_round(x1 + 1.5, y1 + 1.5, x2 - 1.5, y2 - 1.5, face, BORDER, width=1, radius=max(4, self.radius - 1))
            # Two crisp bevels and a very soft inner reflection emulate a glass-coated metal control.
            self.create_line(x1 + self.radius, y1 + 3, x2 - self.radius, y1 + 3, fill=rim_top, width=1)
            self.create_line(x1 + self.radius + 2, y2 - 2, x2 - self.radius - 2, y2 - 2, fill=rim_bottom, width=2)
            if self.accent or self.active:
                self._draw_round(x1 + 3, y1 + 3, x2 - 3, y2 - 3, "", "#FFE2A4", width=1, radius=max(3, self.radius - 3))
            elif self._hover > 0.05:
                self._draw_round(x1 + 3, y1 + 3, x2 - 3, y2 - 3, "", _mix("#314B61", "#79D9EF", self._hover), width=1, radius=max(3, self.radius - 3))

        if "\n" in self.label:
            first, second = self.label.split("\n", 1)
            self.create_text(width / 2, height * 0.39 + press_y, text=first, fill=label_color, font=(self.font_spec[0], max(8, self.font_spec[1] + 4), "bold"), anchor="center")
            self.create_text(width / 2, height * 0.73 + press_y, text=second, fill=_mix(label_color, "#AEBFCE", 0.20), font=("Segoe UI Semibold", 7, "bold"), anchor="center")
        else:
            self.create_text(width / 2, height / 2 + press_y, text=self.label, fill=label_color, font=self.font_spec, anchor="center")
        if self._hover > 0.15:
            glow = _mix(TEXT_PRIMARY, TEXT_MUTED, self._hover * 0.25)
            self.create_line(x1 + 10, y1 + 1, x2 - 10, y1 + 1, fill=glow, width=1)
        if self._focused:
            # Focus remains visually distinct from selection/hover.
            self._draw_round(1, 1, width - 2, height - 2, "", "#BCEEFF", width=2,
                             radius=max(3, self.radius - 2))


class MaterialSurface(tk.Canvas):
    """Layered smoked-glass panel with machined edges and a slow moving specular sweep."""

    PALETTES = {
        "header": ("#29292D", "#18181B", "#101012", "#55545A"),
        "rail": ("#27272B", "#17171A", "#101012", "#4D4C52"),
        "inspector": ("#2B2B2F", "#19191C", "#101012", "#5A595F"),
        "dock": ("#303034", "#1B1B1E", "#111113", "#5A595F"),
        "transport": ("#2A2A2E", "#19191C", "#101012", "#55545A"),
    }

    def __init__(self, parent: tk.Widget, kind: str = "inspector") -> None:
        super().__init__(parent, bg=SURFACE, highlightthickness=0, bd=0)
        self.kind = kind
        self._width = 0
        self._height = 0
        self._glint_phase = 0.0
        self._glint_job: str | None = None
        self._glint_id: int | None = None
        self.bind("<Configure>", self._paint, add="+")
        self.bind("<Map>", self._on_map, add="+")
        self.bind("<Unmap>", self._on_unmap, add="+")
        self.place(x=1, y=1, relwidth=1, relheight=1)
        self.tk.call("lower", self._w)
        self._glint_job = None
        self.start()

    def _paint(self, _event=None) -> None:
        w, h = max(1, self.winfo_width()), max(1, self.winfo_height())
        if w == self._width and h == self._height:
            return
        self._width, self._height = w, h
        self.delete("all")
        top, middle, bottom, edge = self.PALETTES.get(self.kind, self.PALETTES["inspector"])
        if HIGH_CONTRAST:
            top = middle = bottom = "#000000"
            edge = "#FFFFFF"
        radius = min(18.0, max(8.0, h * 0.22), w * 0.08)

        # Recessed shadow, machined rounded rim and a brushed three-stop surface.
        self.create_polygon(_rounded_points(2, 3, w - 1, h - 1, radius + 1),
                            smooth=True, splinesteps=20, fill=SHADOW, outline="")
        self.create_polygon(_rounded_points(1, 1, w - 2, h - 3, radius),
                            smooth=True, splinesteps=20, fill=top, outline=edge, width=1)

        def corner_margin(y: float) -> float:
            if y < radius:
                return radius - math.sqrt(max(0.0, radius * radius - (radius - y) ** 2))
            if y > h - radius:
                distance = y - (h - radius)
                return radius - math.sqrt(max(0.0, radius * radius - distance * distance))
            return 0.0

        # Horizontal bands use rounded-corner insets, so there are no square
        # gradient corners peeking outside the glass-metal silhouette.
        bands = 48 if not HIGH_CONTRAST else 1
        for index in range(bands):
            t = index / max(1, bands - 1)
            if t < 0.42:
                color = _mix(top, middle, t / 0.42)
            else:
                color = _mix(middle, bottom, (t - 0.42) / 0.58)
            y0 = round(h * index / bands)
            y1 = round(h * (index + 1) / bands) + 1
            inset = max(corner_margin(y0), corner_margin(min(h, y1)))
            self.create_rectangle(inset, y0, w - inset, y1, fill=color, outline=color)

        # Fine brushed grain is deliberately sparse and confined to the panel.
        step = 74 if w > 360 else 58
        if not HIGH_CONTRAST:
            for x in range(-h, w, step):
                self.create_line(x, h - 3, x + h, 2, fill="#4A494D", stipple="gray12", width=1)

        # Continuous inset bevel, warm upper glint and cool lower reflection.
        self.create_polygon(_rounded_points(1, 1, w - 2, h - 3, radius),
                            smooth=True, splinesteps=20, fill="", outline="#07111A", width=1)
        self.create_line(radius, 2, w - radius, 2, fill=edge, width=1)
        self.create_line(radius + 3, 4, w - radius - 3, 4,
                         fill=TEXT_MUTED, stipple="gray50", width=1)
        self.create_line(radius + 3, 6, w - radius - 3, 6,
                         fill=TEXT_MUTED, stipple="gray12", width=1)
        self.create_line(3, radius, 3, h - radius, fill="#7D8FA0", stipple="gray12", width=1)
        self.create_line(w - 3, radius, w - 3, h - radius, fill=BORDER, width=1)
        self.create_line(radius, h - 3, w - radius, h - 3, fill="#02060B", width=2)
        if w > 140 and h > 100 and not HIGH_CONTRAST:
            inner_radius = max(5.0, radius - 5)
            self.create_polygon(_rounded_points(7, 8, w - 8, h - 8, inner_radius),
                                smooth=True, splinesteps=18, fill="", outline=BORDER, width=1)
            self.create_line(inner_radius + 8, 9, w - inner_radius - 10, 9,
                             fill=TEXT_MUTED, stipple="gray12", width=1)

        self._glint_id = self.create_line(-h, 0, -h + h * .18, h * .42, -h + h * .36, h,
                                          fill=TEXT_MUTED, stipple="gray12", width=max(2, min(8, int(w * .012))))

    def _animate_glint(self) -> None:
        if not self.winfo_exists() or REDUCED_MOTION or MOTION_SUSPENDED:
            self._glint_job = None
            return
        if self._glint_id is not None and self._width > 2 and self._height > 2:
            self._glint_phase = (self._glint_phase + 0.0035) % 1.0
            span = self._width + self._height * 1.6
            x = -self._height + span * self._glint_phase
            h = self._height
            self.coords(self._glint_id, x, 0, x + h*.18, h*.42, x + h*.36, h)
        self._glint_job = self.after(60, self._animate_glint)

    def _on_map(self, _event=None) -> None:
        self.start()

    def _on_unmap(self, _event=None) -> None:
        self.stop()

    def start(self) -> None:
        if (not REDUCED_MOTION and not MOTION_SUSPENDED and self._glint_job is None
                and self.winfo_exists() and self.winfo_ismapped()):
            self._glint_job = self.after(90, self._animate_glint)

    def stop(self) -> None:
        if self._glint_job is not None:
            try:
                self.after_cancel(self._glint_job)
            except tk.TclError:
                pass
            self._glint_job = None


class SignalScope(tk.Canvas):
    """Decorative scope preview with an animated sweep; not a telemetry source."""

    def __init__(self, parent: tk.Widget, *, background: str = "#070709", height: int = 118) -> None:
        super().__init__(parent, bg=background, height=height, highlightthickness=0, bd=0)
        self.background = background
        self.phase = 0.0
        self._job: str | None = None
        self.bind("<Configure>", self._draw, add="+")
        self.bind("<Map>", self._on_map, add="+")
        self.bind("<Unmap>", self._on_unmap, add="+")
        self._draw()
        self.start()

    def _draw(self, _event=None) -> None:
        self.delete("all")
        w, h = max(1, self.winfo_width()), max(1, self.winfo_height())
        pad = 8
        scope_bg = "#000000" if HIGH_CONTRAST else "#0A1522"
        scope_edge = "#FFFFFF" if HIGH_CONTRAST else BORDER
        self.create_rectangle(0, 0, w, h, fill=scope_bg, outline=scope_edge)
        self.create_rectangle(1, 1, w - 1, h - 1, outline=scope_edge)
        wave_width = int(w * 0.70)
        for index in range(1, 5):
            x = pad + (wave_width - 2 * pad) * index / 5
            self.create_line(x, 8, x, h - 8, fill="#333337", dash=(2, 4))
        for index in range(1, 4):
            y = 8 + (h - 16) * index / 4
            self.create_line(8, y, wave_width - 5, y, fill="#333337", dash=(2, 4))
        baseline = h * 0.53
        points: list[float] = []
        for index in range(90):
            x = pad + (wave_width - 2 * pad) * index / 89
            t = index / 89 * math.tau * 4
            envelope = 0.32 + 0.68 * (0.5 + 0.5 * math.sin(index * 0.113))
            y = baseline - (math.sin(t) * 0.24 + math.sin(t * 2.8) * 0.10) * (h - 24) * envelope
            points.extend((x, y))
        self.create_line(*points, fill="#D3AA67", width=2, smooth=True)
        self.create_line(9, baseline, wave_width - 5, baseline, fill=BORDER, width=1)
        # RGB parade miniature, visually grouped like the Noir Signal concept.
        band_top = h - 10
        for index, color in enumerate(("#D78A71", "#7FBC92", "#8099D8")):
            band_width = (wave_width - 24) / 3
            base_x = 12 + index * band_width
            for step in range(19):
                x = base_x + step * (band_width - 3) / 18
                amplitude = (0.25 + 0.75 * abs(math.sin(step * (0.22 + index * .035) + index))) * 8
                self.create_line(x, band_top, x, band_top - amplitude, fill=color, width=2)
        # Vectorscope target: polar rings and a chroma-point cloud, decorative only.
        vx = wave_width + (w - wave_width) * 0.50
        vy = h * 0.47
        radius = max(18, min(h * 0.34, (w - wave_width) * 0.36))
        for factor, color in ((1.0, "#6B7F90"), (0.66, "#31495F"), (0.32, "#263C50")):
            r = radius * factor
            self.create_oval(vx-r, vy-r, vx+r, vy+r, outline=color, width=1)
        self.create_line(vx-radius-5, vy, vx+radius+5, vy, fill=BORDER, dash=(2, 3))
        self.create_line(vx, vy-radius-5, vx, vy+radius+5, fill=BORDER, dash=(2, 3))
        self.create_line(vx-radius*.7, vy+radius*.7, vx+radius*.7, vy-radius*.7, fill="#38373C", dash=(2, 3))
        for index in range(52):
            angle = index * 2.399963
            distance = radius * (0.25 + 0.63 * (0.5 + 0.5 * math.sin(index * 1.71)))
            x = vx + math.cos(angle) * distance
            y = vy + math.sin(angle) * distance
            color = ("#D98774", "#7BC49A", "#849DE0")[index % 3]
            dot = 1.0 if index % 4 else 1.7
            self.create_oval(x-dot, y-dot, x+dot, y+dot, fill=color, outline="")
        self.sweep = self.create_line(10, 5, 10, h - 5, fill=ACCENT, width=1, stipple="gray25")

    def _tick(self) -> None:
        if not self.winfo_exists() or REDUCED_MOTION or MOTION_SUSPENDED:
            self._job = None
            return
        w, h = max(1, self.winfo_width()), max(1, self.winfo_height())
        x = 8 + (w - 16) * ((self.phase % 1.0))
        if hasattr(self, "sweep"):
            self.coords(self.sweep, x, 5, x, h - 5)
        self.phase += 0.006
        self._job = self.after(42, self._tick)

    def _on_map(self, _event=None) -> None:
        self.start()

    def _on_unmap(self, _event=None) -> None:
        self.stop()

    def start(self) -> None:
        if (not REDUCED_MOTION and not MOTION_SUSPENDED and self._job is None
                and self.winfo_exists() and self.winfo_ismapped()):
            self._job = self.after(42, self._tick)

    def stop(self) -> None:
        if self._job:
            try:
                self.after_cancel(self._job)
            except tk.TclError:
                pass
            self._job = None


def slider_to_engine_volume(value: float) -> float:
    """Map a perceptual 0..100 fader to the engine's 0..100 linear level.

    The fader travels in a curved dB domain: -60 dB at the floor and 0 dB
    at unity. This gives useful resolution near silence without making the
    middle of the control feel unnaturally quiet.
    """
    position = max(0.0, min(100.0, float(value))) / 100.0
    if position <= 0.0:
        return 0.0
    decibels = -60.0 * ((1.0 - position) ** 2)
    return 100.0 * (10.0 ** (decibels / 20.0))


def engine_volume_to_slider(value: float) -> float:
    """Inverse of :func:`slider_to_engine_volume` for persisted legacy levels."""
    level = max(0.0, min(100.0, float(value)))
    if level <= 0.0:
        return 0.0
    decibels = 20.0 * math.log10(level / 100.0)
    return max(0.0, min(100.0, (1.0 - math.sqrt(max(0.0, min(1.0, -decibels / 60.0)))) * 100.0))


def volume_db_text(value: float) -> str:
    """Return a stable, explicit dB readout for an engine volume percentage."""
    level = max(0.0, min(100.0, float(value)))
    if level <= 0.01:
        return "−∞ dB"
    decibels = 20.0 * math.log10(level / 100.0)
    prefix = "+" if decibels > 0.05 else ""
    return f"{prefix}{decibels:.1f} dB"


def snap_seek_position(
    seconds: float,
    duration: float,
    fps: float | None = None,
    markers: tuple[float, ...] | list[float] = (),
    marker_radius: float = 0.35,
) -> float:
    """Snap to a nearby review marker, otherwise to the nearest decoded frame."""
    limit = max(0.0, float(duration))
    position = max(0.0, min(limit, float(seconds)))
    candidates = [max(0.0, min(limit, float(mark))) for mark in markers]
    if candidates:
        nearest = min(candidates, key=lambda mark: abs(mark - position))
        if abs(nearest - position) <= max(0.0, marker_radius):
            return nearest
    if fps is not None and math.isfinite(float(fps)) and float(fps) > 0.0:
        frame_rate = float(fps)
        position = round(position * frame_rate) / frame_rate
    return max(0.0, min(limit, position))


class SeekCanvas(tk.Canvas):
    """A 44 px interaction target with a deliberately quiet 2–4 px time rail.

    The Canvas is a presentation-only surface for the time axis. Playback and
    decoding remain owned by the FFplay/FFmpeg media layer.
    """

    def __init__(
        self,
        parent: tk.Widget,
        variable: tk.Variable,
        *,
        duration: float = 100.0,
        on_begin: Callable[[], None] | None = None,
        on_change: Callable[[float], None] | None = None,
        on_finish: Callable[[], None] | None = None,
        on_hover: Callable[[float | None, int | None], None] | None = None,
        snapper: Callable[[float], float] | None = None,
        fps_provider: Callable[[], float | None] | None = None,
        background: str = VIDEO_BASE,
        accent: str = ACCENT,
        muted: str = TEXT_MUTED,
        **kwargs,
    ) -> None:
        self.variable = variable
        self.duration = max(1.0, float(duration))
        self.on_begin = on_begin
        self.on_change = on_change
        self.on_finish = on_finish
        self.on_hover = on_hover
        self.snapper = snapper
        self.fps_provider = fps_provider
        self.accent = accent
        self.muted = muted
        self._dragging = False
        self._hovering = False
        self._focused = False
        self._pointer_x: int | None = None
        self._variable_trace = variable.trace_add("write", self._value_changed)
        super().__init__(
            parent,
            height=44,
            bg=background,
            highlightthickness=0,
            bd=0,
            relief="flat",
            takefocus=1,
            cursor="hand2",
            **kwargs,
        )
        self.bind("<Configure>", self._draw, add="+")
        self.bind("<ButtonPress-1>", self._press, add="+")
        self.bind("<B1-Motion>", self._drag, add="+")
        self.bind("<ButtonRelease-1>", self._release, add="+")
        self.bind("<Motion>", self._motion, add="+")
        self.bind("<Leave>", self._leave, add="+")
        self.bind("<FocusIn>", self._focus_in, add="+")
        self.bind("<FocusOut>", self._focus_out, add="+")
        self.bind("<Left>", lambda _event: self._keyboard_step(-1), add="+")
        self.bind("<Right>", lambda _event: self._keyboard_step(1), add="+")
        self.bind("<Home>", lambda _event: self._keyboard_home(), add="+")
        self.bind("<End>", lambda _event: self._keyboard_end(), add="+")

    def set_duration(self, value: float) -> None:
        self.duration = max(1.0, float(value))
        self._draw()

    def set_markers(self, positions: list[float] | tuple[float, ...]) -> None:
        self.markers = tuple(max(0.0, min(self.duration, float(item))) for item in positions)
        self._draw()

    def _track_bounds(self) -> tuple[float, float]:
        width = max(1.0, float(self.winfo_width()))
        return 12.0, max(13.0, width - 12.0)

    def _position_from_x(self, x: float) -> float:
        left, right = self._track_bounds()
        value = max(0.0, min(1.0, (float(x) - left) / max(1.0, right - left))) * self.duration
        if self.snapper is not None:
            value = self.snapper(value)
        return max(0.0, min(self.duration, value))

    def _x_from_position(self, value: float) -> float:
        left, right = self._track_bounds()
        return left + (right - left) * max(0.0, min(1.0, float(value) / self.duration))

    def _value_changed(self, *_args) -> None:
        if self.winfo_exists():
            self._draw()

    def _press(self, event) -> None:
        self._dragging = True
        self.focus_set()
        if self.on_begin:
            self.on_begin()
        self._set_from_x(event.x)
        return None

    def _drag(self, event) -> None:
        if self._dragging:
            self._set_from_x(event.x)
        return None

    def _release(self, _event=None) -> None:
        if self._dragging:
            self._dragging = False
            if self.on_finish:
                self.on_finish()
        self._draw()
        return None

    def _set_from_x(self, x: float) -> None:
        self._pointer_x = int(x)
        value = self._position_from_x(x)
        self.variable.set(value)
        if self.on_change:
            self.on_change(value)
        self._draw()

    def _motion(self, event) -> None:
        self._hovering = True
        self._pointer_x = int(event.x)
        if self.on_hover:
            self.on_hover(self._position_from_x(event.x), self._pointer_x)
        self._draw()

    def _leave(self, _event=None) -> None:
        self._hovering = False
        self._pointer_x = None
        if self.on_hover:
            self.on_hover(None, None)
        self._draw()

    def _focus_in(self, _event=None) -> None:
        self._focused = True
        self._draw()

    def _focus_out(self, _event=None) -> None:
        self._focused = False
        self._draw()

    def _keyboard_step(self, direction: int) -> str:
        current = float(self.variable.get())
        fps = self._fps_hint()
        step = 1.0 / fps if fps else 1.0
        value = max(0.0, min(self.duration, current + direction * step))
        if self.snapper:
            value = self.snapper(value)
        if self.on_begin:
            self.on_begin()
        self.variable.set(value)
        if self.on_change:
            self.on_change(value)
        if self.on_finish:
            self.on_finish()
        return "break"

    def _keyboard_home(self) -> str:
        self.variable.set(0.0)
        if self.on_begin:
            self.on_begin()
        if self.on_finish:
            self.on_finish()
        return "break"

    def _keyboard_end(self) -> str:
        self.variable.set(self.duration)
        if self.on_begin:
            self.on_begin()
        if self.on_finish:
            self.on_finish()
        return "break"

    def _fps_hint(self) -> float | None:
        if self.fps_provider is None:
            return None
        try:
            value = self.fps_provider()
            return float(value) if value and float(value) > 0 else None
        except (TypeError, ValueError):
            return None

    def _draw(self, _event=None) -> None:
        if not self.winfo_exists():
            return
        self.delete("all")
        width = max(1, self.winfo_width())
        height = max(1, self.winfo_height())
        y = height / 2.0
        left, right = self._track_bounds()
        position = float(self.variable.get()) if self.variable is not None else 0.0
        current_x = self._x_from_position(position)
        track_width = max(1.0, right - left)
        line_width = 4.0 if self._hovering or self._dragging or self._focused else 2.2
        self.create_line(left, y, right, y, fill=BORDER, width=line_width, capstyle="round")
        if current_x > left:
            self.create_line(left, y, current_x, y, fill=self.accent, width=line_width, capstyle="round")
            self.create_line(left, y, current_x, y, fill=ACCENT_HOVER, width=max(1.0, line_width * 0.22), capstyle="round")
        for marker in getattr(self, "markers", ()):
            x = self._x_from_position(marker)
            self.create_line(x, y - 8, x, y + 8, fill=METAL_GOLD, width=1.4)
            self.create_polygon(x, y - 10, x - 3, y - 5, x + 3, y - 5, fill=METAL_GOLD, outline="")
        if self._focused:
            self.create_oval(left - 6, y - 13, right + 6, y + 13, outline=FOCUS, width=2)
        glow = 4.5 if self._hovering or self._dragging else 2.2
        self.create_oval(current_x - glow * 2.6, y - glow * 2.6,
                         current_x + glow * 2.6, y + glow * 2.6,
                         fill=FOCUS, outline="")
        self.create_oval(current_x - 5.4, y - 5.4, current_x + 5.4, y + 5.4,
                         fill="#F6F7F4", outline=self.accent, width=1.4)
        if self._hovering and self._pointer_x is not None:
            preview_x = max(42, min(width - 42, float(self._pointer_x)))
            self.create_line(self._pointer_x, y - 9, self._pointer_x, y + 9,
                             fill=METAL_GOLD, width=1, dash=(2, 2))
            self.create_oval(preview_x - 3, y - 3, preview_x + 3, y + 3,
                             fill=METAL_GOLD, outline="")


class FaderCanvas(tk.Canvas):
    """44 px high volume fader; its values map through the app's dB taper."""

    def __init__(
        self,
        parent: tk.Widget,
        variable: tk.Variable,
        *,
        on_change: Callable[[float], None] | None = None,
        background: str = SURFACE,
        accent: str = ACCENT,
        **kwargs,
    ) -> None:
        self.variable = variable
        self.on_change = on_change
        self.accent = accent
        self._dragging = False
        self._hover = False
        self._focused = False
        self._trace = variable.trace_add("write", self._value_changed)
        kwargs.setdefault("height", 44)
        super().__init__(parent, bg=background, highlightthickness=0, bd=0,
                         takefocus=1, cursor="hand2", **kwargs)
        self.bind("<Configure>", self._draw, add="+")
        self.bind("<ButtonPress-1>", self._press, add="+")
        self.bind("<B1-Motion>", self._drag, add="+")
        self.bind("<ButtonRelease-1>", self._release, add="+")
        self.bind("<Enter>", lambda _event: self._set_hover(True), add="+")
        self.bind("<Leave>", lambda _event: self._set_hover(False), add="+")
        self.bind("<FocusIn>", lambda _event: self._set_focus(True), add="+")
        self.bind("<FocusOut>", lambda _event: self._set_focus(False), add="+")
        self.bind("<Left>", lambda _event: self._step(-2), add="+")
        self.bind("<Right>", lambda _event: self._step(2), add="+")
        self.bind("<Shift-Left>", lambda _event: self._step(-2, shift=True), add="+")
        self.bind("<Shift-Right>", lambda _event: self._step(2, shift=True), add="+")
        self.bind("<Control-Left>", lambda _event: self._step(-2, control=True), add="+")
        self.bind("<Control-Right>", lambda _event: self._step(2, control=True), add="+")

    def instate(self, states) -> bool:
        return self._dragging if "pressed" in states else False

    def _value_changed(self, *_args) -> None:
        if self.winfo_exists():
            self._draw()

    def _set_hover(self, value: bool) -> None:
        self._hover = bool(value)
        self._draw()

    def _set_focus(self, value: bool) -> None:
        self._focused = bool(value)
        self._draw()

    def _position(self, x: float) -> None:
        left, right = 8.0, max(9.0, float(self.winfo_width()) - 8.0)
        value = max(0.0, min(100.0, (float(x) - left) / max(1.0, right - left) * 100.0))
        self.variable.set(value)
        if self.on_change:
            self.on_change(value)

    def _press(self, event) -> None:
        self._dragging = True
        self.focus_set()
        self._position(event.x)
        return None

    def _drag(self, event) -> None:
        if self._dragging:
            self._position(event.x)
        return None

    def _release(self, _event=None) -> None:
        self._dragging = False
        self._draw()
        return None

    def _step(self, value: float, *, shift: bool = False, control: bool = False) -> str:
        amount = modifier_step(value, shift=shift, control=control)
        result = max(0.0, min(100.0, float(self.variable.get()) + math.copysign(amount, value)))
        self.variable.set(result)
        if self.on_change:
            self.on_change(result)
        return "break"

    def _draw(self, _event=None) -> None:
        if not self.winfo_exists():
            return
        self.delete("all")
        width, height = max(1, self.winfo_width()), max(1, self.winfo_height())
        left, right = 8.0, max(9.0, float(width) - 8.0)
        y = height / 2.0
        value = max(0.0, min(100.0, float(self.variable.get())))
        knob_x = left + (right - left) * value / 100.0
        thickness = 4 if self._hover or self._dragging or self._focused else 2
        self.create_line(left, y, right, y, fill="#344554", width=thickness, capstyle="round")
        if value > 0:
            self.create_line(left, y, knob_x, y, fill=self.accent, width=thickness, capstyle="round")
        if self._focused:
            self.create_rectangle(1, 2, width - 2, height - 3, outline=FOCUS, width=1)
        radius = 5.5 if self._hover or self._dragging else 4.5
        self.create_oval(knob_x - radius - 2, y - radius - 2, knob_x + radius + 2, y + radius + 2,
                         fill=self.accent, outline="")
        self.create_oval(knob_x - radius, y - radius, knob_x + radius, y + radius,
                         fill="#F5F5F2", outline=self.accent, width=1)
