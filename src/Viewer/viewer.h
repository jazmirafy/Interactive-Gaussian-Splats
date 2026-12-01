#pragma once

#include <vector>

#include "../Camera/camera.h"
#include "../Camera/cameraController.h"
#include "ViewerSettings.h"



// Temp Object Struct //
struct PreviewObject
{
    glm::vec3 position{ 0.0f };
    glm::vec3 scale{ 1.0f };
    glm::vec3 color{ 1.0f };

    float alpha = 1.0f;
};



class Viewer
{
public:
    Viewer() = default;


    void Initialize();
    void Update(const CameraInput& input, float deltaTime);
    void Render(); 
    
    void SetScene(std::vector<PreviewObject> objects);
    void ResetSettings();


    Camera&             GetCamera() { return camera; }
    CameraController&   GetCameraController() { return cameraController; };
    ViewerSettings&     GetSettings() { return settings; }


private:

    Camera camera;
    CameraController cameraController;
    ViewerSettings settings;

    std::vector<glm::vec3> pixels; 
    std::vector<PreviewObject> sceneObjects;

    void RenderTic();
    void DrawCube(const glm::vec3& position, const glm::vec3& scale, const glm::vec3& color, float alpha);
    void DrawGrid();


};