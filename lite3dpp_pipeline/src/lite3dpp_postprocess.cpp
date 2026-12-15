/******************************************************************************
 *	This file is part of lite3d (Light-weight 3d engine).
 *	Copyright (C) 2026 Sirius (Korolev Nikita)
 *
 *	Lite3D is free software: you can redistribute it and/or modify
 *	it under the terms of the GNU General Public License as published by
 *	the Free Software Foundation, either version 3 of the License, or
 *	(at your option) any later version.
 *
 *	Lite3D is distributed in the hope that it will be useful,
 *	but WITHOUT ANY WARRANTY; without even the implied warranty of
 *	MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 *	GNU General Public License for more details.
 *
 *	You should have received a copy of the GNU General Public License
 *	along with Lite3D.  If not, see <http://www.gnu.org/licenses/>.
 *******************************************************************************/
#include <SDL_assert.h>

#include <lite3dpp_pipeline/lite3dpp_postprocess.h>
#include <lite3dpp_pipeline/lite3dpp_pipeline_base.h>

namespace lite3dpp {
namespace lite3dpp_pipeline {

    PostProcessPass::PostProcessPass(Main &main, PipelineBase &pipeline, BloomPass *bloomPass) : 
        mMain(main),
        mPipeline(pipeline),
        mBloomPass(bloomPass)
    {
    }

    PostProcessPass::~PostProcessPass()
    {
        if (mFXAAStage)
        {
            mFXAAStage->removeObserver(this);
        }

    }

