#include "raytracescene.h"
#include "utils/sceneparser.h"
#include <iostream>
#include <map>

namespace {

// Box around a shape in world space. Every primitive fits inside the unit cube
// [-0.5, 0.5]^3 in object space, so we move that cube's 8 corners into world space
// with the shape's CTM and wrap them. (The box may be larger than the shape, never smaller!)
AABB computeWorldBounds(const glm::mat4 &ctm) {
    AABB bounds;
    const float half = 0.5f + 2.f * kEpsilon; //shapes accept hits up to kEpsilon past their surface
    for (float x : {-half, half}) {
        for (float y : {-half, half}) {
            for (float z : {-half, half}) {
                glm::vec4 cornerWorld = ctm * glm::vec4(x, y, z, 1.f);// a point, so w = 1
                bounds.expand(glm::vec3(cornerWorld));
            }
        }
    }
    return bounds;
}
} // namespace

RayTraceScene::RayTraceScene(int width, int height, const RenderData &metaData,
                             bool useAcceleration, bool loadTextures, bool buildMipmaps,
                             bool loadNormalMaps,
                             const EnvironmentMapConfig &environmentConfig,
                             const CameraOverride &cameraOverride,
                             const TerrainParams &terrain)
    : m_width(width),
    m_height(height),
    m_globalData(metaData.globalData),
    m_lights(metaData.lights),
    m_camera(metaData.cameraData, static_cast<float>(width) / height, cameraOverride),
    m_useAcceleration(useAcceleration)
{
    if (!environmentConfig.filename.empty()) {
        auto environment = std::make_unique<EnvironmentMap>(environmentConfig);
        if (!environment->valid()) {
            std::cerr << "Error loading environment map: " << environment->error() << "\n";
        } else {
            m_environment = std::move(environment);
        }
    }

    std::map<std::string, std::shared_ptr<Image>> textureCache; // image file -> loaded image
    std::map<std::string, std::shared_ptr<MipPyramid>> mipCache; // image file -> its mip pyramid
    std::map<std::string, std::shared_ptr<MipPyramid>> normalMipCache;

    for (const RenderShapeData &renderShape : metaData.shapes) {
        std::unique_ptr<Primitive> primitive = Primitive::create(renderShape.primitive.type);
        if (!primitive){
            std::cerr << "Warning: unsupported primitive type, skipping a shape\n";
            continue;
        }
        if (renderShape.primitive.type == PrimitiveType::PRIMITIVE_TERRAIN) {
            static_cast<Terrain *>(primitive.get())->setParams(terrain);
        }

        SceneShape shape;
        shape.primitive = std::move(primitive);
        shape.ctm = renderShape.ctm;
        shape.inverseCtm = glm::inverse(renderShape.ctm);
        shape.normalMatrix = glm::transpose(glm::inverse(glm::mat3(renderShape.ctm)));
        shape.data = renderShape.primitive;
        shape.worldBounds = computeWorldBounds(renderShape.ctm);

        if (loadTextures && shape.data.material.textureMap.isUsed) {
            const std::string &file = shape.data.material.textureMap.filename;
            std::shared_ptr<Image> &cached = textureCache[file]; // one load per file, shared by every shape using it
            if (!cached) {
                cached = std::shared_ptr<Image>(loadImageFromFile(file), [](Image *img) {
                    if (img) {
                        delete[] img->data;
                        delete img;
                    } //loadImageFromFile allocates both with new
                });
            }
            shape.texture = cached; // stays null if the image failed to load, so the shape is just not textured
            if (buildMipmaps && cached) {
                std::shared_ptr<MipPyramid> &pyramid = mipCache[file]; // build once per file, shared by every shape using it
                if (!pyramid) {
                    pyramid = std::make_shared<MipPyramid> (buildMipPyramid(cached));
                }
                shape.mipmaps = pyramid;
            }
        }

        if (loadNormalMaps && shape.data.material.bumpMap.isUsed) {
            const std::string &file = shape.data.material.bumpMap.filename;
            std::shared_ptr<Image> &cached = textureCache[file];
            if (!cached) {
                cached = std::shared_ptr<Image>(loadImageFromFile(file), [](Image *img) {
                    if (img) {
                        delete[] img->data;
                        delete img;
                    }
                });
            }
            shape.normalMap = cached;
            if (buildMipmaps && cached) {
                std::shared_ptr<MipPyramid> &pyramid = normalMipCache[file];
                if (!pyramid) {
                    pyramid = std::make_shared<MipPyramid>(buildNormalMipPyramid(cached));
                }
                shape.normalMipmaps = pyramid;
            }
        }

        m_shapes.push_back(std::move(shape));
        // std::cout << "bounds min (" << shape.worldBounds.minCorner.x << ", " << shape.worldBounds.minCorner.y << ", " << shape.worldBounds.minCorner.z
        //           << ") max (" << shape.worldBounds.maxCorner.x << ", " << shape.worldBounds.maxCorner.y << ", " << shape.worldBounds.maxCorner.z << ")\n";
    }

    //Build the tree ONCE, after every shape has been added.
    if (m_useAcceleration) {
        //One world-space box per shape, in the same order as m_shapes,so shape number i in the tree means m_shapes[i].
        std::vector<AABB> shapeBounds;
        for (const SceneShape &shape : m_shapes) {
            shapeBounds.push_back(shape.worldBounds);
        }
        m_bvh.build(shapeBounds);
    }
}

