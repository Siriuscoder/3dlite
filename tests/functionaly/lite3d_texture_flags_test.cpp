#include <gtest/gtest.h>
#include <lite3d/lite3d_glext.h>
#include <lite3dpp/lite3dpp_main.h>
#include <lite3dpp/lite3dpp_material_pbr.h>

using namespace lite3dpp;

TEST(TextureFormatFlags, UnsignedNormalized)
{
    for (uint32_t format : { LITE3D_TEXTURE_INTERNAL_R8, LITE3D_TEXTURE_INTERNAL_RG16,
        LITE3D_TEXTURE_INTERNAL_RGB8, LITE3D_TEXTURE_INTERNAL_RGBA8, LITE3D_TEXTURE_INTERNAL_RGBA16,
        LITE3D_TEXTURE_INTERNAL_SRGB8_ALPHA8, GL_COMPRESSED_RED_RGTC1_EXT,
        GL_COMPRESSED_RED_GREEN_RGTC2_EXT, GL_COMPRESSED_RGBA_BPTC_UNORM_EXT,
        GL_COMPRESSED_SRGB_ALPHA_BPTC_UNORM_EXT, GL_COMPRESSED_RGBA_S3TC_DXT5_EXT })
    {
        EXPECT_EQ(lite3d_texture_unit_format_flags(format), LITE3D_TEXTURE_FLAG_NORMALIZED);
    }
}

TEST(TextureFormatFlags, SignedNormalized)
{
    for (uint32_t format : { LITE3D_TEXTURE_INTERNAL_R8_SNORM, LITE3D_TEXTURE_INTERNAL_R16_SNORM,
        LITE3D_TEXTURE_INTERNAL_RG8_SNORM, LITE3D_TEXTURE_INTERNAL_RG16_SNORM,
        LITE3D_TEXTURE_INTERNAL_RGB8_SNORM, LITE3D_TEXTURE_INTERNAL_RGB16_SNORM,
        LITE3D_TEXTURE_INTERNAL_RGBA8_SNORM, LITE3D_TEXTURE_INTERNAL_RGBA16_SNORM,
        GL_COMPRESSED_SIGNED_RED_RGTC1_EXT, GL_COMPRESSED_SIGNED_RED_GREEN_RGTC2_EXT })
    {
        EXPECT_EQ(lite3d_texture_unit_format_flags(format),
            LITE3D_TEXTURE_FLAG_NORMALIZED | LITE3D_TEXTURE_FLAG_SIGNED);
    }
}

TEST(TextureFormatFlags, SignedIntegerAndFloat)
{
    for (uint32_t format : { LITE3D_TEXTURE_INTERNAL_R8I, LITE3D_TEXTURE_INTERNAL_R16I,
        LITE3D_TEXTURE_INTERNAL_R32I, LITE3D_TEXTURE_INTERNAL_RG8I, LITE3D_TEXTURE_INTERNAL_RG16I,
        LITE3D_TEXTURE_INTERNAL_RG32I, LITE3D_TEXTURE_INTERNAL_RGB8I, LITE3D_TEXTURE_INTERNAL_RGB16I,
        LITE3D_TEXTURE_INTERNAL_RGB32I, LITE3D_TEXTURE_INTERNAL_RGBA8I, LITE3D_TEXTURE_INTERNAL_RGBA16I,
        LITE3D_TEXTURE_INTERNAL_RGBA32I, LITE3D_TEXTURE_INTERNAL_R16F, LITE3D_TEXTURE_INTERNAL_R32F,
        LITE3D_TEXTURE_INTERNAL_RG16F, LITE3D_TEXTURE_INTERNAL_RG32F, LITE3D_TEXTURE_INTERNAL_RGB16F,
        LITE3D_TEXTURE_INTERNAL_RGB32F, LITE3D_TEXTURE_INTERNAL_RGBA16F, LITE3D_TEXTURE_INTERNAL_RGBA32F })
    {
        EXPECT_EQ(lite3d_texture_unit_format_flags(format), LITE3D_TEXTURE_FLAG_SIGNED);
    }
}

