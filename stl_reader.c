#include <stdio.h>
#include <malloc.h>
#include <stdlib.h>
#include <unistd.h>
#include <stdint.h>
#include "types.h"
#define SCALE 10
typedef float float32_t;
extern ntriangoli;
triangle_t * stl_parse(int stlfd) {
    uint8_t * header = NULL;
    uint32_t tri_count = 0;

    read(stlfd, header = malloc(80), 80);
    read(stlfd, &tri_count, 4);
    ntriangoli = (int) tri_count;
    triangle_t * triangles = malloc(sizeof(double)*12 * (tri_count));

    vec3d_t * normal = malloc(sizeof(vec3d_t));
    vec3d_t * v1 = malloc(sizeof(vec3d_t));
    vec3d_t * v2 = malloc(sizeof(vec3d_t));
    vec3d_t * v3 = malloc(sizeof(vec3d_t));

    float normx;
    float normy;
    float normz;

    float v1x;
    float v1y;
    float v1z;

    float v2x;
    float v2y;
    float v2z;

    float v3x;
    float v3y;
    float v3z;
    uint16_t tmp;
    for(int i = 0; i < tri_count; i++) {
        read(stlfd, &normx, 4);
        read(stlfd, &normy, 4);
        read(stlfd, &normz, 4);

        read(stlfd, &v1x, 4);
        read(stlfd, &v1y, 4);
        read(stlfd, &v1z, 4);

        read(stlfd, &v2x, 4);
        read(stlfd, &v2y, 4);
        read(stlfd, &v2z, 4);

        read(stlfd, &v3x, 4);
        read(stlfd, &v3y, 4);
        read(stlfd, &v3z, 4);
        read(stlfd, &tmp, 2);
        //printf("v3.x %f\n", v3->x);
        triangles[i] = (triangle_t){(vec3d_t){v1x*SCALE + SCALE, v1y*SCALE + SCALE, v1z*SCALE + SCALE}, (vec3d_t){v2x*SCALE + SCALE, v2y*SCALE + SCALE, v2z*SCALE + SCALE}, (vec3d_t){v3x*SCALE + SCALE, v3y*SCALE + SCALE, v3z*SCALE + SCALE}, (vec3d_t){normx, normy, normz}};
        //triangles[i] = (triangle_t){{1,1,1},{2,2,2},{2,2,2},{1,1,1}};
        printf(" %f,%f,%f :: %f,%f,%f : %f,%f,%f : %f,%f,%f\n", normx, normy, normz, v1x*SCALE + SCALE, v1y*SCALE + SCALE, v1z*SCALE + SCALE, v2x*SCALE + SCALE, v2y*SCALE + SCALE, v2z*SCALE + SCALE, v3x*SCALE + SCALE, v3y*SCALE + SCALE, v3z*SCALE + SCALE);
    }
    printf("File info\n- Metadata: %s\n- Triangle count: %u\n", header, tri_count);
    //for (int i = 0; i < tri_count; i++) {
    //    printf("%f,%f,%f : %f,%f,%f : %f,%f,%f\n", v1x, v1y, v1z, v2x, v2y, v2z, v3x, v3y, v3z);
    //}
    return triangles;
}