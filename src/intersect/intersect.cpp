#include "intersect.h"
#include "raytracer/raytracescene.h"

std::optional<float> intersect_object(const Ray &ray, const ObjectRenderData &object)
{
    // Ray has to be transformed to object space because
    // it's difficult to apply a ray to a transformed object
    // since a transformation could change the shape of an object
    // hence will the implicit eqn useless sphere => ellipsoid ...
    Ray transformed_ray_to_object_space = Ray{object.inverse_ctm * ray.pos, object.inverse_ctm * ray.dir, ray.time};
    return object.shape->intersect(transformed_ray_to_object_space);
}

std::optional<Hit> vanilla_linear_object_traverse(const Ray &ray,
                                                  const std::vector<ObjectRenderData> &objects)
{
    std::optional<Hit> hit = std::nullopt;
    for (const auto &object : objects)
    {
        if (object.shape != nullptr)
        {
            std::optional<float> ray_t = intersect_object(ray, object);

            if (ray_t.has_value())
            {
                if (!hit.has_value() || ray_t.value() < hit->t)
                {
                    hit = Hit{ray_t.value(), &object};
                }
            }
        }
    }

    return hit;
}
