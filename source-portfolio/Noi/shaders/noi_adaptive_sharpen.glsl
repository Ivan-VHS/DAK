//!HOOK SCALED
//!BIND HOOKED
//!DESC Noi Adaptive Detail — restrained edge-aware sharpening
vec4 hook() {
    vec2 p = HOOKED_pos;
    vec2 px = HOOKED_pt;
    vec4 c = HOOKED_tex(p);
    vec3 n = (HOOKED_tex(p + vec2(px.x, 0.0)).rgb + HOOKED_tex(p - vec2(px.x, 0.0)).rgb
            + HOOKED_tex(p + vec2(0.0, px.y)).rgb + HOOKED_tex(p - vec2(0.0, px.y)).rgb) * 0.25;
    float edge = clamp(length(c.rgb - n) * 3.0, 0.0, 1.0);
    vec3 outc = c.rgb + (c.rgb - n) * (0.16 * edge);
    return vec4(clamp(outc, 0.0, 1.0), c.a);
}
