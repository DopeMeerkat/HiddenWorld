#include "raytracer/fog.h"
#include "raytracer/raytracescene.h"

#include <cmath>
#include <random>
#include <glm/gtc/noise.hpp>

namespace {

bool fogIntersect(const FogParams &fog, const glm::vec3 &o, const glm::vec3 &d, float &t_in, float &t_out) {
    glm::vec3 oc = o - fog.center;
    float b = glm::dot(oc, d);
    float c = glm::dot(oc, oc) - fog.radius * fog.radius;
    float disc = b * b - c;
    if (disc < 0.f) return false;
    float s = std::sqrt(disc);
    t_out = -b + s;
    t_in = std::max(-b - s, 0.f);
    return t_out >= 0.f;
}

///////////////////// VR: HELPER FUNCTIONS ////////////////////////////////
// Heyney-Greenstein phase function
float calcPhase(float g, float cos_theta) {
    return (1.f - g * g) / (4.f * 3.14159265358979f * std::pow(1.f + g * g - 2.f * g * cos_theta, 1.5f));
}

float calcDensity(const FogParams &fog, const glm::vec3 &pos) {
    return fog.density * (1.f + glm::perlin(pos * fog.densityFreq)) / 2.f;
}

float rand01() {
    thread_local std::mt19937 rng(1230);
    thread_local std::uniform_real_distribution<float> dist(0.f, 1.f);
    return dist(rng);
}

}

/**
 * @brief Ray march inside the fog container to calculate light scattering. At its core, the function transforms how much
 * the color from regular raytracing passes through the fog and ray scattering.
 * @param The original camera ray, intersected t-value and color output passed in regular RayTracing
 * @return Returns the final color in vec4 form.
 */
glm::vec3 marchFog(const RayTraceScene &scene, const FogParams &fog, bool shadows,
                   const Ray &ray, float tEnd, const glm::vec3 &bg) {
    float len = glm::length(ray.direction);
    glm::vec3 dir = ray.direction / len;
    tEnd *= len;

    // 1. Check intersection between camera and sphere
    float t_in, t_out;

    // 2.If interaction, calculate the points, t_in, t_out, on the surface of the sphere where ray enters and leave.
    //   If no intersection, return as is in intersect
    if (!fogIntersect(fog, ray.origin, dir, t_in, t_out)) {return bg;}

    float tStop = std::min(t_out, tEnd);

    // condition checks for where the intersected object is relative to fog
    if (tStop <= t_in) {return bg;} // object is before fog, meaning the fog does not matter.

    // 3. forward march camera ray, per dP in the ray that's in the sphere.
    float sigma_t = fog.sigmaA + fog.sigmaS;
    float step_size = 0.1f;
    int steps = (int)std::ceil((tStop - t_in) / step_size);
    step_size = (tStop - t_in) / steps;

    // initialize output result to accumulate
    float transparency = 1;
    glm::vec3 result(0.f);


    for (int i = 0; i < steps; i++) {
        float rand = rand01() - 0.5f; // random between [-0.5, 0.5] for sample jitter
        float t = t_in + step_size * (i + 0.5f + rand);
        glm::vec3 pos = ray.origin + t * dir; // sample point

        float density = calcDensity(fog, pos); // using perlin noise, which varies the sample's value based on position in the perlin noise function
        float t_att = std::exp(-step_size * sigma_t * density);
        transparency *= t_att;

        // Efficiency: break if transparency is low (adapted with Russian roulette to keep some alive to unbias)
        int d = 2; // russian roulette break out term
        if (transparency < 1e-3f) {
            if (rand01() > 1.f / d) {break;}
            else {transparency *= d;}
        }


        // 4. In-Scattering: Along each dp in camera ray (the current loop), calc how much light we transmit through the fog.
        for (const SceneLightData &light : scene.getLights()) {
            glm::vec3 posToLight = glm::vec3(light.pos) - pos;
            glm::vec3 light_dir = glm::normalize(posToLight); // light poisition to intersection point
            float dist = glm::length(posToLight);
            if (light.type == LightType::LIGHT_DIRECTIONAL) {
                light_dir = -glm::normalize(glm::vec3(light.dir));
                dist = INFINITY;
            }

            // calculate light rays
            float cos_theta = glm::dot(dir, light_dir);
            Ray l_ray{pos, light_dir}; // sample point to light

            /////////////////// PHONG LOOP with Transmission //////////////////
            /////// SHADOWS ///////
            if (shadows && scene.occluded(l_ray, dist)) {continue;}

            ////// SPOTLIGHT FALLOFF
            // SPOTLIGHT: calculate angular falloff on intensity
            glm::vec3 intensity = glm::vec3(light.color);
            if (light.type == LightType::LIGHT_SPOT) {
                float outer = light.angle;
                float inner = outer - light.penumbra;

                float x = std::acos(glm::dot(-light_dir, glm::normalize(glm::vec3(light.dir)))); // check
                if (x > outer) {continue;}
                if (x > inner) {
                    float s = (x - inner) / light.penumbra;
                    float falloff = -2 * s * s * s + 3 * s * s; // compute falloff and scale intensity
                    intensity = (1.f - falloff) * intensity;
                }
            }
            /////// DIFFUSE ///////
            // attenuation factor for diffuse
            float att;
            glm::vec3 function = light.function; // att function
            if (light.type == LightType::LIGHT_DIRECTIONAL) {att = 1;} // no attenudation for direction
            else {att = std::min(1.f, 1 / (function[0] + dist * function[1] + dist * dist * function[2]));}


            // 5. Do a ray march along the light rays to calculate the transmittence term, since the fog density is non-uniform
            // intersect the light ray with sphere surface, to calculate the dist and how much we need to march along light ray,
            float l_in, l_out;
            if (fogIntersect(fog, pos, light_dir, l_in, l_out)) {

                // step through each dp along light ray
                float tau = 0; // to accumulate the varying densities along light ray
                int l_steps = 10;
                float l_step_size = std::min(l_out, dist) / l_steps;
                for (int j = 0; j < l_steps; j++) {
                    float tLight = l_step_size * (j + 0.5f);
                    glm::vec3 l_pos = pos + tLight * light_dir;
                    tau += calcDensity(fog, l_pos);
                }

                att *= std::exp(-sigma_t * tau * l_step_size);
                result += intensity * att * transparency * step_size * density * fog.sigmaS * calcPhase(fog.g, cos_theta); // li(x) = exp(-t1*sigma_a) * step_size * light_color
            }
        }
    }
    // combine with background to get final output color
    return bg * transparency + result;
}
