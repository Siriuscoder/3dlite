// GBuffer layer 0:
// xyz = world position
// w   = packed geometric normal
uniform sampler2DArray GBuffer;
uniform int FrameCounter;
// ----------------------------------------------------------
// GBuffer helpers
// ----------------------------------------------------------
bool getGBufferData(ivec2 pixelCoord, out vec3 viewPosition, out vec3 viewOriginNormal)
{
    vec4 data = texelFetch(GBuffer, ivec3(pixelCoord, 0), 0);
    // check for geometry missing 
    if (data.w == 0.0)
    {
        return false;
    }

    viewPosition = worldToView(data.xyz);
    viewOriginNormal = worldToViewDir(unpackNormalFromF32(data.w));
    return true;
}

bool getGBufferData(ivec2 pixelCoord, out vec3 viewPosition)
{
    vec4 data = texelFetch(GBuffer, ivec3(pixelCoord, 0), 0);
    // check for geometry missing 
    if (isnan(data.w))
    {
        return false;
    }

    viewPosition = worldToView(data.xyz);
    return true;
}

// Select nearest visible surface from the 2x2 block.
bool loadOrigins(ivec2 bounds, ivec2 halfPixel, out ivec2 fullPixel, out vec3 viewPosition, out vec3 viewOriginNormal)
{
    ivec2 base = halfPixel * 2;

    bool found = false;
    float nearestZ = -1e30;

    for (int y = 0; y < 2; ++y)
    {
        for (int x = 0; x < 2; ++x)
        {
            ivec2 p = base + ivec2(x, y);

            if (any(greaterThanEqual(p, bounds)))
                continue;

            vec3 sampleViewPos, sampleViewNormal;
            if (!getGBufferData(p, sampleViewPos, sampleViewNormal))
                continue;

            float viewZ = sampleViewPos.z;
            // In OpenGL view space, visible geometry
            // lies at negative Z. Larger Z = closer.
            if (!found || viewZ > nearestZ)
            {
                found = true;
                nearestZ = viewZ;
                viewPosition = sampleViewPos;
                viewOriginNormal = sampleViewNormal;
                fullPixel = p;
            }
        }
    }

    return found;
}

bool sampleViewPositionNormal(ivec2 bounds, vec2 uv, out vec3 viewPosition, out vec3 viewNormal)
{
    if (any(lessThan(uv, vec2(0.0))) || any(greaterThanEqual(uv, vec2(1.0))))
    {
        return false;
    }

    ivec2 pixel = ivec2(floor(uv * vec2(bounds)));
    return getGBufferData(pixel, viewPosition, viewNormal);
}

// Full-resolution point sampling, without interpolation.
bool sampleViewPosition(ivec2 bounds, vec2 uv, out vec3 viewPosition)
{
    if (any(lessThan(uv, vec2(0.0))) || any(greaterThanEqual(uv, vec2(1.0))))
    {
        return false;
    }

    ivec2 pixel = ivec2(floor(uv * vec2(bounds)));
    return getGBufferData(pixel, viewPosition);
}

mat3 buildBasis(vec3 n, float angle)
{
    vec3 up = abs(n.z) < 0.999
        ? vec3(0.0, 0.0, 1.0)
        : vec3(1.0, 0.0, 0.0);

    vec3 t = normalize(cross(up, n));
    vec3 b = cross(n, t);

    float s = sin(angle);
    float c = cos(angle);

    vec3 tangent = t * c + b * s;
    vec3 bitangent = cross(n, tangent);

    return mat3(tangent, bitangent, n);
}

float hashUint(uint x)
{
    x ^= x >> 16u;
    x *= 0x7feb352du;
    x ^= x >> 15u;
    x *= 0x846ca68bu;
    x ^= x >> 16u;

    return float(x) * (1.0 / 4294967296.0);
}

vec2 genGoldNoise(ivec2 pixelCoord)
{
    float seed = hashUint(uint(FrameCounter));

    return vec2(
        goldNoise(vec2(pixelCoord) + vec2(1000.0, 2000.0) * seed),
        goldNoise(vec2(pixelCoord) + vec2(2000.0, 3000.0) * seed)
    );
}

vec2 getHaltonNoise(ivec2 pixelCoord)
{
    float seed = hashUint(uint(FrameCounter));
    return Halton2D(pixelCoord.x + pixelCoord.y + int(5000.0 * seed));
}
