
#include "Viewer.h"

#include <GLFW/glfw3.h>
#include <glm/gtc/type_ptr.hpp>

#include <utility>
#pragma comment(lib, "opengl32.lib")


// ====== General Methods ====== //
#pragma region 

void Viewer::Initialize()
{
    glEnable(GL_DEPTH_TEST);
}
void Viewer::Update(const CameraInput& input, float deltaTime)
{
    cameraController.Update(camera, input, deltaTime);
}
void Viewer::Render()
{

    glClearColor(
        settings.backgroundColor.r,
        settings.backgroundColor.g,
        settings.backgroundColor.b,
        1.0f );

    glClear(GL_COLOR_BUFFER_BIT |  GL_DEPTH_BUFFER_BIT);
    RenderTic();

}

#pragma endregion



// ====== Scene Management ====== //

void Viewer::SetScene(std::vector<PreviewObject> objects)
{
    sceneObjects = std::move(objects);
}
void Viewer::ResetSettings()
{
    settings = ViewerSettings{};
}



// ====== Render Methods ====== //
#pragma region 

void Viewer::RenderTic()
{

    // Retrieve camera matrices, and apply them...
    const glm::mat4 projection = camera.GetProjectionMatrix();
    const glm::mat4 view = camera.GetViewMatrix();

    glMatrixMode(GL_PROJECTION);
    glLoadMatrixf(glm::value_ptr(projection));

    glMatrixMode(GL_MODELVIEW);
    glLoadMatrixf(glm::value_ptr(view));


    // Draw a grid for clarity now...
    DrawGrid();

    // Turn on alpha blending...
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);


    // Render each scene object...
    for (const auto& object : sceneObjects)
    {

        // Render cube...
        const glm::vec3 scale = object.scale * glm::max(settings.scaleMultiplier, 0.0f);
        const float alpha = glm::clamp(object.alpha * settings.opacityMultiplier, 0.0f, 1.0f);
        DrawCube(object.position, scale, object.color, alpha);

    }

    glDisable(GL_BLEND);

}

#pragma endregion




// ====== Temp Draw Shape Methods ====== //
#pragma region 

void Viewer::DrawCube(
    const glm::vec3& position,
    const glm::vec3& scale,
    const glm::vec3& color,
    float alpha)
{
    glPushMatrix();

    // Apply object transformation.

    glTranslatef(position.x, position.y, position.z);
    glScalef( scale.x, scale.y, scale.z );

    glColor4f(color.r, color.g, color.b, alpha );

    const float s = 0.5f;



    // Make Cube //

    // Used for starting primatives...
    glBegin(GL_QUADS);


    // Front
    glVertex3f(-s, -s, s);
    glVertex3f(s, -s, s);
    glVertex3f(s, s, s);
    glVertex3f(-s, s, s);

    // Back
    glVertex3f(s, -s, -s);
    glVertex3f(-s, -s, -s);
    glVertex3f(-s, s, -s);
    glVertex3f(s, s, -s);

    // Left
    glVertex3f(-s, -s, -s);
    glVertex3f(-s, -s, s);
    glVertex3f(-s, s, s);
    glVertex3f(-s, s, -s);

    // Right
    glVertex3f(s, -s, s);
    glVertex3f(s, -s, -s);
    glVertex3f(s, s, -s);
    glVertex3f(s, s, s);

    // Top
    glVertex3f(-s, s, s);
    glVertex3f(s, s, s);
    glVertex3f(s, s, -s);
    glVertex3f(-s, s, -s);

    // Bottom
    glVertex3f(-s, -s, -s);
    glVertex3f(s, -s, -s);
    glVertex3f(s, -s, s);
    glVertex3f(-s, -s, s);

    glEnd();

    glPopMatrix();
}

void Viewer::DrawGrid()
{
    glColor3f(0.25f, 0.25f, 0.25f);

    glBegin(GL_LINES);

    for (int i = -20; i <= 20; i++)
    {
        float coordinate = static_cast<float>(i);

        glVertex3f(coordinate, -1.5f, -20.0f);
        glVertex3f(coordinate, -1.5f, 20.0f);

        glVertex3f(-20.0f, -1.5f, coordinate);
        glVertex3f(20.0f, -1.5f, coordinate);
    }

    glEnd();
}

#pragma endregion

