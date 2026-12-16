#include "Camera.hpp"


namespace gps {
    //Camera constructor
    Camera::Camera(glm::vec3 cameraPosition, glm::vec3 cameraTarget, glm::vec3 cameraUp) {
        //TODO
        this->cameraPosition = cameraPosition;
        this->cameraTarget = cameraTarget;
        this->cameraUpDirection = cameraUp;
    }
    glm::vec3 Camera::getPosition() const {
        return cameraPosition;
    }

    void Camera::setPosition(const glm::vec3& position) {
        cameraTarget += position - cameraPosition;
        cameraPosition = position;
    }
    
    //return the view matrix, using the glm::lookAt() function
    glm::mat4 Camera::getViewMatrix() {
        return glm::lookAt(cameraPosition, cameraTarget, this->cameraUpDirection);
    }

    //update the camera internal parameters following a camera move event
    void Camera::move(MOVE_DIRECTION direction, float speed) {
        glm::vec3 forward = cameraTarget - cameraPosition;
        forward.y = 0.0f;
        forward = glm::normalize(forward);
        const glm::vec3 right = glm::normalize(glm::cross(forward, cameraUpDirection));

        glm::vec3 offset(0.0f);
        switch (direction) {
            case MOVE_FORWARD: offset = forward * speed;
                break;
            case MOVE_BACKWARD: offset = -forward * speed;
                break;
            case MOVE_RIGHT: offset = right * speed;
                break;
            case MOVE_LEFT: offset = -right * speed;
                break;
        }

        cameraPosition += offset;
        cameraTarget += offset;
    }

    //update the camera internal parameters following a camera rotate event
    //yaw - camera rotation around the y axis
    //pitch - camera rotation around the x axis
    void Camera::rotate(float pitch, float yaw) {
        //TODO
        const glm::vec3 forward = glm::normalize(cameraTarget - cameraPosition);

        const float currentPitch = glm::degrees(glm::asin(glm::clamp(forward.y, -1.0f, 1.0f)));
        const float currentYaw = glm::degrees(std::atan2(forward.z, forward.x));

        const float pitchRad = glm::radians(glm::clamp(currentPitch + pitch, -89.0f, 89.0f));
        const float yawRad = glm::radians(currentYaw + yaw);

        const glm::vec3 newForward(
            glm::cos(yawRad) * glm::cos(pitchRad),
            glm::sin(pitchRad),
            glm::sin(yawRad) * glm::cos(pitchRad)
        );

        cameraTarget = cameraPosition + newForward;
    }
}
