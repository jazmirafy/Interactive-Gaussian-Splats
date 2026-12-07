#include "DepthSortingAndTransparency.h"

#include <algorithm>
#include <cmath>

namespace DSAT
{
    float small_epsilon = 1e-6f;

    // Convert a 3D splat into a 2D ellipsoid for depth sorting and compositing functions
	bool projectEllipsoid(const Ellipsoid& ellipsoid, const CameraView& camera, ProjectedEllipsoid& projected_ellipsoid)
    {
        // error check for illegal camera parameters. if error is caught here, the struct is not intialized correctlye
        if (camera.view_width <= 0 || camera.view_height <= 0 || camera.vertical_fov_radians <= 1e-5f || camera.vertical_fov_radians >= glm::pi<float>())
        {
            return false;
        }

        // set the camera view matrix for transforms by getting euclidean length
        const float sx = glm::length(glm::mat3(camera.view)[0]);
        const float sy = glm::length(glm::mat3(camera.view)[1]);
        const float sz = glm::length(glm::mat3(camera.view)[2]);

        // error check for illegal camera view matrix due to zero length vectors
        if (sx <= small_epsilon || sy <= small_epsilon || sz <= small_epsilon)
        {
            return false;
        }

		// establish camera view matrix for transforms by homogenizing coordinates
        const glm::vec3 view_pos = glm::vec3(camera.view * glm::vec4(ellipsoid.position, 1.0f));
        // establish right handed view towards -z
        const float depth = -view_pos.z;

        // error check for ellipsoid behind the camera
        if (depth <= camera.near)
        {
            return false;
        }

        // compute length of viewfrustrum
        const float fy = 0.5f * camera.view_height / std::tan(0.5f * camera.vertical_fov_radians);
        const float fx = fy * (camera.view_width / camera.view_height);

        // construct rotation matrix
        const glm::mat3 ellipsoid_rotation = glm::mat3_cast(glm::normalize(ellipsoid.orientation));

		// construct scale matrix
        glm::mat3 scale(0.0f);
        scale[0][0] = ellipsoid.radii.x;
        scale[1][1] = ellipsoid.radii.y;
        scale[2][2] = ellipsoid.radii.z;

        // construct 3D covariance matrix for the ellipsoid
        const glm::mat3 cov3D = ellipsoid_rotation * scale * glm::transpose(ellipsoid_rotation * scale);

        // error check divide by zero error for small z value
        if (view_pos.z * view_pos.z <= small_epsilon * small_epsilon)
        {
            return false;
        }

        // construct jacobian matrix for projection
        glm::mat3 jacobian(0.0f);
        jacobian[0][0] = fx / std::abs(view_pos.z);
        jacobian[1][1] = -fy / std::abs(view_pos.z); // project compatability sign change
        jacobian[2][0] = (fx * view_pos.x) / (view_pos.z * view_pos.z);
        jacobian[2][1] = (fy * view_pos.y) / (view_pos.z * view_pos.z);

        // construct rotation matrix
        const glm::mat3 rotation(glm::mat3(camera.view)[0] / sx, glm::mat3(camera.view)[1] / sy, glm::mat3(camera.view)[2] / sz);
        
        const glm::mat3 projected_transform = jacobian * rotation;
        const glm::mat3 cov2D_3x3 = projected_transform * cov3D * glm::transpose(projected_transform);

        // 2D pixel covariance with small low-pass filter to avoid aliasing on tiny splats
        glm::mat2 cov2D(cov2D_3x3[0][0] + 0.3f, cov2D_3x3[1][0],cov2D_3x3[0][1], cov2D_3x3[1][1] + 0.3f);

        // error check non positive coviariance matrix
        const float determinant = glm::determinant(cov2D);
        if (determinant <= small_epsilon * small_epsilon)
        {
            return false;
        }

        // calculate variance of the ellipsoid for bounding
        const float trace = cov2D[0][0] + cov2D[1][1];
        const float disc = std::sqrt(std::max(0.0f, (0.5f * trace) * (0.5f * trace) - determinant));
        const float lambda_max = std::max(small_epsilon, (0.5f * trace) + disc);
        const float radiusPx = 3.0f * std::sqrt(lambda_max);

        // calculate pixel center of ellipsoid
        const float u = fx * (view_pos.x / std::abs(view_pos.z)) + 0.5f * camera.view_width;
		const float v = -fy * (view_pos.y / std::abs(view_pos.z)) + 0.5f * camera.view_height; // project compatability sign change

        // calculate aabb for the ellipsoid
        const glm::vec2 min = glm::max(glm::vec2(0.0f), glm::vec2(u, v) - glm::vec2(radiusPx));
        const glm::vec2 max = glm::min(glm::vec2(camera.view_width - 1.0f, camera.view_height - 1.0f), glm::vec2(u, v) + glm::vec2(radiusPx));

        // error check for invalid bounding box
        if (min.x > max.x || min.y > max.y)
        {
            return false;
        }

        // fill struct with projected ellipsoid data for compositing
        projected_ellipsoid.view_depth = depth;
        projected_ellipsoid.center_pixel = glm::vec2(u, v);
        projected_ellipsoid.inverse_covariance = glm::inverse(cov2D);
        projected_ellipsoid.aabb_pixel_min = min;
        projected_ellipsoid.aabb_pixel_max = max;
        projected_ellipsoid.albedo = ellipsoid.albedo;
        projected_ellipsoid.alpha = ellipsoid.alpha;
        return true;
    }

