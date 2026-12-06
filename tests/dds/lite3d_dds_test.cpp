#include <gtest/gtest.h>
#include <lite3d/lite3d_glext.h>
#include <lite3d/lite3d_misc.h>
#include <lite3d/lite3d_texture_unit.h>
extern "C"
{
#include <lite3d/lite3d_texture_dds.h>
}
#include <vector>
#include <cstring>

namespace
{
    struct Upload
    {
        int level;
        int layer;
        size_t size;
        const void *data;
    };

    std::vector<Upload> uploads;
    int allocations;
    int purges;
    int allocatedMipmaps;
    bool uploadSuccess;

    uint32_t fourCC(const char *text)
    {
        return uint32_t(text[0]) | (uint32_t(text[1]) << 8) | (uint32_t(text[2]) << 16) | (uint32_t(text[3]) << 24);
    }

    void put(std::vector<uint8_t> &data, size_t offset, uint32_t value)
    {
        std::memcpy(data.data() + offset, &value, sizeof(value));
    }

    std::vector<uint8_t> makeDDS(const char *code, size_t payload, uint32_t dxgi = 0)
    {
        std::vector<uint8_t> data((dxgi ? 148 : 128) + payload, 0);
        put(data, 0, fourCC("DDS "));
        put(data, 4, 124);
        put(data, 8, 0x1007);
        put(data, 12, 4);
        put(data, 16, 4);
        put(data, 76, 32);
        put(data, 80, 4);
        put(data, 84, fourCC(code));
        put(data, 108, 0x1000);
        if (dxgi)
        {
            put(data, 128, dxgi);
            put(data, 132, 3); // DDS_DIMENSION_TEXTURE2D
            put(data, 140, 1);
        }
        return data;
    }

    class DDSLoaderTest : public ::testing::Test
    {
    protected:
        lite3d_texture_unit texture {};

        void SetUp() override
        {
            uploads.clear();
            allocations = purges = allocatedMipmaps = 0;
            uploadSuccess = true;
        }

        bool load(std::vector<uint8_t> &data, bool srgb = false, uint32_t target = LITE3D_TEXTURE_2D)
        {
            lite3d_file file {};
            std::strcpy(file.name, "test.dds");
            file.fileBuff = data.data();
            file.fileSize = data.size();
            return lite3d_texture_unit_dds_fast_load(&texture, &file, target, srgb,
                LITE3D_TEXTURE_FILTER_NEAREST, LITE3D_TEXTURE_CLAMP_TO_EDGE, 0) != 0;
        }
    };
}

// These stubs capture upload arguments while the production parser and mip/face traversal run unchanged.
int lite3d_texture_unit_allocate(lite3d_texture_unit *texture, uint32_t target, int8_t, uint8_t,
    uint16_t format, uint16_t internalFormat, int32_t width, int32_t height, int32_t depth, int32_t)
{
    ++allocations;
    texture->textureTarget = target;
    texture->imageWidth = width;
    texture->imageHeight = height;
    texture->imageDepth = depth;
    texture->dataFormat = format;
    texture->internalFormat = internalFormat;
    texture->generatedMipmaps = allocatedMipmaps;
    return LITE3D_TRUE;
}

int lite3d_texture_unit_set_compressed_pixels(lite3d_texture_unit *, int8_t level, int32_t layer, size_t size, const void *data)
{
    uploads.push_back({ level, layer, size, data });
    return uploadSuccess;
}

void lite3d_texture_unit_purge(lite3d_texture_unit *) { ++purges; }
int lite3d_texture_unit_generate_mipmaps(lite3d_texture_unit *) { return LITE3D_TRUE; }
int lite3d_misc_check_gl_error(const char *, int) { return LITE3D_FALSE; }
const char *lite3d_texture_unit_target_string(uint32_t) { return "test"; }
const char *lite3d_texture_unit_internal_format_string(const lite3d_texture_unit *) { return "test"; }
const char *lite3d_texture_unit_format_string(const lite3d_texture_unit *) { return "test"; }

