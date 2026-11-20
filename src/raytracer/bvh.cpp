#include "raytracer/bvh.h"
#include <algorithm>
#include <numeric>

namespace {
constexpr int kMaxLeafShapes = 2;// stop splitting when a group is this small
}

void BVH::build(const std::vector<AABB> &shapeBounds) {
    m_nodes.clear();
    m_indices.resize(shapeBounds.size());
    std::iota(m_indices.begin(), m_indices.end(), 0);// fills 0, 1, 2, ... (every shape number once)

    if (shapeBounds.empty()) return;
    buildRecursive(shapeBounds, 0, static_cast<int>(shapeBounds.size()));
}

int BVH::buildRecursive(const std::vector<AABB> &boxes, int start, int end) {
    // Reserve this node's slot first. We keep its INDEX (not a reference), because  building the children adds more nodes and the vector may move in memory
    int nodeIndex = static_cast<int>(m_nodes.size());
    m_nodes.emplace_back();

    // 1. This node's box wraps every shape in [start, end).
    AABB bounds;
    for (int i = start; i < end; i++) {
        bounds.expand(boxes[m_indices[i]]);
    }
    m_nodes[nodeIndex].bounds = bounds;

    // 2. Few enough shapes: this is a leaf.
    int count = end - start;
    if (count <= kMaxLeafShapes) {
        m_nodes[nodeIndex].start = start;
        m_nodes[nodeIndex].count = count;
        return nodeIndex;
    }

    // 3. Longest axis = the direction in which the shapes' CENTERS are most spread out
    AABB centers;
    for (int i = start; i < end; i++) {
        centers.expand(boxes[m_indices[i]].center());
    }
    glm::vec3 spread = centers.extent();
    int axis = 0; // 0 = x, 1 = y, 2 = z
    if (spread.y > spread[axis]) axis = 1;
    if (spread.z > spread[axis]) axis = 2;

    // 4. Sort this group by center along that axis, then cut the list in half
    std::vector<std::pair<float, int>> keyed;// (center along the axis, shape number)
    for (int i = start; i < end; i++) {
        int shape = m_indices[i];
        keyed.push_back({boxes[shape].center()[axis], shape});
    }
    std::sort(keyed.begin(), keyed.end());// pairs sort by their first value, the center
    for (int i = 0; i < count; i++) {
        m_indices[start + i] = keyed[i].second;// write the sorted shape numbers back
    }
    int middle = start + count / 2;

    // 5. Build each half - the recursion
    int leftChild = buildRecursive(boxes, start, middle);
    int rightChild = buildRecursive(boxes, middle, end);
    m_nodes[nodeIndex].left = leftChild;
    m_nodes[nodeIndex].right = rightChild;
    return nodeIndex;
}