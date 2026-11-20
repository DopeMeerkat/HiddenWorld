#pragma once

#include <vector>
#include "raytracer/aabb.h"

// One node of the tree. Stored in a flat vector; children are referred to by index.
struct BVHNode {
    AABB bounds;// box around everything below this node
    int left = -1;// index of the left child node (-1 for a leaf)
    int right = -1;// index of the right child node (-1 for a leaf)
    int start = 0;// leaf only: first position in the BVH's shape-index list
    int count = 0;// leaf only: how many shapes this leaf holds

    bool isLeaf() const { return left < 0; }
};

// Bounding volume hierarchy over a list of boxes - top-down construction.
// It only deals with boxes and shape NUMBERS; the shapes themselves live in RayTraceScene.
class BVH {
public:
    // Builds the tree. shapeBounds[i] is the world-space box of shape number i.
    void build(const std::vector<AABB> &shapeBounds);

    bool empty() const { return m_nodes.empty(); }
    const std::vector<BVHNode> &nodes() const { return m_nodes; } // the root is nodes()[0]
    const std::vector<int> &shapeIndices() const { return m_indices; } // leaves point into this list

private:
    // Builds the node for the shapes at positions [start, end) of m_indices; returns its node index.
    int buildRecursive(const std::vector<AABB> &boxes, int start, int end);

    std::vector<BVHNode> m_nodes;
    std::vector<int> m_indices;// shape numbers, reordered so every leaf covers a contiguous range
};