TEST_F(DDSLoaderTest, LegacyFormats)
{
    struct Format { const char *code; uint16_t format; uint16_t internalFormat; size_t bytes; };
    const Format formats[] = {
        { "DXT1", LITE3D_TEXTURE_FORMAT_RGB, GL_COMPRESSED_RGB_S3TC_DXT1_EXT, 8 },
        { "DXT3", LITE3D_TEXTURE_FORMAT_RGBA, GL_COMPRESSED_RGBA_S3TC_DXT3_EXT, 16 },
        { "DXT5", LITE3D_TEXTURE_FORMAT_RGBA, GL_COMPRESSED_RGBA_S3TC_DXT5_EXT, 16 },
        { "RXGB", LITE3D_TEXTURE_FORMAT_RGB, GL_COMPRESSED_RGBA_S3TC_DXT5_EXT, 16 },
        { "ATI1", LITE3D_TEXTURE_FORMAT_RED, GL_COMPRESSED_RED_RGTC1_EXT, 8 },
        { "BC4U", LITE3D_TEXTURE_FORMAT_RED, GL_COMPRESSED_RED_RGTC1_EXT, 8 },
        { "BC4S", LITE3D_TEXTURE_FORMAT_RED, GL_COMPRESSED_SIGNED_RED_RGTC1_EXT, 8 },
        { "ATI2", LITE3D_TEXTURE_FORMAT_RG, GL_COMPRESSED_RED_GREEN_RGTC2_EXT, 16 },
        { "BC5U", LITE3D_TEXTURE_FORMAT_RG, GL_COMPRESSED_RED_GREEN_RGTC2_EXT, 16 },
        { "BC5S", LITE3D_TEXTURE_FORMAT_RG, GL_COMPRESSED_SIGNED_RED_GREEN_RGTC2_EXT, 16 },
        { "BC7 ", LITE3D_TEXTURE_FORMAT_RGBA, GL_COMPRESSED_RGBA_BPTC_UNORM_EXT, 16 },
        { "BC7U", LITE3D_TEXTURE_FORMAT_RGBA, GL_COMPRESSED_RGBA_BPTC_UNORM_EXT, 16 }
    };
    for (const auto &format : formats)
    {
        SCOPED_TRACE(format.code);
        texture = {};
        uploads.clear();
        auto data = makeDDS(format.code, format.bytes);
        ASSERT_TRUE(load(data));
        EXPECT_EQ(texture.dataFormat, format.format);
        EXPECT_EQ(texture.internalFormat, format.internalFormat);
        ASSERT_EQ(uploads.size(), 1u);
        EXPECT_EQ(uploads[0].size, format.bytes);
        EXPECT_EQ(uploads[0].data, data.data() + 128);
    }
}

TEST_F(DDSLoaderTest, DX10Formats)
{
    struct Format { uint32_t dxgi; uint16_t internalFormat; size_t bytes; };
    const Format formats[] = {
        { 71, GL_COMPRESSED_RGBA_S3TC_DXT1_EXT, 8 },
        { 72, GL_COMPRESSED_SRGB_ALPHA_S3TC_DXT1_EXT, 8 },
        { 74, GL_COMPRESSED_RGBA_S3TC_DXT3_EXT, 16 },
        { 75, GL_COMPRESSED_SRGB_ALPHA_S3TC_DXT3_EXT, 16 },
        { 77, GL_COMPRESSED_RGBA_S3TC_DXT5_EXT, 16 },
        { 78, GL_COMPRESSED_SRGB_ALPHA_S3TC_DXT5_EXT, 16 },
        { 80, GL_COMPRESSED_RED_RGTC1_EXT, 8 },
        { 81, GL_COMPRESSED_SIGNED_RED_RGTC1_EXT, 8 },
        { 83, GL_COMPRESSED_RED_GREEN_RGTC2_EXT, 16 },
        { 84, GL_COMPRESSED_SIGNED_RED_GREEN_RGTC2_EXT, 16 },
        { 98, GL_COMPRESSED_RGBA_BPTC_UNORM_EXT, 16 },
        { 99, GL_COMPRESSED_SRGB_ALPHA_BPTC_UNORM_EXT, 16 }
    };
    for (const auto &format : formats)
    {
        SCOPED_TRACE(format.dxgi);
        texture = {};
        uploads.clear();
        auto data = makeDDS("DX10", format.bytes, format.dxgi);
        ASSERT_TRUE(load(data));
        EXPECT_EQ(texture.internalFormat, format.internalFormat);
        ASSERT_EQ(uploads.size(), 1u);
        EXPECT_EQ(uploads[0].size, format.bytes);
        EXPECT_EQ(uploads[0].data, data.data() + 148);
    }
}

TEST_F(DDSLoaderTest, SRGBOverrideAndBC1Alpha)
{
    auto legacy = makeDDS("BC7 ", 16);
    ASSERT_TRUE(load(legacy, true));
    EXPECT_EQ(texture.internalFormat, GL_COMPRESSED_SRGB_ALPHA_BPTC_UNORM_EXT);
    texture = {};
    auto bc1 = makeDDS("DX10", 8, 71);
    put(bc1, 144, 3); // Opaque alpha mode
    ASSERT_TRUE(load(bc1));
    EXPECT_EQ(texture.internalFormat, GL_COMPRESSED_RGB_S3TC_DXT1_EXT);
    texture = {};
    ASSERT_TRUE(load(bc1, true));
    EXPECT_EQ(texture.internalFormat, GL_COMPRESSED_SRGB_S3TC_DXT1_EXT);
}

