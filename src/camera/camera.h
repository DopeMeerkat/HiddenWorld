#pragma once

#include <glm/glm.hpp>
#include "utils/scenedata.h"
#include "raytracer/ray.h"

struct CameraOverride {
    bool enabled = false;
    glm::mat4 cameraToWorld = glm::mat4(1.f);
    float fx = 1.f;
    float fy = 1.f;
    float cx = 0.f;
    float cy = 0.f;
    int width = 1;
    int height = 1;
};

// A class representing a virtual camera.

// Feel free to make your own design choices for Camera class, the functions below are all optional / for your convenience.
// You can either implement and use these getters, or make your own design.
// If you decide to make your own design, feel free to delete these as TAs won't rely on them to grade your assignments.

class Camera {
public:

    // Builds the camera from parsed scene data and the aspect ratio is
    // width/heigth of the image being rendered (the scene file only stores the HEIGHT angle)
    Camera(const SceneCameraData &data, float aspectRatio);
    Camera(const SceneCameraData &data, float aspectRatio, const CameraOverride &overrideData);

    // Returns the view matrix for the current camera settings.
    // You might also want to define another function that return the inverse of the view matrix.
    // World space -> camera space
    glm::mat4 getViewMatrix() const;


    // Camera space -> world space (to send rays out into the scene)
    glm::mat4 getInverseViewMatrix() const;

    // Camera position in world space
    glm::vec3 getPosition() const;

    // Returns the aspect ratio of the camera.
    float getAspectRatio() const;

    // Returns the height angle of the camera in RADIANS.
    float getHeightAngle() const;

    // Returns the focal length of this camera.
    // This is for the depth of field extra-credit feature only;
    // You can ignore if you are not attempting to implement depth of field.
    float getFocalLength() const;

    // Returns the focal length of this camera.
    // This is for the depth of field extra-credit feature only;
    // You can ignore if you are not attempting to implement depth of field.
    float getAperture() const;

    // Builds the primary ray through a point of the image.
    // u, v are fractions across the image in [0, 1], with (0, 0) at the TOP-LEFT.
    Ray generateRay(float u, float v) const;

    // How the ray direction changes when u (or v) goes from 0 to 1 (that is across the whole image)
    glm::vec3 directionPerU() const;
    glm::vec3 directionPerV() const;

private:
    glm::mat4 m_viewMatrix;
    glm::mat4 m_inverseViewMatrix;
    glm::vec3 m_position;
    float m_aspectRatio;
    float m_heightAngle;
    float m_focalLength;
    float m_aperture;
    bool m_calibrated = false;
    CameraOverride m_override;
};
