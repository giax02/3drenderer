/*  3D STL (and spheres) renderer by giacomol02 aka giax02
*   Probably the worst implementation possible.
*   But it works.
*/

#include <SDL2/SDL.h>
#include <unistd.h>
#include <stdlib.h>
#include <stdio.h>
#include <curses.h>
#include <locale.h>
#include <string.h>
#include <math.h>
#include <fcntl.h>
#include "types.h"
#include <time.h>

#define TITLE "Simple 3d renderer - Giacomo Leandrini"
#define HEIGTH 480  /*for non terminal-rendered version which this version is not*/
#define WIDTH 640
#define SLEEP_MS 75
#define SLEEP_US SLEEP_MS*1000
#define CAMERA_X_ORIGIN 0
#define CAMERA_Y_ORIGIN 0
#define CAMERA_Z_ORIGIN 0

/*uncomment next line for temrinal ascii rendering :)*/
//#define TERMINAL_MODE_TOO

/*char greyscale*/
char intensity[] = "$@B%8&WM#*oahkbdpqwmZO0QLCJUYXzcvunxrjft/\\|()1{}[]?-_+~<>i!lI;:,\"^`'.";

/*distance between every pixel thus between every ray casted if in ortho mode*/
float pixel_pitch = 0.2;

/*for the wiggly shading*/
int dynamic_shade_intensity = 1;

/*distance between rays focus and screen*/
int focus_distance = 10; /*absolute value*/



/*defining one arbitrary sphere to draw*/
    const vec3d_t centro_sfera = {30, 30, 30};
    sphere_t sfera1 = {centro_sfera, 25};

triangle_t * stl_parse(int);

/*dot product*/
static double dot (vec3d_t a, vec3d_t b) {
    return (a.x * b.x) + (a.y * b.y) + (a.z * b.z);
}

/*vector product*/
static vec3d_t vec (vec3d_t a, vec3d_t b) {
    vec3d_t res;
    res.x = (a.y*b.z) - (a.z*b.y);
    res.y = (a.z*b.x) - (a.x*b.z);
    res.z = (a.x*b.y) - (a.y*b.x);
    return res;
}



/*writes the buffer onto the stdscr (the actual screen)*/
void print_buffer (WINDOW * buf) {
    overwrite(buf, stdscr);
    refresh();
}   

/*maps a number from range into another*/
static double map (double val, double valmin, double valmax, double outmin, double outmax) {
    val = (val * (outmax - outmin) / (valmax - valmin)) + ((((outmax - outmin) / 2) + (outmin)) - (((valmax - valmin) / 2) + valmin));
    return val;
}

/*it return the character corresponding to val intensity but with a random shift of +- DYN_SHADE_INTENSITY for a realistic effect*/
char draw_pixel (int intensity_value) {
    int tmp = intensity_value + ((int)(((float)rand() / (float)RAND_MAX) * dynamic_shade_intensity));
    if (tmp < 0) tmp = 0; /*clip the oscillation at 0*/
    else if (tmp > strlen(intensity)) tmp = strlen(intensity); /*clip the oscillation at max*/
    return intensity[tmp];
}

/*Renders a diagonal shade throughout the whole screen*/
//@param buf window struct buffer
//@param columns in window, use getmaxx();
//@param rows in window, use getmaxy();
void render_diagonal_shade (WINDOW * buf, int maxx, int maxy) {
    for (int i = 0; i < maxx; i++)
        for (int j = 0; j < maxy; j++) {
            mvwaddch(buf, j, i, draw_pixel((int)(((double)(j+i) / (double)(maxx + maxy)) * (double)strlen(intensity))));
        }
        return;
}

/*vector subtraction*/
static vec3d_t sub (vec3d_t a, vec3d_t b) {
    vec3d_t res;
    res.x = a.x - b.x;
    res.y = a.y - b.y;
    res.z = a.z - b.z;
    return res;
}

static vec3d_t scalar_mult (vec3d_t a, float b) {
    vec3d_t res;
    res.x = a.x * b;
    res.y = a.y * b;
    res.z = a.z * b;
    return res;
}


