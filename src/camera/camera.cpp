#include "camera.h"
#include <cmath>

Camera::Camera(const SceneCameraData &data, float aspectRatio)
    : m_position(data.pos),
    m_aspectRatio(aspectRatio),
    m_heightAngle(data.heightAngle),
    m_focalLength(data.focalLength),
    m_aperture(data.aperture)
{
    // Orthonormal camera basis
    glm::vec3 look = glm::vec3(data.look);
    glm::vec3 up = glm::vec3(data.up);
    glm::vec3 w = glm::normalize(-look);
    glm::vec3 v = glm::normalize(up - glm::dot(up, w) * w);
    glm::vec3 u = glm::cross(v, w);

    // GLM matrices are column-major, world->camera rotation
    glm::mat4 rotate(u.x, v.x, w.x, 0.f,
                    u.y, v.y, w.y, 0.f,
                    u.z, v.z, w.z, 0.f,
                     0.f, 0.f, 0.f, 1.f);

    // move the camera to the origin then rotate
    glm::mat4 translate(1.f); // identity
    translate[3] = glm::vec4(-m_position, 1.f); // column 3 = (-Px, -Py, -Pz, 1), translate by -pos

    m_viewMatrix = rotate * translate;
    m_inverseViewMatrix = glm::inverse(m_viewMatrix);
}

Ray Camera::generateRay(float u, float v) const {
    const float k = 1.f; // view plane depth

    float x = u - 0.5f;
    float y = 0.5f - v; // flipped cuz rows counting down from the top

    float viewHeight = 2.f * k * std::tan(m_heightAngle / 2.f);
    float viewWidth = viewHeight * m_aspectRatio;

    // Direction in cam space to world space - eye is at the origin
    glm::vec4 dirCamera(viewWidth * x, viewHeight * y, -k, 0.f); // dir not translated
    glm::vec3 dirWorld = glm::vec3(m_inverseViewMatrix * dirCamera);

    return Ray{m_position, dirWorld};
}


glm::mat4 Camera::getViewMatrix() const {
    return m_viewMatrix;
}

glm::mat4 Camera::getInverseViewMatrix() const {
    return m_inverseViewMatrix;
}

glm::vec3 Camera::getPosition() const {
    return m_position;
}

float Camera::getAspectRatio() const {
    return m_aspectRatio;
}


float Camera::getHeightAngle() const {
    return m_heightAngle;
}

float Camera::getFocalLength() const {
    return m_focalLength;
}

float Camera::getAperture() const {
    return m_aperture;
}

glm::vec3 Camera::directionPerU() const {
    float viewHeight = 2.f * std::tan(m_heightAngle / 2.f); // k = 1, like in generateRay
    float viewWidth = viewHeight * m_aspectRatio;
    return glm::vec3(m_inverseViewMatrix * glm::vec4(viewWidth, 0.f, 0.f, 0.f)); // w = 0: a direction
}

glm::vec3 Camera::directionPerV() const {
    float viewHeight = 2.f * std::tan(m_heightAngle / 2.f);
    return glm::vec3(m_inverseViewMatrix * glm::vec4(0.f, -viewHeight, 0.f, 0.f)); // v grows downward
}
