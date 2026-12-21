#ifndef INTERSECT_H
#define INTERSECT_H

#include <optional>
#include <vector>
#include "utils/ray.h"

struct ObjectRenderData;

// Represents the hit for a ray, including the ray's t (point along the ray) 
// that was hit and the object that was hit.
struct Hit
{
    // the t value for this hit
    float t;
    // The pointer to the object corresponding to this hit.
    const ObjectRenderData *object;
};

// Gets a ray, transforms it to object space
// Then see if it intersects this object
// if it does, it returns t for the intersection
// if no intersection with this object returns nullopt.
std::optional<float> intersect_object(const Ray &ray, const ObjectRenderData &object);

std::optional<Hit> vanilla_linear_object_traverse(const Ray &ray,
                                                  const std::vector<ObjectRenderData> &objects);

#endif // INTERSECT_H
