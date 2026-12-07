#extension GL_ARB_gpu_shader5 : enable

#ifdef LITE3D_BINDLESS_TEXTURE_PIPELINE
#extension GL_ARB_shader_draw_parameters : require
#extension GL_ARB_bindless_texture : require
#endif

#ifdef LITE3D_ENV_PROBE_MAX
#extension GL_ARB_texture_cube_map_array : require
#endif

#define LITE3D_SH_COEFFS                               9
// Environment probe layout
struct EnvironmentProbeStruct
{
    vec4 position;      // Probe position
    mat4 projView[6];   // View-Projection matrix for every cube face
    vec4 sh[LITE3D_SH_COEFFS];
    uint flags;
};

#define LITE3D_ENV_PROBE_FLAG_IRRADIANCE                            uint(1 << 0)
#define LITE3D_ENV_PROBE_FLAG_SPECULAR                              uint(1 << 1)
#define LITE3D_ENV_PROBE_FLAG_REUSABLE                              uint(1 << 2)
#define LITE3D_ENV_PROBE_FLAG_SPECULAR_PARALLAX_CORRECTION          uint(1 << 3)

struct AngularInfo
{
    vec3 viewDir;           // view direction
    vec3 viewReflectDir;    // view reflection direction
    vec3 lightDir;          // light direction
    float lightDistance;
    bool isOutside;
    float NdotV;
    float NdotL;
    float HdotV;
    float NdotH;
    float LdotV;
};

struct LightSource
{
    vec4 position;
    vec4 direction;
    vec4 diffuse;
    vec4 directionUP;
    float radiance;
    float influenceDistance;
    float maxInfluence;
    float minRadianceCutOff;
    float innerCone; // Rad
    float outerCone; // Rad
    float attenuationConstant;
    float attenuationLinear;
    float attenuationQuadratic;
    float areaWidth;
    float areaHeight;
    int shadowIndex;
    uint flags;
    float radius;
    uint reserved2;
    uint reserved3;
};

#define LITE3D_LIGHT_POINT                                  uint(1 << 0)
#define LITE3D_LIGHT_DIRECTIONAL                            uint(1 << 1)
#define LITE3D_LIGHT_SPOT                                   uint(1 << 2)
#define LITE3D_LIGHT_DISK_AREA                              uint(1 << 3)
#define LITE3D_LIGHT_RECT_AREA                              uint(1 << 4)
#define LITE3D_LIGHT_ENABLED                                uint(1 << 5)
#define LITE3D_LIGHT_SHADOW_STATIC                          uint(1 << 6)
#define LITE3D_LIGHT_SHADOW_DYNAMIC                         uint(1 << 7)
#define LITE3D_LIGHT_SHADOW_PCF3x3                          uint(1 << 8)
#define LITE3D_LIGHT_SHADOW_PCF_ADAPTIVE                    uint(1 << 9)
#define LITE3D_LIGHT_SHADOW_POISSON                         uint(1 << 10)
#define LITE3D_LIGHT_SHADOW_SSS                             uint(1 << 11)
#define LITE3D_LIGHT_SHADOW_VSM                             uint(1 << 12)

#define LITE3D_MATERIAL_NORMAL_MAPPING_TANGENT              uint(1 << 0)
#define LITE3D_MATERIAL_NORMAL_MAPPING_TANGENT_BITANGENT    uint(1 << 1)
#define LITE3D_MATERIAL_ENVIRONMENT_TEXTURE                 uint(1 << 2)
#define LITE3D_MATERIAL_ENVIRONMENT_MULTI_PROBE             uint(1 << 3)
#define LITE3D_MATERIAL_SPECULAR_PARALLAX_CORRECTION         uint(1 << 4)

#define TEXTURE_FLAG_EMPTY                                  uint(0)
#define TEXTURE_FLAG_LOADED                                 uint(1 << 0)
#define TEXTURE_FLAG_ALBEDO                                 uint(1 << 1)
#define TEXTURE_FLAG_EMISSION                               uint(1 << 2)
#define TEXTURE_FLAG_ALPHA_MASK                             uint(1 << 3)
#define TEXTURE_FLAG_NORMAL_RG                              uint(1 << 4)
#define TEXTURE_FLAG_NORMAL_RGB                             uint(1 << 5)
#define TEXTURE_FLAG_AO                                     uint(1 << 6)
#define TEXTURE_FLAG_SPECULAR                               uint(1 << 7)
#define TEXTURE_FLAG_ROUGHNESS                              uint(1 << 8)
#define TEXTURE_FLAG_METALLIC                               uint(1 << 9)
#define TEXTURE_FLAG_SPECULAR_ROUGNESS_METALLIC             uint(1 << 10)
#define TEXTURE_FLAG_ROUGNESS_METALLIC                      uint(1 << 11)
#define TEXTURE_FLAG_ENVIRONMENT                            uint(1 << 12)
#define TEXTURE_FLAG_ENVIRONMENT_PROBE                      uint(1 << 13)
#define TEXTURE_FLAG_USE_HANDLE                             uint(1 << 14)
#define TEXTURE_FLAG_BUFFER                                 uint(1 << 15)
#define TEXTURE_FLAG_COMPRESSED                             uint(1 << 16)
#define TEXTURE_FLAG_NORMALIZED                             uint(1 << 17)
#define TEXTURE_FLAG_SIGNED                                 uint(1 << 18)

#ifdef LITE3D_BINDLESS_TEXTURE_PIPELINE

struct TextureHandle
{
    uvec2 textureId;
    uint flags;
    uint reserved;
};

struct TextureCubeHandle
{
    uvec2 textureId;
    uint flags;
    uint reserved;
};

struct TextureCubeArrayHandle
{
    uvec2 textureId;
    uint flags;
    uint reserved;
};

struct ChunkInvocationInfo
{
    mat4 modelMatrix;
    mat4 normalMatrix;
    uint materialIndex;
    uint flags;
    int skeletonTransformIndex;
    uint reserved02;
};

#ifdef LITE3D_VERTEX_SKELETON_DEFORM
void skeletonDeform(inout ChunkInvocationInfo chunkInfo, ivec4 boneIndexes, vec4 boneWeights);
#endif

ChunkInvocationInfo getInvocationInfo();

#endif

struct Material
{
    vec4 albedo;
    vec4 emission;
    vec4 F0;
    vec4 normalScale;
    float alpha;
    float specular;
    float roughness;
    float metallic;
    float envDiffuse;
    float envSpecular;
    float ior;
    float emissionStrength;
    float environmentUVScale;
    int environmentSingleProbeIndex;
    float sheen;
    float subSurfaceScattering;
    uint flags;
    uint reserved[3];
#ifdef LITE3D_BINDLESS_TEXTURE_PIPELINE
    TextureHandle slot[8];
    TextureCubeHandle environment;
    TextureCubeArrayHandle environmentProbe;
    TextureCubeArrayHandle environmentProbeDepth;
#endif
};

struct Surface
{
    Material material;
    uint materialIndex;
    vec3 wv;
    vec2 uv;
    vec3 normal;
    vec3 geoNormal;
    vec3 bentNormal;
    float ao;
    vec3 F0;
};

struct SufraceLighting
{
    vec3 diffuseEnergy;
    vec3 diffuse;
    vec3 specular;
};
