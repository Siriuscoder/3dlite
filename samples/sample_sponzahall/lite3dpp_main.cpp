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
#include <sample_common/lite3dpp_common.h>
#include <lite3dpp/lite3dpp_material_pbr.h>
#include <lite3dpp_pipeline/lite3dpp_pipeline.h>

namespace lite3dpp {
namespace samples {

static const char *helpString = 
    "Press '+' to increse brightness\n"
    "Press '-' to decrese brightness\n"
    "Press 'l' to enable/disable flashlight\n"
    "Press 'u' to enable/disable SSAO\n"
    "Press 'i' to enable/disable SSGI\n"
    "Press 'p' to enable/disable probe GI\n"
    "Press 'r' to enable/disable night mode\n"
    "Press 'e' to enable/disable sun rotation\n"
    "Press 't' to enable/disable lamps\n"
    "Press 'n' to reload all scene\n";

class SampleSponza : public Sample
{
public:

    SampleSponza() : 
        Sample(helpString)
    {
        setCameraVelocityMax(0.15);
        setCameraAcceleration(0.02);
        setCameraResistance(0.01);
    }

    void preallocateMeshPartition()
    {
        ConfigurationWriter cfg;
        cfg.set(L"PreallocVertexSize", 180 * 1024 * 1024);
        cfg.set(L"PreallocIndexSize", 75 * 1024 * 1024);

        // Для ускорения загруки выделим место под геометрию заранее
        getMain().getResourceManager().queryResourceFromJson<lite3dpp::MeshPartition>("sponza.mesh_partition", 
            cfg.write());

        cfg.set(L"PreallocVertexSize", 2 * 1024 * 1024);
        cfg.set(L"PreallocIndexSize", 0);
        // Для ускорения загруки выделим место под геометрию заранее
        getMain().getResourceManager().queryResourceFromJson<lite3dpp::MeshPartition>("sponza.mesh_partition_bouding_box", 
            cfg.write());
    }

    void createScene() override
    {
        preallocateMeshPartition();

        mPipeline = getMain().getResourceManager().queryResource<lite3dpp_pipeline::PipelineDeffered>("SponzaDeffered", 
            "sponza:pipelines/sponza.json");
        mSponzaScene = &mPipeline->getMainScene();
        
        setMainCamera(&mPipeline->getMainCamera());
        setupShadowCasters();
        addFlashlight();
        initGIProbes();

        lightBulb = getMain().getResourceManager().queryResource<PBRMaterial>("light_bulb.material");

        getMain().getResourceManager().warmUpMeshPartitions();
        //getMain().getResourceManager().dropFileCache();
    }

    void initGIProbes()
    {
        auto scene = &mPipeline->getMainScene();
        auto sponzaStatic = scene->getObject("Sponza");

        for (const auto &node : sponzaStatic->getNodes())
        {
            if (node.first.starts_with("EnvProbe"))
            {
                mPipeline->getGIProbeManager()->addProbe(node.second->getPosition());
            }
        }
    }

    void setupShadowCasters()
    {
        mSUN = mSponzaScene->getObject("Sponza")->getLightNode("SUN");
        mSUNNode = mSponzaScene->getObject("Sponza")->getNode("SUN_actor");
        
        for (const auto &node : mSponzaScene->getObject("Sponza")->getNodes())
        {
            if (node.first.starts_with("Knight"))
            {
                mPipeline->getShadowManager()->registerHintNode(node.second.get());
            }
        }

        mPipeline->getShadowManager()->registerEmitter(mSUN);
        //for (auto lightNode : mSponzaScene->getLights())
        //{
        //    mPipeline->getShadowManager()->registerEmitter(lightNode);
        //}
    }

    void fixedUpdateTimerTick(int32_t firedPerRound, uint64_t deltaMcs, float deltaRetard) override
    {
        if (mDayNightMode && mSunRotation)
        {
            // Крутим источник света
            mSUNNode->rotateZ(0.0005f * deltaRetard);
            //mPipeline->getGIProbeManager()->rebuild();
        }

        //auto sponzaStatic = mPipeline->getMainScene().getObject("Sponza");
        //for (const auto &node : sponzaStatic->getNodes())
        //{
        //    if (node.first.starts_with("Knight"))
        //    {
        //        node.second->rotateY(0.02 * deltaRetard);
        //    }
        //}
    }