bool RayTraceScene::intersect(const Ray &ray, SurfaceHit &closest) const {
    bool found = false;

    if (m_useAcceleration && !m_bvh.empty()) {
        traverse(0, ray, found, closest);// node 0 is the root of the tree
    } else {
        for (const SceneShape &shape : m_shapes) { // no tree: test every shape
            testShape(shape, ray, found, closest);
        }
    }
    return found;
}


bool RayTraceScene::occluded(const Ray &ray, float maxT) const {
    SurfaceHit hit;
    if (m_useAcceleration && !m_bvh.empty()) {
        return intersect(ray, hit) && hit.t < maxT; //the tree already skips most shapes
    }

    bool found = false;
    for (const SceneShape &shape : m_shapes) {
        testShape(shape, ray, found, hit);
        if (found && hit.t < maxT) {
            return true; //something blocks the ray: stop looking at the remaining shapes
        }
    }
    return false;
}

// Tests ONE shape against the ray; keeps the result if it is the closest hit so far
void RayTraceScene::testShape(const SceneShape &shape, const Ray &ray, bool &found, SurfaceHit &closest) const {
    // World ray -> object ray (inverseCtm takes world space to object space)
    // 4x4 matrix needs a 4-number vector, but the ray stores 3 numbers. So add a 4th number (w), multiply, then drop it again.

    //1. The origin is a POINT, so w = 1 (the translation part of the matrix applies)
    glm::vec4 originWorld = glm::vec4(ray.origin, 1.f);
    glm::vec4 originObject = shape.inverseCtm * originWorld;

    //2. The direction is a VECTOR, so w = 0 (translation must NOT apply) so t stays the same in both spaces
    glm::vec4 directionWorld = glm::vec4(ray.direction, 0.f);
    glm::vec4 directionObject = shape.inverseCtm * directionWorld;

    //3. Pack the results into a Ray, dropping the 4th number (w)
    Ray objectRay;
    objectRay.origin = glm::vec3(originObject);
    objectRay.direction = glm::vec3(directionObject);

    Hit hit;
    if (!shape.primitive->intersect(objectRay, hit)) {
        return; //this shape was missed
    }
    if (found && hit.t >= closest.t) {
        return; //we already have a closer hit, skip this one
    }
    //otherwise new closest hit
    found = true;
    closest.t = hit.t; //distance along the ray
    closest.position = ray.origin + hit.t * ray.direction; //hit point in world space
    closest.normal = glm::normalize(shape.normalMatrix * hit.normal); //normal back in world space
    closest.shape = &shape;
    closest.objectPosition = objectRay.origin + hit.t * objectRay.direction; // t is the same in object space
    closest.objectNormal = hit.normal;
}

//BVH traversal
void RayTraceScene::traverse(int nodeIndex, const Ray &ray, bool &found, SurfaceHit &closest) const {
    const BVHNode &node = m_bvh.nodes()[nodeIndex];

    //Does the ray touch this node's box at all? If not, skip everything below it
    float tBox;
    if (!node.bounds.intersect(ray, tBox)) {
        return;
    }

    //The box starts farther away than the closest hit we already have, so nothing
    //inside it can be closer. (The small margin guards against rounding error.)
    if (found && tBox > closest.t + kEpsilon) {
        return;
    }

    if (node.isLeaf()) {
        //Leaf: test the real shapes it holds
        for (int i = node.start; i < node.start + node.count; i++) {
            testShape(m_shapes[m_bvh.shapeIndices()[i]], ray, found, closest);
        }
        return;
    }

    //Internal node: look inside both children
    traverse(node.left, ray, found, closest);
    traverse(node.right, ray, found, closest);
}

const int& RayTraceScene::width() const {
    return m_width;
}

const int& RayTraceScene::height() const {
    return m_height;
}

const SceneGlobalData& RayTraceScene::getGlobalData() const {
    return m_globalData;
}

const Camera& RayTraceScene::getCamera() const {
    return m_camera;
}

const std::vector<SceneLightData>& RayTraceScene::getLights() const {
    return m_lights;
}
bool RayTraceScene::hasEnvironment() const {
    return static_cast<bool>(m_environment) && m_environment->valid();
}

glm::vec3 RayTraceScene::sampleEnvironmentRadiance(const glm::vec3 &direction) const {
    return m_environment ? m_environment->sampleRadiance(direction) : glm::vec3(0.f);
}

glm::vec3 RayTraceScene::sampleEnvironmentIrradiance(const glm::vec3 &normal) const {
    return m_environment ? m_environment->sampleIrradiance(normal) : glm::vec3(0.f);
}