static vec3d_t sum (vec3d_t a, vec3d_t b) {
    vec3d_t res;
    res.x = a.x + b.x;
    res.y = a.y + b.y;
    res.z = a.z + b.z;
    return res;
}
/*norm of a vector (the length, in 3d)*/
float norm (vec3d_t a) {
    return (float) sqrt(pow(a.x, 2) + pow(a.y, 2) + pow(a.z, 2));
}

/*Line-sphere intersection calculator*/
/*Source for the formulas: https://en.wikipedia.org/wiki/Line%E2%80%93sphere_intersection*/
int is_sphere_line_intersection (sphere_t sph, line_t lin, vec3d_t * intersection) {
    vec3d_t u, o_minus_c;
    u = lin.direction;
    o_minus_c = sub(lin.origin, sph.center);
    double a = pow(dot(u,o_minus_c), 2);
    double b = pow(norm(o_minus_c), 2) - pow(sph.radius, 2);
    if((a - b) >= 0) { /*means there is at least an intersection*/ 
        intersection->x = lin.origin.x; //DA CAMBIAREEEEEEEEEEEEEEEEEEEEEEEEEEEEEEEEEEEEEEEEEEEEEEEE VALE SOLO PER ORTHO
        intersection->y = -dot(u,o_minus_c) - sqrt(a - b); /*the minus sign before sqrt means select the nearest intersection*/
        intersection->z = lin.origin.z;
        return 1;
    }
    return 0;
}


/*vector normalization*/
static vec3d_t normalize (vec3d_t vec) {
    vec3d_t res;
    double norm_val = sqrt(pow(vec.x, 2) + pow(vec.y, 2) + pow(vec.z, 2));
    res.x = (vec.x) / norm_val;
    res.y = (vec.y) / norm_val;
    res.z = (vec.z) / norm_val;
    return res;
}

/*sphere renderer, orthogonal rays*/
void terminal_render_sphere_ortho (WINDOW * buf, int maxx, int maxy, sphere_t sfera) {
    vec3d_t intersection, shading_normal;
    vec3d_t light = {(-1), 1, 1};
    for (int i = 0; i < maxx; i++) /*x coordinate*/
        for (int j = 0; j < maxy; j++) {    /*y coordinte*/
            line_t ray = {{0, 1, 0},{(i * pixel_pitch) + pixel_pitch/2, 0, (j * pixel_pitch * 2) + pixel_pitch}}; /*defining the ray to be casted*/
            if (is_sphere_line_intersection(sfera, ray, &intersection)) {  /*does it intersect the sphere?*/
                shading_normal = sub(intersection, sfera.center);  /*how much is it illuminated?*/
                mvwaddch(buf, j, i, draw_pixel(map( dot(shading_normal, light), 0, norm(shading_normal)*norm(light), 0, strlen(intensity))));
            }
        }
    return;
}



