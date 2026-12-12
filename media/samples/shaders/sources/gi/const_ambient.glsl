SufraceLighting EvaluateIBL(in Surface surface, in AngularInfo angular)
{
    vec3 F = fresnelSchlickRoughness(angular.NdotV, surface);

    SufraceLighting result;
    result.diffuseEnergy = diffuseFactor(F, surface.material.metallic);
    result.diffuse = LITE3D_BASE_AMBIENT_LIGHT * result.diffuseEnergy;
    result.specular = vec3(0.0);
    
    return result;
}
