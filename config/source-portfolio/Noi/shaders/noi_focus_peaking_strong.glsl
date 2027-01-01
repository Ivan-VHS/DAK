//!HOOK SCALED
//!BIND HOOKED
//!DESC Noi Strong Focus Peaking
vec4 hook() {
    vec2 p = HOOKED_pos;
    vec2 px = HOOKED_pt;
    vec3 c = HOOKED_tex(p).rgb;
    vec3 l = HOOKED_tex(p + vec2(px.x, 0.0)).rgb;
    vec3 r = HOOKED_tex(p - vec2(px.x, 0.0)).rgb;
    vec3 u = HOOKED_tex(p + vec2(0.0, px.y)).rgb;
    vec3 d = HOOKED_tex(p - vec2(0.0, px.y)).rgb;
    float edge = length((l - r) + (u - d));
    float peak = smoothstep(0.035, 0.12, edge) * 0.95;
    vec3 tint = vec3(0.98, 0.20, 0.56);
    return vec4(mix(c, tint, peak), 1.0);
}