/*line-triangle intersection calculator, made completely from scratch. I came up myself with this implementation*/
/*Source for the formulas: https://en.wikipedia.org/wiki/Line%E2%80%93plane_intersection*/
int is_triangle_line_intersection (triangle_t triangle, line_t line) {
    /*plane can be expressed by only a point on the plane and the normal, both we can fetch from the triangle :)*/
    
    /*PROBLEMA: IL LATO A-C DEVE ESSERE IL LATO PIU LUNGO DEL TRIANGOLO*/

    /*computing line - trinagle plane intersection*/
    vec3d_t plane_point = triangle.a;
    vec3d_t plane_normal = triangle.normal;
    double distance, b;
    vec3d_t intersection;

    /*A - plane and line intersect?*/
    if ((b = dot(line.direction, plane_normal)) != 0) {
        distance = dot(sub(plane_point, line.origin), plane_normal) / b;
        vec3d_t intersection = sum(line.origin, scalar_mult(line.direction, distance)); 
        /*A - yes*/

        /*intersection is inside triangle?*/
        /*v,u ortho base for the triangle*/
        vec3d_t v = normalize(sub(triangle.c, triangle.a));
        vec3d_t u = normalize(vec(v, triangle.normal));

        /*ok so now we have a orthogonal base for the triangle with origin in A point*/
        /*formed by v' and u' versors. We can check if the point lies inside the trinagle if his u coordinate is lower than the line function given by B-A and C-B */
        /*now, at v = B-A dot v' the upper bound function changes from rising to falling*/
        vec3d_t a = sub(intersection, triangle.a);
        double intersection_v = dot(a, v);
        double intersection_u = dot(a, u);

        double change_v = dot(v, sub(triangle.b, triangle.a));

        if (intersection_v > 0 && intersection_v < change_v) {
            vec3d_t tmp = sub(triangle.b, triangle.a);
            double B_u = dot(tmp, u);
            double B_v = dot(tmp, v);
            double C_v = dot(sub(triangle.c, triangle.a), v);
            if (intersection_u > 0 && intersection_u < ((B_u / B_v) * intersection_v) )
                return 1;   /*line and triangle intersect*/
        }
        if (intersection_v >= change_v && intersection_v < norm(sub(triangle.c, triangle.a))){
            vec3d_t tmp = sub(triangle.b, triangle.a);
            double B_u = dot(tmp, u);
            double B_v = dot(tmp, v);
            double C_v = dot(sub(triangle.c, triangle.a), v);
            if (intersection_u > 0 && intersection_u < ((-(B_u / (C_v - B_v)) * intersection_v)+ B_u + (B_u / (C_v - B_v))*B_v ) ) {
                return 1;
            }   
        }
    }
    /*A - no*/
    return 0;
}

void error (char *msg) {
    perror(msg);
    exit(1);
}

void ncurses_init (void) {
    setlocale(LC_ALL, "");
    initscr();
    cbreak();
    noecho();
}

void render_sphere_ortho (sphere_t sfera, SDL_Texture * tex) {

    void *pixels;
    int pitch;
    SDL_LockTexture(tex, NULL, &pixels, &pitch);
    printf("locked texture\n");
    vec3d_t intersection, shading_normal;
    vec3d_t light = {1, -1, -1};
    Uint32 *buf = (Uint32*)pixels;
    for (int x = 0; x < 400; x++) /*x coordinate*/
        for (int y = 0; y < 300; y++) {    /*y coordinate*/
            line_t ray = {{0, 1, 0},{(x * pixel_pitch) + pixel_pitch/2, 0, (y * pixel_pitch) + pixel_pitch}}; /*defining the ray to be casted*/
            if (is_sphere_line_intersection(sfera, ray, &intersection)) {  /*does it intersect the sphere?*/
                shading_normal = sub(intersection, sfera.center);  /*how much is it illuminated?*/
                uint8_t shade = (double) map( dot(shading_normal, light), -(norm(shading_normal)*norm(light)), norm(shading_normal)*norm(light), 0,256);
                buf[y * (pitch/4) + x] = 0xFF000000 + (uint8_t)shade + ((uint8_t)shade << 8) + ((uint8_t)shade << 16);
            }
        }
    
    SDL_UnlockTexture(tex);
    printf("unlocked texture\n");
    return;
}

