//!HOOK SCALED
//!BIND HOOKED
//!DESC Noi Microcontrast — subtle local contrast
vec4 hook() {
    vec2 p = HOOKED_pos;
    vec2 px = HOOKED_pt;
    vec4 c = HOOKED_tex(p);
    vec3 avg = (HOOKED_tex(p + px).rgb + HOOKED_tex(p - px).rgb
              + HOOKED_tex(p + vec2(px.x, -px.y)).rgb + HOOKED_tex(p - vec2(px.x, -px.y)).rgb) * 0.25;
    return vec4(clamp(c.rgb + (c.rgb - avg) * 0.08, 0.0, 1.0), c.a);
}
