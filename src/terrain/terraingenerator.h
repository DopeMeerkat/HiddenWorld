#pragma once
#include <glm/glm.hpp>
#include <vector>



class TerrainGenerator
{
public:
    bool m_wireshade;

    TerrainGenerator();
    ~TerrainGenerator();
    int getResolution() { return m_resolution; };

    // Takes a normalized (x, y) position, in range [0,1)
    // Returns a height value, z, by sampling a noise function
    float getHeight(float x, float y) const;
    // Computes the intensity of Perlin noise at some point
    float computePerlin(float x, float y) const;
    // parameters from ini
    void setParams(int octaves, float freq, float amp, int seed);

    // normal computation
    glm::vec3 getNormal(float x, float y, float eps) const;

private:

    // Member variables for terrain generation. You will not need to use these directly.
    std::vector<glm::vec2> m_randVecLookup;
    int m_resolution;
    int m_lookupSize;

    // proj 6: fBm parameters (defaults match the original hard-coded values)
    int m_octaves = 7;
    float m_freq = 2.f;
    float m_amp = 0.35f;
    int m_seed = 1230;
    void buildLookup(int seed);

    // Samples the (infinite) random vector grid at (row, col)
    glm::vec2 sampleRandomVector(int row, int col) const;

    // Takes a grid coordinate (row, col), [0, m_resolution), which describes a vertex in a plane mesh
    // Returns a normalized position (x, y, z); x and y in range from [0, 1), and z is obtained from getHeight()
    glm::vec3 getPosition(int row, int col);





};