TEST(TextureFormatFlags, UnsignedIntegerAndFloat)
{
    for (uint32_t format : { LITE3D_TEXTURE_INTERNAL_R8UI, LITE3D_TEXTURE_INTERNAL_R16UI,
        LITE3D_TEXTURE_INTERNAL_R32UI, LITE3D_TEXTURE_INTERNAL_RG8UI, LITE3D_TEXTURE_INTERNAL_RG16UI,
        LITE3D_TEXTURE_INTERNAL_RG32UI, LITE3D_TEXTURE_INTERNAL_RGB8UI, LITE3D_TEXTURE_INTERNAL_RGB16UI,
        LITE3D_TEXTURE_INTERNAL_RGB32UI, LITE3D_TEXTURE_INTERNAL_RGBA8UI, LITE3D_TEXTURE_INTERNAL_RGBA16UI,
        LITE3D_TEXTURE_INTERNAL_RGBA32UI, LITE3D_TEXTURE_INTERNAL_RGB10_A2UI,
        LITE3D_TEXTURE_INTERNAL_R11F_G11F_B10F, LITE3D_TEXTURE_INTERNAL_RGB9_E5 })
    {
        EXPECT_EQ(lite3d_texture_unit_format_flags(format), 0u);
    }
}

namespace
{
    class TestMaterial : public PBRMaterial
    {
    public:
        using PBRMaterial::PBRMaterial;
        const PBRMaterialRaw &data() const { return mMaterialEntity; }
    };

    class TextureHandleFlags : public ::testing::Test
    {
    protected:
        Main main;
    };

}

TEST_F(TextureHandleFlags, DefaultAndBufferFlags)
{
    TextureImage texture("test", "", main);
    EXPECT_EQ(texture.getPtr()->flags, LITE3D_TEXTURE_FLAG_NORMALIZED);
    EXPECT_FALSE(texture.isTextureBuffer());
    texture.getPtr()->flags |= LITE3D_TEXTURE_FLAG_BUFFER;
    EXPECT_TRUE(texture.isTextureBuffer());
}

TEST_F(TextureHandleFlags, MapsAllFlagsAndReplacesPreviousMetadata)
{
    static_assert(sizeof(PBRMaterial::TextureHandleRaw) == 16);
    TestMaterial material("material", "", main);
    TextureImage texture("test", "", main);
    texture.getPtr()->flags = LITE3D_TEXTURE_FLAG_USE_HANDLE | LITE3D_TEXTURE_FLAG_BUFFER |
        LITE3D_TEXTURE_FLAG_COMPRESSED | LITE3D_TEXTURE_FLAG_NORMALIZED | LITE3D_TEXTURE_FLAG_SIGNED;
    texture.getPtr()->handle = 123;
    material.setTexture(&texture, TextureFlags::NORMAL_RG, 0, false);
    const auto &entry = material.data().Textures[0];
    EXPECT_EQ(entry.textureHandle, 123u);
    EXPECT_EQ(entry.flags, TextureFlags::LOADED | TextureFlags::NORMAL_RG | TextureFlags::USE_HANDLE |
        TextureFlags::BUFFER | TextureFlags::COMPRESSED | TextureFlags::NORMALIZED | TextureFlags::SIGNED);

    // Keep an already extracted handle so this test does not require a GL context.
    texture.getPtr()->flags = LITE3D_TEXTURE_FLAG_USE_HANDLE;
    material.setTexture(&texture, TextureFlags::ALBEDO, 0, false);
    EXPECT_EQ(entry.flags, TextureFlags::LOADED | TextureFlags::ALBEDO | TextureFlags::USE_HANDLE);
}

TEST_F(TextureHandleFlags, EnvironmentAndProbeDepthHaveIndependentMetadata)
{
    TestMaterial material("material", "", main);
    TextureImage texture("environment", "", main), depth("depth", "", main);
    texture.getPtr()->flags = LITE3D_TEXTURE_FLAG_USE_HANDLE | LITE3D_TEXTURE_FLAG_SIGNED;
    texture.getPtr()->handle = 10;
    depth.getPtr()->flags = LITE3D_TEXTURE_FLAG_USE_HANDLE | LITE3D_TEXTURE_FLAG_NORMALIZED;
    depth.getPtr()->handle = 20;

    material.setEnvironmentTexture(&texture, false);
    EXPECT_EQ(material.data().Environment.flags, TextureFlags::LOADED | TextureFlags::ENVIRONMENT |
        TextureFlags::USE_HANDLE | TextureFlags::SIGNED);
    material.setEnvironmentProbeTexture(&texture, &depth, false);
    EXPECT_EQ(material.data().EnvironmentProbe.flags, TextureFlags::LOADED | TextureFlags::ENVIRONMENT_PROBE |
        TextureFlags::USE_HANDLE | TextureFlags::SIGNED);
    EXPECT_EQ(material.data().EnvironmentProbeDepth.flags, TextureFlags::LOADED | TextureFlags::ENVIRONMENT_PROBE |
        TextureFlags::USE_HANDLE | TextureFlags::NORMALIZED);
    EXPECT_EQ(material.data().EnvironmentProbeDepth.textureHandle, 20u);
}
