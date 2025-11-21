#version 410 core

in vec3 FragPos;
in vec3 Normal;

out vec4 FragColor;

// simple directional light
uniform vec3 lightDir;
uniform vec3 lightColor;

// object base color
uniform vec3 albedo;

void main()
{
    vec3 N = normalize(Normal);
    vec3 L = normalize(-lightDir);

    float diff = max(dot(N, L), 0.0);
    vec3 diffuse = diff * lightColor * albedo;

    // small ambient term
    vec3 ambient = 0.1 * albedo;

    FragColor = vec4(ambient + diffuse, 1.0);
}
