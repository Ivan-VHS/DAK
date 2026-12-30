//!HOOK SCALED
//!BIND HOOKED
//!DESC Noi Optical Chroma Fringe — minimal RGB edge split
vec4 hook() {
    vec2 p = HOOKED_pos;
    vec2 d = (p - vec2(0.5)) * HOOKED_pt * 0.55;
    vec4 center = HOOKED_tex(p);
    float r = HOOKED_tex(p + d).r;
    float b = HOOKED_tex(p - d).b;
    return vec4(r, center.g, b, center.a);
}
