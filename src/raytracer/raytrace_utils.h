#ifndef RAYTRACE_UTILS_H
#define RAYTRACE_UTILS_H

#include <optional>
#include <vector>
#include <memory>
#include "utils/ray.h"
#include "utils/imagereader.h"
#include "utils/scenedata.h"

// Holding info we need to describe the line segment that
// comes as a result of light rays hitting a surface
struct IncidentLightInfo
{
    // unit vector from hit point toward light
    glm::vec3 direction;
    // strength of light at a particular hit point
    float attenuation;
    // how far away the light is
    float distance;
};

IncidentLightInfo get_incident_light_info_for(const SceneLightData &light, glm::vec3 hit_point);

// Used to get a point on an area light
// Adapted from: http://raytracerchallenge.com/bonus/area-light.html
glm::vec3 point_on_light(const SceneLightData &light, int u, int v, bool jitter);

// ANTI-ALIASING
std::unique_ptr<Image> downsample_image(const Image *image, float downsample_factor, bool use_gaussian = false);
#endif // RAYTRACE_UTILS_H