    void addFlashlight()
    {
        auto flashLightObject = mSponzaScene->addObject("FlashLight", "samples:objects/flashlight.json", nullptr);
        mFlashLight = flashLightObject->getLightNode("FlashLight.node");
        mFlashLight->getLight()->setAttenuationConstant(1.0f);
        mFlashLight->getLight()->setAttenuationLinear(0.0f);
        mFlashLight->getLight()->setAttenuationQuadratic(1.0f);
        mFlashLight->getLight()->setRadiance(20.0f);
        mFlashLight->getLight()->enabled(false);
    }

    void frameBegin() override
    {
        if (mFlashLight && mFlashLight->getLight()->enabled())
        {
            mFlashLight->setPosition(getMainCamera().getWorldPosition());
            mFlashLight->setRotation(getMainCamera().getWorldRotation());
        }
    }

    void processEvent(SDL_Event *e) override
    {
        Sample::processEvent(e);
        if (e->type == SDL_KEYDOWN)
        {
            if (e->key.keysym.sym == SDLK_l && mFlashLight)
            {
                static bool flashLightEnabled = false;
                flashLightEnabled = !flashLightEnabled;
                mFlashLight->getLight()->enabled(flashLightEnabled);
            }
            else if (e->key.keysym.sym == SDLK_u)
            {
                static bool ssaoEnabled = true;
                ssaoEnabled = !ssaoEnabled;
                mPipeline->enableSSAO(ssaoEnabled);
            }
            else if (e->key.keysym.sym == SDLK_i)
            {
                static bool ssgiEnabled = true;
                ssgiEnabled = !ssgiEnabled;
                mPipeline->enableSSGI(ssgiEnabled);
            }
            else if (e->key.keysym.sym == SDLK_p)
            {
                static bool probeGIEnabled = true;
                probeGIEnabled = !probeGIEnabled;
                mPipeline->enableProbeGI(probeGIEnabled);
            }
            else if (e->key.keysym.sym == SDLK_r)
            {
                mDayNightMode = !mDayNightMode;
                mSUN->getLight()->enabled(mDayNightMode);
                mPipeline->setSkyBoxEmission(mDayNightMode ? 4.2f : 0.008f);
                mPipeline->getGIProbeManager()->rebuild();
            }
            else if (e->key.keysym.sym == SDLK_e)
            {
                mSunRotation = !mSunRotation;
                if (!mSunRotation)
                {
                    mPipeline->getGIProbeManager()->rebuild();
                }
            }
            else if (e->key.keysym.sym == SDLK_t)
            {
                mLampsOn = !mLampsOn;
                for (const auto light : mPipeline->getMainScene().getLights())
                {
                    if (light != mSUN && light != mFlashLight)
                    {
                        light->getLight()->enabled(mLampsOn);
                    }
                }

                lightBulb->setEmissionStrength(20.0 * mLampsOn);
                mPipeline->getGIProbeManager()->rebuild();
            }
            else if (e->key.keysym.sym == SDLK_KP_PLUS)
            {
                mBrightness += 0.001;
                if (mBrightness > 0.08)
                    mBrightness = 0.08;
                mPipeline->setBrightness(mBrightness);
            }
            else if (e->key.keysym.sym == SDLK_KP_MINUS)
            {
                mBrightness -= 0.001;
                if (mBrightness < -0.08)
                    mBrightness = -0.08;
                mPipeline->setBrightness(mBrightness);
            }
            else if (e->key.keysym.sym == SDLK_n)
            {
                mPipeline->clearScene();
                mPipeline->loadScene("sponza:scenes/sponza.json");
                setupShadowCasters();
                addFlashlight();
            }
        }
    }


private:

    Scene* mSponzaScene = nullptr;
    lite3dpp_pipeline::PipelineDeffered* mPipeline = nullptr;
    LightSceneNode* mFlashLight = nullptr;
    LightSceneNode* mSUN = nullptr;
    PBRMaterial *lightBulb = nullptr;
    SceneNode* mSUNNode = nullptr;
    bool mDayNightMode = true;
    bool mSunRotation = false;
    bool mLampsOn = true;
    float mBrightness = 0.0f;
};

}}

int main(int agrc, char *args[])
{
    lite3dpp::samples::SampleSponza sample;
    return sample.start("sponza/config/config.json");
}
