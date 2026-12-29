//!HOOK SCALED
//!BIND HOOKED
//!DESC Noi Soft Focus Peaking
vec4 hook() {
    vec2 p = HOOKED_pos;
    vec2 px = HOOKED_pt;
    vec3 c = HOOKED_tex(p).rgb;
    vec3 l = HOOKED_tex(p + vec2(px.x, 0.0)).rgb;
    vec3 r = HOOKED_tex(p - vec2(px.x, 0.0)).rgb;
    vec3 u = HOOKED_tex(p + vec2(0.0, px.y)).rgb;
    vec3 d = HOOKED_tex(p - vec2(0.0, px.y)).rgb;
    float edge = length((l - r) + (u - d));
    float peak = smoothstep(0.08, 0.22, edge) * 0.45;
    return vec4(mix(c, vec3(0.08, 0.72, 0.78), peak), 1.0);
}
