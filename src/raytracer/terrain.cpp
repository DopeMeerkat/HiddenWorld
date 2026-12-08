#include "raytracer/terrain.h"

/**
 * @brief Setter function for terrain parameters the ini
 * @param all paraameters
 */
void Terrain::setParams(const TerrainParams &params) {
    m_gen.setParams(params.octaves, params.frequency, params.amplitude, params.seed);
    m_steps = params.steps;
    m_eps = params.eps;
}

/**
 * @brief Polymorphic function for ray intersect with terrain, using a ray marcher to find intersection
 * @param
 * Ray& r: reference to ray in world coordinates
 * float& t: reference to t value that gets computed at intersect. If no intersect, t=INFINITY
 * glm::vec4& n: reference to normal that gets computed at intersect. If no intersect, norm is unitialized
 * @return Bool: true if shape & ray intersect, else false
 */
bool Terrain::intersect(const Ray &ray, Hit &hit) const {
    // box test to determine where to start ray march
    float t_near = -INFINITY, t_far = INFINITY;
    for (int i = 0; i < 3; i++) {
        float t0 = (-0.5f - ray.origin[i]) / ray.direction[i];
        float t1 = (0.5f - ray.origin[i]) / ray.direction[i];
        if (t0 > t1) {std::swap(t0, t1);}
        t_near = std::max(t_near, t0);
        t_far  = std::min(t_far,  t1);
    }
    if (t_near > t_far || t_far < 0.f) {return false;} // no hit into box


    float scale = (float)m_steps; // set by ini key terrain-steps
    float start = std::max(t_near, 0.f);
    float end = t_far;

    float dt = (end - start) / scale;
    float lh = 0.0;
    float ly = 0.0;
    float eps = m_eps;
    bool prev_above = false;

    // RAY MARCH: Inigo Quilez pseudocode
    for (int i = 0; i < m_steps; i++) {
        float k = start + i * dt;
        glm::vec3 p = ray.origin + ray.direction * k;
        float h = height(p.x, p.z); // retrieve height via terrain generator

        bool above = p.y >= h;
        if (!above && prev_above) { // hit
            // linear approximation
            float t = k - dt + dt * (lh - ly) / (p.y - ly - h + lh);
            if (t > kEpsilon) {
                glm::vec3 sample_p = ray.origin + ray.direction * t;
                glm::vec3 g = m_gen.getNormal(sample_p.x + 0.5f, sample_p.z + 0.5f, eps);
                hit.t = t;
                hit.normal = glm::normalize(glm::vec3(g.x, g.z, g.y));
                return true;
            }
        }
        // dt = 0.01*k; // make accuracy linear to dist
        prev_above = above;
        lh = h;
        ly = p.y;
    }
    return false;
}

/**
 * @brief calculate the 2D UV coordinate of a given intersection point
 * @param intersect point in object space
 * @return uv coordinates in object space
 */
glm::vec2 Terrain::uv(const glm::vec3 &p, const glm::vec3 &normal) const {
    return glm::vec2(p.x + 0.5f, p.z + 0.5f);
}

void Terrain::uvGradient(const glm::vec3 &p, const glm::vec3 &normal, glm::vec3 &dudp, glm::vec3 &dvdp) const {
    dudp = glm::vec3(1.f, 0.f, 0.f);
    dvdp = glm::vec3(0.f, 0.f, 1.f);
}

/**
 * @brief color terrain based on height
 * @param intersect point in object space
 * @return uv coordinates in object space
 */
SceneMaterial Terrain::shadeMaterial(const SceneMaterial &m, const glm::vec3 &worldNormal) const {
    SceneMaterial out = m;
    float w = std::clamp((worldNormal.y - 0.6f) / (0.9f - 0.6f), 0.f, 1.f);
    float a = w * w * (3 - 2 * w);
    out.cDiffuse = (1 - a) * m_rock + a * m_grass;
    out.cAmbient = 0.2f * out.cDiffuse;
    return out;
}
