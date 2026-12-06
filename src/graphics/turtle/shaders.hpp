#pragma once

// Full-screen ray pass adapted from RayTracingPosters.
constexpr const char* turtleVertex = R"glsl(#version 330 core
void main()
{
    const vec2 corners[3] = vec2[3](vec2(-1, -1), vec2(3, -1), vec2(-1, 3));
    gl_Position = vec4(corners[gl_VertexID], 0, 1);
}
)glsl";

constexpr const char* turtleFragment = R"glsl(#version 330 core
uniform samplerBuffer segments;
uniform int segmentCount;
uniform vec2 resolution;
uniform vec3 eye;
uniform float ground;
out vec4 pixel;

const float far = 1e6;

float sphere(vec3 origin, vec3 ray, vec3 center, float radius)
{
    vec3 offset = origin - center;
    float b = dot(offset, ray);
    float h = b*b - dot(offset, offset) + radius*radius;
    if (h < 0.0) return far;
    float t = -b - sqrt(h);
    return t > 0.0 ? t : far;
}

float capsule(vec3 origin, vec3 ray, vec3 a, vec3 b, float radius)
{
    vec3 axis = b - a;
    vec3 offset = origin - a;
    float length2 = dot(axis, axis);
    float along = dot(ray, axis);
    float start = dot(offset, axis);
    float qa = length2 - along*along;
    float qb = length2*dot(ray, offset) - along*start;
    float qc = length2*(dot(offset, offset) - radius*radius) - start*start;
    float h = qb*qb - qa*qc;
    float distance = min(sphere(origin, ray, a, radius), sphere(origin, ray, b, radius));
    if (qa > 1e-7*length2 && h >= 0.0)
    {
        float t = (-qb - sqrt(h)) / qa;
        float y = start + t*along;
        if (t > 0.0 && y > 0.0 && y < length2) distance = min(distance, t);
    }
    return distance;
}

float trace(vec3 origin, vec3 ray, float limit, out int hit)
{
    hit = -1;
    for (int i = 0; i < segmentCount; ++i)
    {
        vec4 a = texelFetch(segments, 2*i);
        vec3 b = texelFetch(segments, 2*i + 1).xyz;
        float t = capsule(origin, ray, a.xyz, b, a.w);
        if (t < limit)
        {
            limit = t;
            hit = i;
        }
    }
    return limit;
}

void main()
{
    vec2 uv = (2.0*gl_FragCoord.xy - resolution)/resolution.y;
    vec3 forward = normalize(-eye);
    vec3 right = normalize(cross(forward, vec3(0, 1, 0)));
    vec3 up = cross(right, forward);
    vec3 ray = normalize(forward + 0.39*(uv.x*right + uv.y*up));
    vec3 light = normalize(vec3(-0.5, 0.9, 0.66));
    vec3 sky = mix(vec3(0.008, 0.021, 0.027), vec3(0.029, 0.064, 0.071), 0.5 + 0.5*uv.y);

    float floorT = (ground - eye.y)/min(ray.y, -0.00001);
    if (floorT <= 0.0 || ray.y >= 0.0) floorT = far;
    int hit;
    float t = trace(eye, ray, floorT, hit);
    vec3 color = sky;
    if (hit >= 0)
    {
        vec4 a = texelFetch(segments, 2*hit);
        vec3 axis = texelFetch(segments, 2*hit + 1).xyz - a.xyz;
        vec3 point = eye + t*ray;
        float along = clamp(dot(point - a.xyz, axis)/max(dot(axis, axis), 1e-18), 0.0, 1.0);
        vec3 normal = normalize(point - a.xyz - along*axis);
        float canopy = smoothstep(0.02, 1.15, point.y - ground);
        vec3 surface = mix(vec3(0.32, 0.126, 0.049), vec3(0.29, 0.56, 0.26), canopy);
        float diffuse = max(dot(normal, light), 0.0);
        float rim = pow(1.0 - max(dot(normal, -ray), 0.0), 3.0);
        color = surface*(0.37 + 0.78*diffuse) + vec3(0.10, 0.21, 0.19)*rim;
    }
    else if (floorT < 12.0)
    {
        vec3 point = eye + floorT*ray;
        int shadow;
        trace(point + vec3(0, 0.0001, 0), light, 4.0, shadow);
        float pool = exp(-1.0*dot(point.xz, point.xz));
        vec3 floorColor = vec3(0.024, 0.048, 0.044) + pool*vec3(0.022, 0.037, 0.032);
        if (shadow >= 0) floorColor *= 0.66;
        color = mix(floorColor, sky, smoothstep(2.4, 10.0, floorT));
    }
    color *= 1.0 - 0.14*clamp(dot(uv, uv), 0.0, 2.1);
    pixel = vec4(pow(max(color, 0.0), vec3(1.0/2.2)), 1);
}
)glsl";