TEST_F(DDSLoaderTest, MipmapsAndOddDimensions)
{
    auto data = makeDDS("DX10", 64 + 16 + 16, 98);
    put(data, 8, 0x21007);
    put(data, 12, 5);
    put(data, 16, 7);
    put(data, 28, 3);
    allocatedMipmaps = 2;
    ASSERT_TRUE(load(data));
    ASSERT_EQ(uploads.size(), 3u);
    EXPECT_EQ(uploads[0].size, 64u);
    EXPECT_EQ(uploads[1].size, 16u);
    EXPECT_EQ(uploads[2].size, 16u);
    EXPECT_EQ(uploads[1].data, data.data() + 148 + 64);
    EXPECT_EQ(uploads[2].data, data.data() + 148 + 80);
    EXPECT_EQ(uploads[2].level, 2);
}

TEST_F(DDSLoaderTest, DX10CubemapWithoutLegacyCaps)
{
    auto data = makeDDS("DX10", 6 * 16, 98);
    put(data, 136, 4);
    ASSERT_TRUE(load(data, false, LITE3D_TEXTURE_CUBE));
    ASSERT_EQ(uploads.size(), 6u);
    for (size_t face = 0; face < 6; ++face)
    {
        EXPECT_EQ(uploads[face].layer, int(face));
        EXPECT_EQ(uploads[face].data, data.data() + 148 + face * 16);
    }
}

TEST_F(DDSLoaderTest, DX10Volume)
{
    auto data = makeDDS("DX10", 4 * 16, 98);
    put(data, 8, 0x801007);
    put(data, 24, 4);
    put(data, 132, 4);
    ASSERT_TRUE(load(data, false, LITE3D_TEXTURE_3D));
    EXPECT_EQ(texture.imageDepth, 4);
    ASSERT_EQ(uploads.size(), 1u);
    EXPECT_EQ(uploads[0].size, 64u);
}

TEST_F(DDSLoaderTest, RejectsTruncatedHeadersAndData)
{
    for (size_t size = 0; size < 148; ++size)
    {
        auto data = makeDDS("DX10", 16, 98);
        data.resize(size);
        EXPECT_FALSE(load(data));
    }
    EXPECT_EQ(allocations, 0);
    auto data = makeDDS("DX10", 15, 98);
    EXPECT_FALSE(load(data));
    EXPECT_TRUE(uploads.empty());
    EXPECT_EQ(purges, 1);
}

TEST_F(DDSLoaderTest, RejectsUnsupportedAndInvalidDX10Metadata)
{
    for (uint32_t dxgi : { 0u, 70u, 95u, 96u, 97u, 100u })
    {
        auto data = makeDDS("DX10", 16, 98);
        put(data, 128, dxgi);
        EXPECT_FALSE(load(data));
    }
    for (uint32_t arraySize : { 0u, 2u, 0xffffffffu })
    {
        auto data = makeDDS("DX10", 16, 98);
        put(data, 140, arraySize);
        EXPECT_FALSE(load(data));
    }
    auto data = makeDDS("DX10", 16, 98);
    put(data, 132, 0);
    EXPECT_FALSE(load(data));
    put(data, 132, 2); // 1D with height 4 is invalid
    EXPECT_FALSE(load(data));
    put(data, 132, 4); // 3D without depth is invalid
    EXPECT_FALSE(load(data));
    EXPECT_EQ(allocations, 0);
}

TEST_F(DDSLoaderTest, PropagatesUploadFailure)
{
    auto data = makeDDS("DX10", 16, 98);
    uploadSuccess = false;
    EXPECT_FALSE(load(data));
    EXPECT_EQ(purges, 1);
    EXPECT_EQ(texture.imageWidth, 0);
}

TEST_F(DDSLoaderTest, RejectsInvalidLegacyHeadersAndOversizedDimensions)
{
    for (const auto offset : { 0u, 4u, 12u, 16u, 76u, 80u, 84u, 108u })
    {
        auto data = makeDDS("BC7 ", 16);
        put(data, offset, 0);
        EXPECT_FALSE(load(data));
    }
    auto data = makeDDS("DX10", 16, 98);
    put(data, 16, 0xffffffffu);
    EXPECT_FALSE(load(data));
    put(data, 16, 0x7fffffffu);
    put(data, 12, 0x7fffffffu);
    put(data, 24, 0x7fffffffu);
    put(data, 8, 0x801007);
    put(data, 132, 4);
    EXPECT_FALSE(load(data));
    EXPECT_EQ(allocations, 0);
}
