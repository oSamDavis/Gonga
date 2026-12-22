#include "bvh.h"
#include "raytracer/raytracescene.h"
#include <algorithm>
#include <numeric>




void AABB::update_AABB_for(const glm::vec3& point) {

    // Has to be component wise
    // so we update each component as needed...
    vertex_min = glm::min(vertex_min, point);
    vertex_max = glm::max(vertex_max, point);
}


void AABB::update_AABB_for(const AABB& box) {
    // Update for the box's min and max ...
    update_AABB_for(box.vertex_min);
    update_AABB_for(box.vertex_max);
}

glm::vec3 AABB::get_centroid() const {
    return (vertex_min + vertex_max) /2.0f;
}


std::optional<float> AABB::get_t_for_ray(const Ray& ray) const {
// North star: Ray = P + td
// so t = Ray - P / dir
// With Ray in this case being our bound ...
// we gotta do this for each axis (x,y,z)
// and within  each axis we do this for each bound (axis_min, axis_max)

// so let's calculate t0s and t1s for x, y, z.
// 6 ts to choose from
auto get_t_for_axis = [](float bound, float origin, float direction) -> float {
    // t = (bound - origin) / direction
    // safe to divide by direction cause I checked in the caller
    // for potential of dir == 0(parallel case)
    return (bound - origin)/direction;
};

// TODO(oSamDavis): Talk about the importance of this
// Like how the ray direction can influence what we look at as t_min and t_max.
// only does swap if need be
auto potentially_swap_ts = [](float& t_min, float& t_max) {
    if(t_min > t_max) {
        float temp = t_min;
        t_min = t_max;
        t_max = temp;
    }
};


float inf  = std::numeric_limits<float>::infinity();
float neg_inf = -std::numeric_limits<float>::infinity();


float enter = neg_inf;
float exit = inf;


for(int i = 0; i < 3; ++i) {
    // Parallel line case, check if the ray is within bounds
    if(ray.dir[i] == 0) {
        // continue searching other axis if the position is within the
        // bounds of this axis, could be a hit somewhere else
        if (ray.pos[i] >= vertex_min[i] && ray.pos[i]<=vertex_max[i]){
            continue;
        }
        else {
            // if the position is not even within the bounds of the axis
            // quickly return no t.
            return std::nullopt;
        }
    }

    float t_min = get_t_for_axis(vertex_min[i], ray.pos[i] ,ray.dir[i]);
    float t_max = get_t_for_axis(vertex_max[i], ray.pos[i] ,ray.dir[i]);
    potentially_swap_ts(t_min, t_max);

    enter = std::max(enter, t_min);
    exit = std::min(exit, t_max);
}

// check and make sure the hit is within this box so return it
// TODO: add comments to why this is the condition
if(enter <= exit && exit >= 0) {
    return enter;
}

return std::nullopt;
}


BVH::BVH() {}


void BVH::construct(const std::vector<AABB>& objects_world_bounding_boxes) {
    // recursive helper for node construction
    // object_indices <= which objects are in this node.

    if(objects_world_bounding_boxes.empty()) {
        return;
    }

    std::vector<int> object_indices(objects_world_bounding_boxes.size());

    // iota is kinda cool
    std::iota(object_indices.begin(), object_indices.end(), 0);
    root = construct_node(objects_world_bounding_boxes, object_indices, 0);
}


std::unique_ptr<BVHNode> BVH::construct_node(const std::vector<AABB>& objects_world_bounding_boxes,
                                        std::vector<int> object_indices,
                                             int depth) {
    auto node = std::make_unique<BVHNode>();


    // A node's bounding box is the combo of all bounding boxes
    // in this node.
    for(const auto& index: object_indices) {
        node->bounding_box.update_AABB_for(objects_world_bounding_boxes[index]);
    }

    // leaf condition ...
    if(object_indices.size() == 1) {
        node->primitives_indices = object_indices;
        return node;
    }

    int axis = depth % 3;

    // sort indices based of centroids of alternating axis...
    std::sort(object_indices.begin(), object_indices.end(), [&objects_world_bounding_boxes, &axis](int a, int b){
        return objects_world_bounding_boxes[a].get_centroid()[axis] < objects_world_bounding_boxes[b].get_centroid()[axis];
    });

    auto mid = object_indices.begin() + object_indices.size()/2;
    std::vector<int> left_half(object_indices.begin(), mid);
    std::vector<int> right_half(mid, object_indices.end());

    node->left = construct_node(objects_world_bounding_boxes, left_half, depth+1);
    node->right = construct_node(objects_world_bounding_boxes, right_half, depth+1);

    return node;
}

std::optional<Hit> BVH::closest_hit(const Ray &ray,
                                    const std::vector<ObjectRenderData> &objects,
                                    float max_t) const
{
    return bvh_traverse(root.get(), ray, objects, max_t);
}

std::optional<Hit> BVH::bvh_traverse(const BVHNode *node,
                                const Ray &ray,
                                const std::vector<ObjectRenderData> &objects,
                                float closest_t) const
{

    // Null node, no hit obviously
    if (node == nullptr)
    {
        return std::nullopt;
    }

    // Check if the ray actually intersect's this node's bounding box...
    // also if it intersect's this box at a place(t) farther than what we've found
    // we don't need to even check it.
    std::optional<float> node_box_t = node->bounding_box.get_t_for_ray(ray);
    if (node_box_t == std::nullopt || node_box_t >= closest_t)
    {
        return std::nullopt;
    }

    // Leaf node, are node's that hold actual objects ...
    std::optional<Hit> hit = std::nullopt;
    if (node->is_leaf())
    {
        // it's a leaf and we know it intersect's the bounding box around this
        // object ...
        // So let's check the actual intersection with the object itself.
        // maybe assert that primitive_indices will of size 1 and just
        // check that one ...
        for (const auto &index : node->primitives_indices)
        {

            // Grab the object ...
            const auto &object = objects[index];

            // If the object has a definitive shape ...
            if (object.shape != nullptr)
            {
                // Intersect with the object to get a potential t
                auto object_t = intersect_object(ray, object);

                // If a t is gotten and that t is less than the closest_t we've seen in traversal...
                if (object_t.has_value() && object_t.value() < closest_t)
                {
                    // ... record a hit
                    hit = Hit{object_t.value(), &object};
                    // update the closest t we've seen,
                    closest_t = object_t.value();
                }
            }
        }

        return hit;
    }

    // Recurse to children to find possible better ts
    std::optional<Hit> left_hit = bvh_traverse(node->left.get(), ray, objects, closest_t);

    // Left child found a hit, update closest t accordingly...
    if (left_hit.has_value())
    {
        hit = left_hit;
        closest_t = left_hit.value().t;
    }

    std::optional<Hit> right_hit = bvh_traverse(node->right.get(), ray, objects, closest_t);

    // Right child found a hit, update closest t accordingly...
    if (right_hit.has_value())
    {
        hit = right_hit;
        closest_t = right_hit.value().t;
    }

    return hit;
}