    void PostProcessPass::initialize(TextureImage &combinedImage)
    {
        auto postProcessConfig = mPipeline.getConfig().getObject(L"PostProcess");
        if (postProcessConfig.has(L"DynamicExposure"))
        {
            mDynamicExposureEnabled = true;
            auto dynamicExposureConfig = postProcessConfig.getObject(L"DynamicExposure");
            mExposureMax = dynamicExposureConfig.getDouble(L"ExposureMax", 1.0f);
            mExposureMin = dynamicExposureConfig.getDouble(L"ExposureMin", 1.0f);
            mExposureBase = dynamicExposureConfig.getDouble(L"ExposureBase", 1.0f);
        }

        updateSaturation(postProcessConfig.getDouble(L"Saturation", 1.0f));
        updateContrast(postProcessConfig.getDouble(L"Contrast", 1.0f));
        updateExposure(postProcessConfig.getDouble(L"Exposure", 1.0f));
        updateBrightness(postProcessConfig.getDouble(L"Brightness", 0.0f));

        if (postProcessConfig.getBool(L"LensFlare", false))
        {
            ShaderProgram::addGlobalDefinition("LITE3D_LENSFLARE_ENABLE", "1");
        }

        if (postProcessConfig.getBool(L"ChromaticAberration", false))
        {
            ShaderProgram::addGlobalDefinition("LITE3D_CHROMATIC_ABERRATION_ENABLE", "1");
        }

        ConfigurationWriter postProcessOutputParams;
        postProcessOutputParams.set(L"TextureType", "2D")
            .set(L"Filtering", "Linear")
            .set(L"Width", combinedImage.getWidth())
            .set(L"Height", combinedImage.getHeight())
            .set(L"Wrapping", "ClampToEdge")
            .set(L"Compression", false)
            .set(L"TextureFormat", "RGBA")
            .set(L"InternalFormat", "RGBA16F");

        mPostProcessOutput = mMain.getResourceManager().queryResourceFromJson<TextureImage>(
            mPipeline.getName() + "_PostProcessOutput.texture", postProcessOutputParams.write());

        auto shaderPackage = mPipeline.getConfig().getString(L"ShaderPackage");
        stl<ConfigurationWriter>::vector postProcessVariables;
        postProcessVariables.push_back(ConfigurationWriter()
            .set(L"Name", "Combined")
            .set(L"TextureName", combinedImage.getName())
            .set(L"Type", "sampler"));
        postProcessVariables.push_back(ConfigurationWriter()
            .set(L"Name", "Exposure")
            .set(L"Value", postProcessConfig.getDouble(L"Exposure", mExposure))
            .set(L"Type", "float"));
        postProcessVariables.push_back(ConfigurationWriter()
            .set(L"Name", "Contrast")
            .set(L"Value", postProcessConfig.getDouble(L"Contrast", mContrast))
            .set(L"Type", "float"));
        postProcessVariables.push_back(ConfigurationWriter()
            .set(L"Name", "Saturation")
            .set(L"Value", postProcessConfig.getDouble(L"Saturation", mSaturation))
            .set(L"Type", "float"));
        postProcessVariables.push_back(ConfigurationWriter()
            .set(L"Name", "Brightness")
            .set(L"Value", postProcessConfig.getDouble(L"Brightness", mBrightness))
            .set(L"Type", "float"));
        postProcessVariables.push_back(ConfigurationWriter()
            .set(L"Type", "imageStore")
            .set(L"Name", "PostProcessOutput")
            .set(L"Direction", "output")
            .set(L"TextureName", mPostProcessOutput->getName()));

        if (mBloomPass)
        {
            postProcessVariables.emplace_back(ConfigurationWriter()
                .set(L"Name", "Bloom")
                .set(L"Type", "sampler")
                .set(L"TextureName", mBloomPass->getLastTexture().getName()));
        }

        mExposureState = mMain.getResourceManager().queryResourceFromJson<SSBO>(
            mPipeline.getName() + "_ExposureState", "{\"Dynamic\": true}", &mPipeline);
        const float initialState[4] = {mExposure, 0.0f, 0.0f, 0.0f};
        mExposureState->replaceData(initialState, sizeof(initialState));

        if (mBloomPass && mDynamicExposureEnabled)
            initializeAutoExposure();

        postProcessVariables.emplace_back(ConfigurationWriter()
            .set(L"Name", "UseAutoExposure")
            .set(L"Value", mAutoExposureShader ? 1 : 0)
            .set(L"Type", "int"));
        postProcessVariables.emplace_back(ConfigurationWriter()
            .set(L"Name", "ExposureState")
            .set(L"SSBOName", mExposureState->getName())
            .set(L"Type", "SSBO"));

        ConfigurationWriter shaderParams;
        shaderParams.set(L"Program", ConfigurationWriter()
                .set(L"Name", "postprocess.program")
                .set(L"Path", shaderPackage + ":shaders/json/postprocess.json"))
            .set(L"Uniforms", postProcessVariables);

        auto postProcessThreads = ShaderProgram::getOptimalWorkGroupSize(combinedImage.getWidth(), 
            combinedImage.getHeight());
        computeLocalThreadsX = postProcessThreads[0];
        computeLocalThreadsY = postProcessThreads[1];

        ShaderProgram::addGlobalDefinition("LITE3D_POSTPROCESS_THREADS_X", std::to_string(computeLocalThreadsX));
        ShaderProgram::addGlobalDefinition("LITE3D_POSTPROCESS_THREADS_Y", std::to_string(computeLocalThreadsY));

        mPostProcessShader = mMain.getResourceManager().queryResourceFromJson<ComputeShader>(
            mPipeline.getName() + "_PostProcess.comp", shaderParams.write(), &mPipeline);

        initializeFXAA();
    }

    void PostProcessPass::initializeFXAA()
    {
        BigTriSceneGenerator stageGenerator;
        stageGenerator.addRenderTarget(WindowRenderTarget::Name, ConfigurationWriter()
            .set(L"Priority", static_cast<int>(RenderPassStagePriority::PostProcessStage))
            .set(L"TexturePass", static_cast<int>(TexturePassTypes::RenderPass))
            .set(L"DepthTest", false)
            .set(L"ColorOutput", true)
            .set(L"DepthOutput", false));
            
        mFXAAStage = mMain.getResourceManager().queryResourceFromJson<Scene>(
            mPipeline.getName() + "_PostProcessStage", stageGenerator.generate().write(), &mPipeline);

        ConfigurationWriter fxaaShaderConfig;
        auto shaderPackage = mPipeline.getConfig().getString(L"ShaderPackage");

        fxaaShaderConfig.set(L"Passes", stl<ConfigurationWriter>::vector {
            ConfigurationWriter().set(L"Pass", static_cast<int>(TexturePassTypes::RenderPass))
                .set(L"Program", ConfigurationWriter()
                    .set(L"Name", "FXAA.program")
                    .set(L"Path", shaderPackage + ":shaders/json/fxaa.json"))
                .set(L"Uniforms", stl<ConfigurationWriter>::vector {
                    ConfigurationWriter()
                        .set(L"Name", "screenMatrix"),
                    ConfigurationWriter()
                        .set(L"Name", "InputImage")
                        .set(L"TextureName", mPostProcessOutput->getName())
                        .set(L"Type", "sampler")
                })
        });

        // Создаем шейдер FXAA
        mFXAAStageMaterial = mMain.getResourceManager().queryResourceFromJson<Material>(
            mPipeline.getName() + "_FXAA.material", fxaaShaderConfig.write(), &mPipeline);

        // Добавляем шейдер постпроцессинга финального изображения 
        mFXAAStage->addObject("BigTri", 
            BigTriObjectGenerator(mFXAAStageMaterial->getName()).generate());

        mFXAAStage->addObserver(this);
    }

