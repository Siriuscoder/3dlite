#include "samples:shaders/sources/common/structs_inc.glsl"

layout(triangles) in;
layout(triangle_strip, max_vertices = LITE3D_ENV_PROBE_GS_MAX_VERTICES) out;

layout(std140) uniform EnvProbesIndex
{
    ivec4 probesIndex[LITE3D_ENV_PROBE_MAX / 4 + 1];
};

in vec3 iuv_g[];
out vec3 iuv;    // UVs

#include "samples:shaders/sources/pipeline/gi_pass/utils.glsl"

void main()
{
    int indexCount = probesIndex[0].x;

    vec3 direction[3];
    for (int j = 0; j < 3; ++j)
    {
        direction[j] = gl_in[j].gl_Position.xyz;
    }

    for (int ic = 1; ic <= indexCount; ++ic)
    {
        int index = probesIndex[ic / 4][ic % 4];

        for (int face = 0; face < 6; ++face)
        {
            gl_Layer = index * 6 + face;

            for (int j = 0; j < 3; ++j)
            {
                // Проекция cubemap без матриц
                vec4 clip = cubeFaceProjection(direction[j], face);

                gl_Position = clip.xyww;
                iuv = iuv_g[j];

                EmitVertex();
            }

            EndPrimitive();
        }
    }
}