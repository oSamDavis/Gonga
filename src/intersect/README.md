# src/intersect

## Question folder is answering:

- What does a single Ray hit first?

## How it works:

- Transforms ray to object space via the inverse ctm
- Checks if there's a shape intersection
- Loops through all objects in the scene(`std::vector<ObjectRenderData>`)
  to find a ray's first/closest intersection. Only runs when
  acceleration is off. We'll search for an intersection point
  differently when acceleration is On. See `src/accel/bvh/`

## Decisions:

- Transforming Ray to object space:
  - Without transforming the ray, we'd have to think about transforming the params of the implicit shapes.
    It's complicated.(e.g sphere transforming to an ellipsoid)
  - So instead we transform the ray to object space and can use the implicit eqns to solve directly for intersection points.

![intersect img, ray intersecting object](intersect.png)
