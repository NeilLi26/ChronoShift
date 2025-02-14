#version 330 core
layout (location = 0) in vec3 in_vertex;
layout (location = 1) in vec4 a_position_size;
layout (location = 2) in vec4 aColor;

out vec4 f_color;

// Application data
uniform mat3 projection;
uniform mat3 transform;

void main()
{
    // getting per particle position
    vec3 particleCenter = a_position_size.xyz;
    mat3 Translate;
    Translate[0] = vec3(1.0, 0.0, 0.0);
    Translate[1] = vec3(0.0, 1.0, 0.0);
    Translate[2] = vec3(particleCenter.x, particleCenter.y, 1.0);

    // setting particle size
    float particleSize = a_position_size.w;
    mat3 Scale;
    Scale[0] = vec3(particleSize, 0.0, 0.0);
    Scale[1] = vec3(0.0, particleSize, 0.0);
    Scale[2] = vec3(0.0, 0.0, 1.0);

    // calculate net transform
    mat3 PerParticleTransform = transform * Translate;
    PerParticleTransform = PerParticleTransform * Scale;

    vec3 pos = PerParticleTransform * vec3(in_vertex.xy, 1.0);
    pos = projection * vec3(pos.xy, 1.0);
    gl_Position = vec4(pos.xy, in_vertex.z, 1.0);

    // Pass color to fragment shader
//    f_color = aColor;
    f_color = aColor;
}