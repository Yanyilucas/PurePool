#pragma once
#include <glad/glad.h>
#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>

// Defines several possible options for camera movement.
enum Camera_Movement {
    FORWARD,
    BACKWARD,
    LEFT,
    RIGHT,
    UP,
    DOWN
};

// Default camera values
const float YAW = -90.0f;
const float PITCH = 0.0f;
const float SPEED = 0.8f;
const float SENSITIVITY = 0.1f;
const float FOV = 45.0f;
const float MIN_FOV = 40.0f;
const float MAX_FOV = 70.0f;
const glm::vec3 POSITION = glm::vec3(0.0f, 0.0f, 0.0f);
const glm::vec3 WORLD_UP = glm::vec3(0.0f, 1.0f, 0.0f);


class Camera {
    // https://learnopengl.com/Getting-started/Camera
public:
    Camera();
    // get view and projection matrices
    // --------------------------------
    glm::mat4 GetViewMatrix() const;
    glm::mat4 GetProjectionMatrix(float aspect) const;

    // process input
    // -------------
    void ProcessKeyboard(Camera_Movement moveType, float deltaTime);
    void ProcessMouseMovement(float xoffset, float yoffset);
    void ProcessMouseScroll(float yoffset);


private:
    // Camera/View space
    glm::vec3 position;
    glm::vec3 front;
    glm::vec3 right;
    glm::vec3 up;

    // World space
    glm::vec3 worldUp;

    // Euler Angles
    float yaw;
    float pitch;

    // field of view, or Zoom
    float fov;

    // Camera options
    float movementSpeed;
    float mouseSensitivity;

    // 根据 Euler 角更新摄像机的方向向量
    // --------------------------------
    void UpdateCameraVectors();
};


