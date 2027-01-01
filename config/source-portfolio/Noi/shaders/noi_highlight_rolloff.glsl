//!HOOK SCALED
//!BIND HOOKED
//!DESC Noi Highlight Rolloff — soft peak compression
vec4 hook() {
    vec4 c = HOOKED_tex(HOOKED_pos);
    vec3 x = max(c.rgb, vec3(0.0));
    vec3 excess = max(x - vec3(0.78), vec3(0.0));
    x = min(x, vec3(0.78)) + excess / (vec3(1.0) + excess * 1.7);
    return vec4(clamp(x, 0.0, 1.0), c.a);
}
