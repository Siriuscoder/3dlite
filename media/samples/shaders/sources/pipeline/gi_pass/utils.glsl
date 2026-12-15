vec4 cubeFaceProjection(vec3 dir, int face)
{
    vec4 clip;

    switch (face)
    {
        case 0: // +X
            clip = vec4(-dir.z, -dir.y, 0.0,  dir.x);
            break;

        case 1: // -X
            clip = vec4( dir.z, -dir.y, 0.0, -dir.x);
            break;

        case 2: // +Y
            clip = vec4( dir.x,  dir.z, 0.0,  dir.y);
            break;

        case 3: // -Y
            clip = vec4( dir.x, -dir.z, 0.0, -dir.y);
            break;

        case 4: // +Z
            clip = vec4( dir.x, -dir.y, 0.0,  dir.z);
            break;

        default: // -Z
            clip = vec4(-dir.x, -dir.y, 0.0, -dir.z);
            break;
    }

    return clip;
}
