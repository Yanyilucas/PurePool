#include "camera.h"


Camera::Camera() :
    position(POSITION),
    worldUp(WORLD_UP),
    yaw(YAW),
    pitch(PITCH),
    fov(FOV),
    movementSpeed(SPEED),
    mouseSensitivity(SENSITIVITY) {
    UpdateCameraVectors();
}


glm::mat4 Camera::GetViewMatrix() const
{
    return glm::lookAt(position, position + front, up);
}


glm::mat4 Camera::GetProjectionMatrix(float aspect) const
{
    return glm::perspective(glm::radians(fov), aspect, 0.1f, 100.0f);
}


void Camera::UpdateCameraVectors()
{
    // Calculate the new Front vector
    glm::vec3 f;
    f.x = cos(glm::radians(yaw)) * cos(glm::radians(pitch));
    f.y = sin(glm::radians(pitch));
    f.z = sin(glm::radians(yaw)) * cos(glm::radians(pitch));
    front = glm::normalize(f);

    // Also re-calculate the Right and Up vector
    right = glm::normalize(glm::cross(front, worldUp));  // Normalize the vectors, because their length gets closer to 0 the more you look up or down which results in slower movement.
    up = glm::normalize(glm::cross(right, front));
}


void Camera::ProcessKeyboard(Camera_Movement moveType, float deltaTime) {
    float velocity = movementSpeed * deltaTime;

    if (moveType == FORWARD)
        position += front * velocity;
    if (moveType == BACKWARD)
        position -= front * velocity;
    if (moveType == LEFT)
        position -= right * velocity;
    if (moveType == RIGHT)
        position += right * velocity;
    if (moveType == UP)
        position += up * velocity;
    if (moveType == DOWN)
        position -= up * velocity;
}

void Camera::ProcessMouseMovement(float xoffset, float yoffset) {
    xoffset *= mouseSensitivity;
    yoffset *= mouseSensitivity;
    yaw += xoffset;
    pitch -= yoffset;
    // 限制 pitch，避免万向节锁
    if (pitch > 89.0f) pitch = 89.0f;
    if (pitch < -89.0f) pitch = -89.0f;
    UpdateCameraVectors();
}

void Camera::ProcessMouseScroll(float yoffset) {
    fov -= yoffset;
    if (fov < MIN_FOV) fov = MIN_FOV;
    if (fov > MAX_FOV) fov = MAX_FOV;
}