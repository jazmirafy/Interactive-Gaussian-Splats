#include "DepthSortingAndTransparency.h"

#include <algorithm>
#include <cmath>

namespace DSAT
{
    float small_epsilon = 1e-6f;

    // note: project ellipsoid fuction should be replaced by person 1 code
    // AI was used on this function to expedite testing before combining work
    // this function can largely be ignored as it is not what i am implementing. it may be helpful to see how camera and ellipsoid data are calculated for use in this script however 
    bool projectEllipsoid(const Ellipsoid& ellipsoid, const CameraView& camera, ProjectedEllipsoid& outProjected)
    {
        // cull ellipsoids that are not within the screen space. this behavior can be replaced by person 4's code
        // error checking for camera parameters. may be handled elsewhere and may be removable
        if (camera.view_width <= 0 || camera.view_height <= 0 || camera.vertical_fov_radians <= 1e-5f || camera.vertical_fov_radians >= glm::pi<float>())
        {
            return false;
        }
        
        const glm::mat3 viewMat3 = glm::mat3(camera.view);
        const float sx = glm::length(viewMat3[0]);
        const float sy = glm::length(viewMat3[1]);
        const float sz = glm::length(viewMat3[2]);

        if (sx <= small_epsilon || sy <= small_epsilon || sz <= small_epsilon)
        {
            return false;
        }

        // ASSUME THIS IS A RIGHT HANDED VIEW MATRIX!!!!! also assume we are looking down -z 
        // note: matrix should be modified here if the above is not true for the rest of the pipeline
        const glm::vec3 view_pos = glm::vec3(camera.view * glm::vec4(ellipsoid.position, 1.0f));
        const float depth = -view_pos.z;
        // only concerned with basic culling for now.
        if (depth <= camera.near)
        {
            return false;
        }

        // end of person 4 code for compositing

        

        // below section is vibe coded and planned to be replaced by person 1 code
        // temporary section is here to visualize splats in test cases
        const float fy = 0.5f * camera.view_height / std::tan(0.5f * camera.vertical_fov_radians);
        const float fx = fy * (camera.view_width / camera.view_height);

        // Build 3D covariance Sigma = R * S * S^T * R^T
        const glm::mat3 rot = glm::mat3_cast(glm::normalize(ellipsoid.orientation));
        glm::mat3 scaleMat(0.0f);
        scaleMat[0][0] = ellipsoid.radii.x;
        scaleMat[1][1] = ellipsoid.radii.y;
        scaleMat[2][2] = ellipsoid.radii.z;

        const glm::mat3 rs = rot * scaleMat;
        const glm::mat3 cov3D = rs * glm::transpose(rs);

        // Perspective projection Jacobian evaluated at view_pos
        const float z = view_pos.z;
        const float z2 = z * z;
        if (z2 <= small_epsilon * small_epsilon) {
            return false;
        }

        // assign depth irrespective of z sign
        glm::mat3 jacobian(0.0f);
        jacobian[0][0] = fx / std::abs(z);
        jacobian[1][1] = -fy / std::abs(z); // project compatability sign change
        jacobian[2][0] = (fx * view_pos.x) / z2;
        jacobian[2][1] = (fy * view_pos.y) / z2;

        const glm::mat3 viewRot(
            viewMat3[0] / sx,
            viewMat3[1] / sy,
            viewMat3[2] / sz
        );
        const glm::mat3 projTransform = jacobian * viewRot;
        const glm::mat3 cov2D_3x3 = projTransform * cov3D * glm::transpose(projTransform);

        // 2D pixel covariance with small low-pass filter to avoid aliasing on tiny splats
        glm::mat2 cov2D(
            cov2D_3x3[0][0] + 0.3f, cov2D_3x3[1][0],
            cov2D_3x3[0][1], cov2D_3x3[1][1] + 0.3f
        );

        const float det = glm::determinant(cov2D);
        if (det <= small_epsilon * small_epsilon) {
            return false;
        }

        const float trace = cov2D[0][0] + cov2D[1][1];
        const float halfTrace = 0.5f * trace;
        const float disc = std::sqrt(std::max(0.0f, halfTrace * halfTrace - det));
        const float lambdaMax = std::max(small_epsilon, halfTrace + disc);
        const float radiusPx = 3.0f * std::sqrt(lambdaMax);

        const float u = fx * (view_pos.x / std::abs(z)) + 0.5f * camera.view_width;
		const float v = -fy * (view_pos.y / std::abs(z)) + 0.5f * camera.view_height; // project compatability sign change

        const glm::vec2 minBound = glm::max(glm::vec2(0.0f), glm::vec2(u, v) - glm::vec2(radiusPx));
        const glm::vec2 maxBound = glm::min(glm::vec2(camera.view_width - 1.0f, camera.view_height - 1.0f), glm::vec2(u, v) + glm::vec2(radiusPx));

        if (minBound.x > maxBound.x || minBound.y > maxBound.y) {
            return false;
        }
        outProjected.view_depth = depth;
        outProjected.center_pixel = glm::vec2(u, v);
        outProjected.inverse_covariance = glm::inverse(cov2D);
        outProjected.aabb_pixel_min = minBound;
        outProjected.aabb_pixel_max = maxBound;
        outProjected.albedo = ellipsoid.albedo;
        outProjected.alpha = ellipsoid.alpha;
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


	// temporary function for testing the depth sorting and compositing functions
    // note that some test cases do not call this function so they can check the validity of depth sorting and compositing independantly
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


        // these functions can be added to the current renderering pipeline!!!! check the readme for implementation info
        sortProjectedEllipsoids(projected_ellipsoids, order);
        return compositeProjectedEllipsoids(projected_ellipsoids, camera, order, ambient_volume_color);
    }

} 