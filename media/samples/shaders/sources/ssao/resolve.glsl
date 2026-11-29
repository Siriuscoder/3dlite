uniform sampler2D AOMap;
uniform int AOEnabled;

vec4 resolveBent(ivec2 pixelCoord, in Surface surface)
{
    if (AOEnabled == 0)
    {
        return vec4(surface.geoNormal, 1.0);
    }

    ivec2 halfSize = textureSize(AOMap, 0);
    // Координаты в half-resolution текстуре
    vec2 halfPos = (vec2(pixelCoord) + 0.5) * 0.5 - 0.5;
    ivec2 base = ivec2(floor(halfPos));
    // Линейная глубина текущего пикселя
    float currentDepth = -worldToView(surface.wv).z;

    float minDiff = 1e20;
    float bestAO = 1.0;

    for (int y = 0; y < 2; ++y)
    {
        for (int x = 0; x < 2; ++x)
        {
            ivec2 offset = ivec2(x, y);
            ivec2 sampleCoord = clamp(base + offset, ivec2(0), halfSize - 1);
            vec4 sampleData = texelFetch(AOMap, sampleCoord, 0);

            float sampleAO = sampleData.z;
            float sampleDepth = sampleData.w;

            // Вес по глубине
            float depthDiff = abs(sampleDepth - currentDepth);
            if (depthDiff < minDiff)
            {
                minDiff = depthDiff;
                bestAO = sampleAO;
            }
        }
    }

    return vec4(surface.geoNormal, bestAO);
}