void render_triangles (triangle_t * triangle, int ntriangoli, SDL_Texture * tex) {

    void *pixels;
    int pitch;
    SDL_LockTexture(tex, NULL, &pixels, &pitch);

    vec3d_t light = {-1, 0, 0};
    uint32_t *buf = (uint32_t*)pixels;
    int i = 0;
    /*
    while (i < ((HEIGTH * pitch))) {
        ((uint8_t *)buf)[i    ] = 0xE0;
        ((uint8_t *)buf)[i + 1] = 0xd3; //G
        ((uint8_t *)buf)[i + 2] = 0xb7; //R
        ((uint8_t *)buf)[i + 3] = 0xdc; //B
        i += 4;
    }*/
    for(int i = 0; i < ntriangoli; i++) {
        for (int x = 0; x < WIDTH; x++) {   /*x coordinate*/
            for (int y = 0; y < HEIGTH; y++) {    /*y coordinate*/
                line_t ray = {{0, 1, 0}, {(x * pixel_pitch), 0, (y * pixel_pitch)}}; /*defining the ray to be casted*/
                if (is_triangle_line_intersection(triangle[i], ray)) {  /*does it intersect the sphere?*/
                    uint8_t shade = (double) map(dot(triangle[i].normal, light), -(norm(triangle[i].normal)*norm(light)), norm(triangle[i].normal)*norm(light), 0, 255);
                    buf[(HEIGTH - y) * (pitch/4) + x] = 0xFF000000 | (((uint8_t) shade) << 16) | (((uint8_t) shade) << 8) | ((uint8_t) shade);
                }
            }
        }
    }
    SDL_UnlockTexture(tex);
    return;
}

void render_triangle (triangle_t triangle, SDL_Texture * tex) {

    void *pixels;
    int pitch;
    SDL_LockTexture(tex, NULL, &pixels, &pitch);

    vec3d_t light = {-1, 0, 0};
    uint32_t *buf = (uint32_t*)pixels;
    int i = 0;
    /*
    while (i < ((HEIGTH * pitch))) {
        ((uint8_t *)buf)[i    ] = 0xE0;
        ((uint8_t *)buf)[i + 1] = 0xd3; //G
        ((uint8_t *)buf)[i + 2] = 0xb7; //R
        ((uint8_t *)buf)[i + 3] = 0xdc; //B
        i += 4;
    }*/
    for (int x = 0; x < WIDTH; x++) /*x coordinate*/
        for (int y = 0; y < HEIGTH; y++) {    /*y coordinate*/
            line_t ray = {{0, 1, 0}, {(x * pixel_pitch), 0, (y * pixel_pitch)}}; /*defining the ray to be casted*/
            if (is_triangle_line_intersection(triangle, ray)) {  /*does it intersect the sphere?*/
                uint8_t shade = (double) map(dot(triangle.normal, light), -(norm(triangle.normal)*norm(light)), norm(triangle.normal)*norm(light), 0, 255);
                buf[(HEIGTH - y) * (pitch/4) + x] = 0xFF000000 | (((uint8_t) shade) << 16) | (((uint8_t) shade) << 8) | ((uint8_t) shade);
            }
        }
    SDL_UnlockTexture(tex);
    return;
}

