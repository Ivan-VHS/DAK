//!HOOK SCALED
//!BIND HOOKED
//!DESC Noi Cinema Vignette — subtle lens falloff
vec4 hook() {
    vec4 c = HOOKED_tex(HOOKED_pos);
    vec2 d = HOOKED_pos - vec2(0.5);
    float v = smoothstep(0.98, 0.22, dot(d, d) * 1.8);
    return vec4(c.rgb * mix(0.92, 1.0, v), c.a);
}
