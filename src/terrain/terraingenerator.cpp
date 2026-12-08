#include "terraingenerator.h"

#include <cmath>
#include <cstdlib>
#include "glm/glm.hpp"

// =============== Copied from Lab 5: Terrain
TerrainGenerator::TerrainGenerator()
{
  // Task 8: turn off wireframe shading
  // m_wireshade = true; // STENCIL CODE
  m_wireshade = false; // TA SOLUTION

  // Define resolution of terrain generation
  m_resolution = 100;

  // Generate random vector lookup table
  m_lookupSize = 1024;
  buildLookup(m_seed);
}

// proj 6: (re)populate the random vector lookup table from a seed
void TerrainGenerator::buildLookup(int seed)
{
  m_randVecLookup.clear();
  m_randVecLookup.reserve(m_lookupSize);

  // Initialize random number generator
  std::srand(seed);

  // Populate random vector lookup table
  for (int i = 0; i < m_lookupSize; i++)
  {
    m_randVecLookup.push_back(glm::vec2(std::rand() * 2.0 / RAND_MAX - 1.0,
                                        std::rand() * 2.0 / RAND_MAX - 1.0));
    }
}



// Destructor
TerrainGenerator::~TerrainGenerator()
{
    m_randVecLookup.clear();
}

// Helper for generateTerrain()
void addPointToVector(glm::vec3 point, std::vector<float>& vector) {
    vector.push_back(point.x);
    vector.push_back(point.y);
    vector.push_back(point.z);
}


// Samples the (infinite) random vector grid at (row, col)
glm::vec2 TerrainGenerator::sampleRandomVector(int row, int col) const
{
    std::hash<int> intHash;
    int index = intHash(row * 41 + col * 43) % m_lookupSize;
    return m_randVecLookup.at(index);
}

// Takes a grid coordinate (row, col), [0, m_resolution), which describes a vertex in a plane mesh
// Returns a normalized position (x, y, z); x and y in range from [0, 1), and z is obtained from getHeight()
glm::vec3 TerrainGenerator::getPosition(int row, int col) {
    // Normalizing the planar coordinates to a unit square
    // makes scaling independent of sampling resolution.
    float x = 1.0 * row / m_resolution;
    float y = 1.0 * col / m_resolution;
    float z = getHeight(x, y);
    return glm::vec3(x,y,z);
}



// Helper for computePerlin() and, possibly, getColor()
float interpolate(float A, float B, float alpha) {
    float output = A + (alpha * alpha * (3 - 2*alpha)) * (B-A); // ease(x) = 3x^2 - 2x^3
    return output;
}

// ==================================================================================

// ====================== MODIFIED FROM LAB 5 =======================
// Takes a normalized (x, y) position, in range [0,1)
// Returns a height value, z, by sampling a noise function
float TerrainGenerator::getHeight(float x, float y) const {
    float base_f = m_freq;     // ini: terrain-frequency
    float base_amp = m_amp;    // ini: terrain-amplitude
    int levels = m_octaves;    // ini: terrain-octaves
    float output = 0;
    int mult = 1;
    for (int i = 0; i < levels ; i ++ ) {
        output += computePerlin(x * base_f *mult, y * base_f *mult) * base_amp/(float)mult;
        mult *= 2; // Edit: Integer multiple instead of pow() for speed up
    }
    return output;
}

glm::vec3 TerrainGenerator::getNormal(float x, float y, float eps) const {
    glm::vec3 V(x, y, getHeight(x, y));
    glm::vec3 norm(0.f);
    const glm::vec2 offsets[8] = {
        glm::vec2(1, 0),
        glm::vec2(1, 1),
        glm::vec2(0, 1),
        glm::vec2(-1, 1),
        glm::vec2(-1, 0),
        glm::vec2(-1, -1),
        glm::vec2(0, -1),
        glm::vec2(1, -1)
    };
    for (int i = 0; i < 8; i++) {
        glm::vec2 a = glm::vec2(x, y) + eps * offsets[i];
        glm::vec2 b = glm::vec2(x, y) + eps * offsets[(i + 1) % 8];
        glm::vec3 n1(a.x, a.y, getHeight(a.x, a.y));
        glm::vec3 n2(b.x, b.y, getHeight(b.x, b.y));
        norm += glm::cross(n1 - V, n2 - V);
    }
    return glm::normalize(norm);
}


// Computes the intensity of Perlin noise at some point
float TerrainGenerator::computePerlin(float x, float y) const {
    // Task 1: get grid indices (as ints)
    int x_min = (int)std::floor(x);
    int y_min = (int)std::floor(y);

    // Edit: Changed from vector to const array for speed up
    const glm::vec2 points[4] = {
        glm::vec2(x_min, y_min),
        glm::vec2(x_min+1, y_min),
        glm::vec2(x_min+1, y_min+1),
        glm::vec2(x_min, y_min+1)

    };

    // Edit: changed to array for speed up
    glm::vec2 rand_vectors[4];
    int iter=0;
    for (auto point: points) {
        rand_vectors[iter] = sampleRandomVector(point.x, point.y);
        iter++;
    }

    float A = glm::dot((glm::vec2(x,y) - points[0]), rand_vectors[0]); // dot product between top-left direction and its offset
    float B = glm::dot((glm::vec2(x,y) - points[1]), rand_vectors[1]); // dot product between top-right direction and its offset
    float C = glm::dot((glm::vec2(x,y) - points[2]), rand_vectors[2]); // dot product between bottom-right direction and its offset
    float D = glm::dot((glm::vec2(x,y) - points[3]), rand_vectors[3]); // dot product between bottom-left direction and its offset

    float x_dist = x - x_min;
    float y_dist = y - y_min;

   return interpolate(interpolate(A, B, x_dist), interpolate(D, C, x_dist), y_dist);
}


// set params in ini
void TerrainGenerator::setParams(int octaves, float freq, float amp, int seed)
{
    m_octaves = octaves;
    m_freq = freq;
    m_amp = amp;
    if (seed != m_seed) {
        m_seed = seed;
        buildLookup(m_seed);
    }
}
