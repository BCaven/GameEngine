void makeRay(ivec2 px, ivec2 size, out vec3 direction)
{
    vec2 ndcXY = ((vec2(px) + vec2(0.5)) / vec2(size)) * 2.0 - 1.0;

    vec4 nearH = invViewProj * vec4(ndcXY, -1.0, 1.0);
    vec4 farH = invViewProj * vec4(ndcXY, 1.0, 1.0);

    vec3 nearWorld = nearH.xyz / nearH.w;
    vec3 farWorld = farH.xyz / farH.w;
    direction = normalize(farWorld - nearWorld);
}
