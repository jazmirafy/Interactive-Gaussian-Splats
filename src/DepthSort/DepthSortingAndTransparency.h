#pragma once

#include <vector>

#include <glm/glm.hpp>
#include <glm/gtc/quaternion.hpp>

// DepthSortingAndTransparency. 
namespace DSAT
{

    // PLACEHOLDER STRUCT
    struct Ellipsoid
    {
        glm::vec3 position{ 0.0f };
        glm::vec3 radii{ 1.0f };
        glm::quat orientation{ 1.0f, 0.0f, 0.0f, 0.0f };
        glm::vec3 albedo{ 1.0f };
        float alpha{ 1.0f };
    };

    // PLACEHOLDER STRUCT
    // ellipsoid that has been projected to screen space
    // must be filled out to use depth/compositing functions
    struct ProjectedEllipsoid
    {
        float view_depth{ 0.0f };
        glm::vec2 center_pixel{ 0.0f, 0.0f };
        glm::mat2 inverse_covariance{ 0.0f, 0.0f, 0.0f, 0.0f };
        glm::vec2 aabb_pixel_min{ 0.0f, 0.0f };
        glm::vec2 aabb_pixel_max{ 0.0f, 0.0f };
        glm::vec3 albedo{ 0.0f };
        float alpha{ 0.0f };
    };

    // Camera parameters passed alongside a caller-supplied view matrix.
    // must be filled out to use depth/compositing functions
    struct CameraView 
    {
        glm::mat4 view{ 1.0f };               
        int view_width{ 1280 };
        int view_height{ 720 };
        float vertical_fov_radians{ glm::radians(60.0f) };
        float near{ 0.05f };
    };

    // order to render ellipsoids when depth sorting and compositing
    enum class SortOrder
    {
        front_to_back,
        back_to_front
    };

    // PLACEHOLDER FUNCTION
    // temporary helper function for generating screen space data
	// projects a world space ellipsoid into screen space to prepare it for depth sorting and compositing
    // returns false if not visible or invalid
    // when connecting code with other parts, ensure that projected ellipsoid data is stored so the depth sorting and compositing work!!!!
    bool projectEllipsoid(const Ellipsoid& ellipsoid, const CameraView& camera, ProjectedEllipsoid& outProjected);

    // sort projected ellipsoids based on their depth from the camera view in front to back or back to front order and return the sorted list of projected ellipsoids
    void sortProjectedEllipsoids(std::vector<ProjectedEllipsoid>& ellipsoids, SortOrder order = SortOrder::front_to_back);

    // composite sorted ellipsoids into a linear RGB pixel buffer with a size of the screen space in pixels and return the pixel buffer
    std::vector<glm::vec3> compositeProjectedEllipsoids(const std::vector<ProjectedEllipsoid>& depth_sorted_ellipsoids, const CameraView& camera, SortOrder order = SortOrder::front_to_back, const glm::vec3& ambient_volume_color = glm::vec3(0.0f));

    // PLACEHOLDER FUNCTION
    // temportary helper function to render a frame of splats that are projected into view space, depth sorted, and composited
    std::vector<glm::vec3> renderSplatFrame(const std::vector<Ellipsoid>& ellipsoids, const CameraView& camera, SortOrder order = SortOrder::front_to_back, const glm::vec3& ambient_volume_color = glm::vec3(0.0f));
} 