    // assume that an ellipsoid is projected to screen space and the depth has been calculated in the creation of th ellipsoid
    // by sorting depth after projection, more culling can occur before needing to composite ellipsoids
    void sortProjectedEllipsoids(std::vector<ProjectedEllipsoid>& ellipsoids, SortOrder order)
    {
        // sort projected ellipsoids based on depth in front to back order
        if (order == SortOrder::front_to_back)
        {
            std::sort(ellipsoids.begin(), ellipsoids.end(), [](const ProjectedEllipsoid& a, const ProjectedEllipsoid& b) { return a.view_depth < b.view_depth; });
        }
        // sort projected ellipsoids based on depth in back to frontorder
        else if (order == SortOrder::back_to_front)
        {
        
            std::sort(ellipsoids.begin(), ellipsoids.end(), [](const ProjectedEllipsoid& a, const ProjectedEllipsoid& b) { return a.view_depth > b.view_depth; });
        }
    }

    std::vector<glm::vec3> compositeProjectedEllipsoids(const std::vector<ProjectedEllipsoid>& depth_sorted_ellipsoids, const CameraView& camera, SortOrder order, const glm::vec3& ambient_volume_color)
    {
        // initialize the pixel buffer to the projection size
        std::vector<glm::vec3> pixels(camera.view_width * camera.view_height, glm::vec3(0.0f));
        // clamp to avoid transmittence lock in front to back compositing
        // value should not be 1 or more and ideal around 0.95
        float maximum_occlusion = 0.99f;
		// minimum blend weight required to affect pixel color
        // value should be a small fraction
		float minimum_blend_weight = 1.0f / 255.0f;
        // minimum value of transmittence before a pixel is skipped for being fully occluded
        // value should be a small fraction
        float minimum_transmittance = 1e-6f;

		// front to back compositing starting with the closest ellipsoid and compositing towards the far plane
        if (order == SortOrder::front_to_back)
        {
            // initialize transmittence of light through volume to 1 for all pixels
            std::vector<float> transmittance(camera.view_width * camera.view_height, 1.0f);

            // iterate through ellipsoids starting from the front
            for (const ProjectedEllipsoid& ellipsoid : depth_sorted_ellipsoids)
            {
                // loop through the pixels in the ellipsoid bounding box in row major order
                for (int y = ellipsoid.aabb_pixel_min.y; y <= std::ceil(ellipsoid.aabb_pixel_max.y); y++)
                {
                    // compute memory index for pixel buffer at position
                    for (int x = ellipsoid.aabb_pixel_min.x; x <= std::ceil(ellipsoid.aabb_pixel_max.x); x++)
                    {
                        // compute memory index for pixel buffer at position
                        const int index = y * camera.view_width + x;
                        // get the remaining transmittence at the pixel
                        const float t = transmittance[index];
                        // pixel is almost fully occluded and is skipped
                        if (t < small_epsilon)
                        {
                            continue;
                        }
                        // get the distance from the ellipsoid center to the pixel center
                        const glm::vec2 delta = glm::vec2(static_cast<float>(x) + 0.5f, static_cast<float>(y) + 0.5f) - ellipsoid.center_pixel;
                        // negative exponent converges towards zero as distance from ellipsoid center increases
                        // computes mahalanobis distance for ellipsoid shape using the inverse covariance matrix to calculate gaussain falloff
                        const float exponent = -0.5f * glm::dot(delta, ellipsoid.inverse_covariance * delta);
                        // error case should not be reachable, but if the exponent is positive throw out the pixel. possible issue with covariance matrix?
                        if (exponent > 0.0f)
                        {
                            continue;
                        }
                        // compute pixel blend weight based on the ellipsoid apha and gaussian falloff. ensure weight does not fully occlude the pixel
                        const float w = std::min(maximum_occlusion, ellipsoid.alpha * std::exp(exponent));
                        // do not blend if the weight is too small/transparent to reduce unneccessary computation
                        if (w < minimum_blend_weight)
                        {
                            continue;
                        }
                        // add ellipsoid color to the pixel color based on transmittence and weight
                        pixels[index] += t * w * ellipsoid.albedo;
						// update the remaining transmittence at the pixel based on the weight of the ellipsoid
                        transmittance[index] = t * (1.0f - w);
                    }
                }
            }

            // color background with the ambient scene color based on transmittence at index
            for (int i = 0; i < camera.view_width * camera.view_height; ++i)
            {
                pixels[i] += transmittance[i] * ambient_volume_color;
            }
        }
		// back to front compositing starting with the furthest ellipsoid and compositing towards the view
        else if (order == SortOrder::back_to_front)
        {
            // color background with the ambient scene color
            for (int i = 0; i < camera.view_width * camera.view_height; ++i)
            {
                pixels[i] = ambient_volume_color;
            }
            
            // iterate through ellipsoids starting from the back
            for (const ProjectedEllipsoid& ellipsoid : depth_sorted_ellipsoids)
            {
                // loop through the pixels in the ellipsoid bounding box in row major order
                for (int y = ellipsoid.aabb_pixel_min.y; y <= std::ceil(ellipsoid.aabb_pixel_max.y); y++)
                {
                    for (int x = ellipsoid.aabb_pixel_min.x; x <= std::ceil(ellipsoid.aabb_pixel_max.x); x++)
                    {
                        // compute memory index for pixel buffer at position
                        const int index = y * camera.view_width + x;
                        // get the distance from the ellipsoid center to the pixel center
                        const glm::vec2 delta = glm::vec2(x + 0.5f, y + 0.5f) - ellipsoid.center_pixel;
						// negative exponent converges towards zero as distance from ellipsoid center increases
                        // computes mahalanobis distance for ellipsoid shape using the inverse covariance matrix to calculate gaussain falloff
                        const float exponent = -0.5f * glm::dot(delta, ellipsoid.inverse_covariance * delta);
                        // error case should not be reachable, but if the exponent is positive throw out the pixel. possible issue with covariance matrix?
                        if (exponent > 0.0f) 
                        {
                            continue;
                        }
                        // compute pixel blend weight based on the ellipsoid apha and gaussian falloff. ensure weight does not fully occlude the pixel
                        const float w = std::min(maximum_occlusion, ellipsoid.alpha * std::exp(exponent));
                        // do not blend if the weight is too small/transparent to reduce unneccessary computation
                        if (w < minimum_blend_weight)
                        {
                            continue;
                        }
                        // linearly interpolate the pixel color and the ellipsoid color based on blend weight
                        pixels[index] = w * ellipsoid.albedo + (1.0f - w) * pixels[index];
                    }
                }
            }
        }

        return pixels;
    }


    // helper function for testing complete compositing pipeline
    std::vector<glm::vec3> renderSplatFrame(const std::vector<Ellipsoid>& ellipsoids, const CameraView& camera, SortOrder order, const glm::vec3& ambient_volume_color)
    {
        std::vector<ProjectedEllipsoid> projected_ellipsoids;
        projected_ellipsoids.reserve(ellipsoids.size());

        for (int i = 0; i < ellipsoids.size(); i++)
        {
            ProjectedEllipsoid projected_ellipsoid;
            if (projectEllipsoid(ellipsoids[i], camera, projected_ellipsoid))
            {
                projected_ellipsoids.push_back(projected_ellipsoid);
            }
        }
        
        sortProjectedEllipsoids(projected_ellipsoids, order);
        return compositeProjectedEllipsoids(projected_ellipsoids, camera, order, ambient_volume_color);
    }

} 