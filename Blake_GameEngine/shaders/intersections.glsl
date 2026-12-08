// TODO: rethink how we pass volumes around
// for now, not worrying about it because we only have one (and no BVH anyways)
// TODO: going to assume that each volume's adjacency list has been updated to match their actual indicies
vec4 intersectVolume(vec3 origin, vec3 direction, uint volumeIndex, uint startCell, float startTime, uint aabbIndex)
{
    float maxIntersections = 50.f;
    float intersections = 0.f;
    // TODO: get starting point - right now this is actually "first point"
    uint currentCell = startCell;
    uint lastCell = ranges[volumeIndex].x + ranges[volumeIndex].y;
    uint baseOffset = ranges[volumeIndex].z;
    uint baseAdjacency = ranges[volumeIndex].w;
    AABB aabb = boundingBoxes[aabbIndex];
    vec2 aabbBounds = aabb_bounds(origin, direction, aabb.min.xyz, aabb.max.xyz);
    // TODO: entry time
    float tCurrent = max(aabbBounds.x, startTime);

    while (intersections < maxIntersections)
    {
        float bestT = FLT_MAX;
        uint nextCell = lastCell + 1; // Using an out of bounds cell as DEAD, TODO: this is probably a bad idea
        vec3 currentPoint = points[currentCell].xyz;
        // get adjacency list of neighbors
        for (uint edge = offsets[currentCell]; edge < offsets[currentCell + 1u]; ++edge)
        {
            uint neighborCell = adjacency[edge];


            vec3 neighborPoint = points[neighborCell].xyz;
            vec3 n = neighborPoint - currentPoint;
            float denom = dot(direction, n);
            if (denom <= EPSILON)
            {
                continue;
            }
            float t = dot((currentPoint + neighborPoint) / 2.f - origin, n) / denom;
            if (t <= tCurrent + EPSILON)
            {
                continue;
            }
            if (t < bestT)
            {
                bestT = t;
                nextCell = neighborCell;
            }
        }
        if (nextCell > lastCell || bestT > aabbBounds.y) // TODO: or outside volume AABB
        {
            // TODO: colors/new rays/collisions/etc
            return vec4(intersections / maxIntersections);
        }

        tCurrent = bestT;
        currentCell = nextCell;

        intersections += 1.f;

        // for each neighbor:
        //      check intersection
        // if closest face = NONE:
        //      stop
        // else:
        //      get next point and continue

    }
    return vec4(intersections / maxIntersections);
}
