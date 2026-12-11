#include "samples:shaders/sources/common/structs_inc.glsl"

layout(triangles) in;
layout(triangle_strip, max_vertices = LITE3D_ENV_PROBE_GS_MAX_VERTICES) out;

layout(std430) readonly buffer EnvProbesData
{
    EnvironmentProbeStruct probes[LITE3D_ENV_PROBE_MAX];
};

layout(std140) uniform EnvProbesIndex
{
    ivec4 probesIndex[LITE3D_ENV_PROBE_MAX / 4 + 1];
};

in vec2 iuv_g[];
in vec3 iwn_g[];

out vec2 iuv;
out vec3 iwv;
out vec3 iwn;

#ifdef LITE3D_BINDLESS_TEXTURE_PIPELINE
layout(location = 1) flat in int drawID_g[];
layout(location = 1) flat out int drawID;
#endif

#include "samples:shaders/sources/pipeline/gi_pass/utils.glsl"

void main()
{
    int indexCount = probesIndex[0].x;

    const float zNear = LITE3D_ENV_PROBE_ZNEAR;
    const float zFar  = LITE3D_ENV_PROBE_ZFAR;

    const float A = (zFar + zNear) / (zFar - zNear);
    const float B = (2.0 * zFar * zNear) / (zFar - zNear);

    // Вершины уже находятся в world space
    vec3 worldPos[3];
    for (int j = 0; j < 3; ++j)
    {
        vec4 wp = gl_in[j].gl_Position;
        worldPos[j] = wp.xyz / wp.w;
    }

    for (int ic = 1; ic <= indexCount; ++ic)
    {
        int index = probesIndex[ic / 4][ic % 4];
        vec3 probePos = probes[index].position.xyz;

        vec3 direction[3];
        for (int j = 0; j < 3; ++j)
        {
            direction[j] = worldPos[j] - probePos;
        }

        for (int face = 0; face < 6; ++face)
        {
            gl_Layer = index * 6 + face;

            for (int j = 0; j < 3; ++j)
            {
                // Перспективно корректная world-space позиция
                iwv = worldPos[j];

                // Проекция cubemap без матриц
                vec4 clip = cubeFaceProjection(direction[j], face);
                clip.z = A * clip.w - B;

                gl_Position = clip;

                iuv = iuv_g[j];
                iwn = iwn_g[j];

#ifdef LITE3D_BINDLESS_TEXTURE_PIPELINE
                drawID = drawID_g[j];
#endif

                EmitVertex();
            }

            EndPrimitive();
        }
    }
}