    void PostProcessPass::updateExposure(float exp)
    {
        mExposure = exp;
    }

    void PostProcessPass::updateContrast(float contrast)
    {
        mContrast = contrast;
    }

    void PostProcessPass::updateSaturation(float saturation)
    {
        mSaturation = saturation;
    }

    void PostProcessPass::updateBrightness(float brightness)
    {
        mBrightness = brightness;
    }

    void PostProcessPass::initializeAutoExposure()
    {
        SDL_assert(mExposureState);

        ConfigurationWriter shaderParams;
        shaderParams.set(L"Program", ConfigurationWriter()
            .set(L"Name", "auto_exposure.program")
            .set(L"Path", "samples:shaders/json/auto_exposure.json"))
            .set(L"Uniforms", stl<ConfigurationWriter>::vector {
                ConfigurationWriter().set(L"Name", "MeterSource").set(L"Type", "sampler")
                    .set(L"TextureName", mBloomPass->getMiddleTexture().getName()),
                ConfigurationWriter().set(L"Name", "ExposureState").set(L"Type", "SSBO")
                    .set(L"SSBOName", mExposureState->getName()),
                ConfigurationWriter().set(L"Name", "ExposureMin").set(L"Type", "float")
                    .set(L"Value", mExposureMin),
                ConfigurationWriter().set(L"Name", "ExposureMax").set(L"Type", "float")
                    .set(L"Value", mExposureMax),
                ConfigurationWriter().set(L"Name", "ExposureBase").set(L"Type", "float")
                    .set(L"Value", mExposureBase),
                ConfigurationWriter().set(L"Name", "DeltaTime").set(L"Type", "float")
                    .set(L"Value", 0.0f)
            });

        mAutoExposureShader = mMain.getResourceManager().queryResourceFromJson<ComputeShader>(
            mPipeline.getName() + "_AutoExposure.comp", shaderParams.write(), &mPipeline);
    }

    bool PostProcessPass::beginSceneRender(Scene *scene, Camera *camera, const lite3d_scene_render_params *params)
    {
        // Update output resolution, may be dynamicaly changed 
        Material::setFloatv3GlobalParameter("OutputResolution", kmVec3 { 
            static_cast<float>(mMain.window()->width()), 
            static_cast<float>(mMain.window()->height()), 0.0f });

        SDL_assert(mPostProcessShader);

        if (mAutoExposureShader)
        {
            const auto now = std::chrono::steady_clock::now();
            const float dt = mLastExposureUpdate == std::chrono::steady_clock::time_point{} ?
                0.0f : std::chrono::duration<float>(now - mLastExposureUpdate).count();
            mLastExposureUpdate = now;
            mAutoExposureShader->getShaderParameters().setFloatParameter("DeltaTime", dt);
            // The read/write SSBO binding adds a shader-storage barrier after dispatch.
            mAutoExposureShader->dispatch(1, 1, 1);
        }

        mPostProcessShader->getShaderParameters().setFloatParameter("Exposure", mExposure);
        mPostProcessShader->getShaderParameters().setFloatParameter("Contrast", mContrast);
        mPostProcessShader->getShaderParameters().setFloatParameter("Saturation", mSaturation);
        mPostProcessShader->getShaderParameters().setFloatParameter("Brightness", mBrightness);

        const uint32_t groupsXCount = (mPostProcessOutput->getWidth() + computeLocalThreadsX - 1) / computeLocalThreadsX;
        const uint32_t groupsYCount = (mPostProcessOutput->getHeight() + computeLocalThreadsY - 1) / computeLocalThreadsY;
        mPostProcessShader->dispatch(groupsXCount, groupsYCount, 1);

        return true;
    }
}}