void draw_axis_ticks (SDL_Renderer * ren) {
    int x = 0;
    int ticklen = (int)(10/pixel_pitch);
    while (x < WIDTH) {
        SDL_RenderDrawLine(ren, x, HEIGTH,x, HEIGTH-ticklen);
        x+= ticklen;
    }
    int y = HEIGTH - 1;
    while (y > 0) {
        SDL_RenderDrawLine(ren, 0, y,ticklen, y);
        y-= ticklen;
    }
}
triangle_t * triangoli;
int ntriangoli;
/*pixel intesity map*/
int main (int argc, char *argv[]) {

    /*printing stdout title*/
    printf("%s\n", TITLE);
    
    int fd = open("scimmiared.stl", O_RDWR);
    triangoli = stl_parse(fd);
    #ifdef TERMINAL_MODE_TOO
     if (argc  <= 1) {
        printf("Usage: 3drenderer dynamic_shade_intensity\n");
        return 1;
    }
    dynamic_shade_intensity = atoi(argv[1]);

    /*setting a not random seed but its fine since its just used for aesthetic purposes*/
    srand(238273);

    /*ncurses init*/
    ncurses_init();
    clear();
    refresh();
    WINDOW * buf_scr = newwin(getmaxy(stdscr), getmaxx(stdscr), 0, 0);
    #endif
    
    char str[] = "test";

    SDL_Init(SDL_INIT_VIDEO);
    SDL_Window *win = SDL_CreateWindow("raycaster di giacomol02",
    SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED,
    WIDTH, HEIGTH, 0);
    SDL_Renderer *ren = SDL_CreateRenderer(win, -1, 0);

    SDL_Texture *tex = SDL_CreateTexture(ren,
    SDL_PIXELFORMAT_ARGB8888,
    SDL_TEXTUREACCESS_STREAMING,
    WIDTH, HEIGTH);

    int running = 1;
    SDL_Event e;

    vec3d_t a = {70, 0, 35};
    vec3d_t b = {0, 0, 30};
    vec3d_t c = {0, 0, 0};
    vec3d_t norm = normalize(vec(sub(b, a), sub(c, a)));
    triangle_t triangle_1 = {a, b, c, norm};
    a = (vec3d_t){20, 0, 40};
    b = (vec3d_t){60, 0, 50};
    c = (vec3d_t){5, 0, 5};
    norm = normalize(vec(sub(b, a), sub(c, a)));
    triangle_t triangle_2 = {a, b, c, norm};

    while (running) {

        while (SDL_PollEvent(&e)) {
            if (e.type == SDL_QUIT) running = 0;
        }

        //triangle_1.a.x += 0.5;
        //triangle_1.normal = normalize(vec(sub(b, a), sub(c, a)));

        double angle_step = M_PI / 180 ;
        /*
        triangle_1.a.x = triangle_1.a.x * cos(angle_step) - triangle_1.a.y * sin(angle_step);
        triangle_1.a.y = triangle_1.a.x * sin(angle_step) + triangle_1.a.y * cos(angle_step);

        triangle_1.b.x = triangle_1.b.x * cos(angle_step) - triangle_1.b.y * sin(angle_step);
        triangle_1.b.y = triangle_1.b.x * sin(angle_step) + triangle_1.b.y * cos(angle_step);

        triangle_1.c.x = triangle_1.c.x * cos(angle_step) - triangle_1.c.y * sin(angle_step);
        triangle_1.c.y = triangle_1.c.x * sin(angle_step) + triangle_1.c.y * cos(angle_step);

        triangle_1.normal = vec(sub(triangle_1.b, triangle_1.a), sub(triangle_1.c,triangle_1.a));
        */
       time_t oldt = time(NULL);
        render_triangles(triangoli, ntriangoli, tex);
        printf("render finished\n");
        time_t delta = time(NULL) - oldt; //test
        printf("rendered in: %lds, average time per triangle: %f, target 30fps time: %f, ratio: %.0f\n", delta, (float) delta/ntriangoli, (float)1/30/ntriangoli, (float)delta*30);

        //printf("triangles passed by stl_parse function\n");
        //for(int i = 0; i < ntriangoli; i++) {
        //   render_triangle(triangoli[i], tex);
        //    printf("rendered triangle %d\n", i);
        //    //printf(" %f,%f,%f :: %f,%f,%f : %f,%f,%f : %f,%f,%f\n", triangoli[i].normal.x, triangoli[i].normal.y, triangoli[i].normal.z, triangoli[i].a.x, triangoli[i].a.y, triangoli[i].a.z, triangoli[i].b.x, triangoli[i].b.y, triangoli[i].b.z, triangoli[i].c.x, triangoli[i].c.y, triangoli[i].c.z);
        //}
        //render_triangle(triangle_1, tex);
        //render_triangle(triangle_2, tex);
        //render_sphere_ortho(sfera1, tex);
        SDL_RenderClear(ren);
        SDL_RenderCopy(ren, tex, NULL, NULL);
        draw_axis_ticks(ren);
        SDL_RenderPresent(ren);

        //usleep(1000);

        /*terminal rendering stuff*/
        #ifdef TERMINAL_MODE_TOO
        terminal_srender_sphere_ortho(buf_scr, getmaxx(stdscr), getmaxy(stdscr), sfera1);
        print_buffer(buf_scr);
        usleep(SLEEP_US);
        #endif
    }

    SDL_DestroyTexture(tex);
    SDL_DestroyRenderer(ren);
    SDL_DestroyWindow(win);
    SDL_Quit();

    endwin();
    return 0;
}