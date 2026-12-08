vec2 aabb_bounds(vec3 origin, vec3 direction, const vec3 aabb_min, const vec3 aabb_max)
{
    vec3 invDir = 1.f / direction;
    vec3 t0 = (aabb_min - origin) * invDir;
    vec3 t1 = (aabb_max - origin) * invDir;
    //float3 tMin = min(t0, t1);
    vec3 tMax = max(t0, t1);

    float tNear = max(max(min(t0.x, t1.x), min(t0.y, t1.y)), min(t0.z, t1.z));
    float tFar = min(min(tMax.x, tMax.y), tMax.z);

    tNear = max(tNear, EPSILON);

    return tFar >= tNear ? vec2(tNear, tFar) : vec2(FLT_MAX);
}
