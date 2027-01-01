//!HOOK SCALED
//!BIND HOOKED
//!DESC Noi Line Art Edge Guard — dark contour preservation
vec4 hook() {
    vec2 p = HOOKED_pos;
    vec2 px = HOOKED_pt;
    vec4 c = HOOKED_tex(p);
    float y = dot(c.rgb, vec3(0.2126,0.7152,0.0722));
    float n = dot(HOOKED_tex(p + px).rgb, vec3(0.2126,0.7152,0.0722));
    float edge = smoothstep(0.07,0.22,abs(y-n));
    vec3 outc = mix(c.rgb, min(c.rgb,vec3(y)), edge * 0.08);
    return vec4(outc,c.a);
}
