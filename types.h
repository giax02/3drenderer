/*  Vector 
*            z       y
*            |      /
*            |     /
*   vec3d.z->..........o vec3d
*            |   / . / .
*  vec3d.y---|->.  /   .
*            | / /     .
*            |/________._________x
*           O          ^vec3d.x
*/

typedef float coord_t;

typedef struct vec3d {
    coord_t x;
    coord_t y;
    coord_t z;
}vec3d_t;

struct triangle {
    vec3d_t a;
    vec3d_t b;
    vec3d_t c;
    vec3d_t normal;
};

/*a line, used for rays*/
/*a line is a set of points p : p = origin + l*direction*/
struct line {
    vec3d_t direction;
    vec3d_t origin;
};

/*a function defined sphere*/
struct sphere {
    vec3d_t center;
    double radius;
};



/*  Camera    ____________
             |\          /|
             | \   o   /  |
  Origin---->|_\___/__/___| ______________
              \ \ / /   /               /
               \\///                   / Focus distance
                o<--focus point_______/_
*/
struct camera {
    vec3d_t origin;
    double pitch; /*"physical" distance between each pixel*/
    double focus_distance;
};

//typedef struct vec3d vec3d_t;
typedef struct sphere sphere_t;
typedef struct line line_t;
typedef struct triangle triangle_t;