//!HOOK SCALED
//!BIND HOOKED
//!DESC Noi Local Contrast — controlled midtone density
vec4 hook() {
    vec2 p = HOOKED_pos;
    vec2 px = HOOKED_pt * 2.0;
    vec4 c = HOOKED_tex(p);
    vec3 avg = (HOOKED_tex(p + vec2(px.x,0.0)).rgb + HOOKED_tex(p - vec2(px.x,0.0)).rgb
              + HOOKED_tex(p + vec2(0.0,px.y)).rgb + HOOKED_tex(p - vec2(0.0,px.y)).rgb) * 0.25;
    vec3 y = vec3(dot(c.rgb, vec3(0.2126,0.7152,0.0722)));
    vec3 detail = (c.rgb - avg) * 0.06;
    return vec4(clamp(c.rgb + detail * smoothstep(0.04,0.35,y),0.0,1.0),c.a);
}
