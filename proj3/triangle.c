#ifdef __APPLE__  // include Mac OS verions of headers
#include <OpenGL/OpenGL.h>
#include <GLUT/glut.h>
#else             // non-Mac OS operating systems
#include <GL/glew.h>
#include <GL/freeglut.h>
#include <GL/freeglut_ext.h>
#endif            // __APPLE__

#include <stdio.h>
#include <stdlib.h>
#include <math.h>
#include "initShader.h"
#include "myLib.h"
#include "stl.h"
#include <time.h>
#define ROUNDNESS 20
#define SIZE (float)0.5
#define PI 3.14159265359
#define NUM_LIGHTS 5
#define BULB 4
int num_vertices;    // The number of vertices
int first_index;     // The first index to draw
int stl_index;
float left = -.5; 
float right = .5;
float bottom = -.5;
float top = .5;
float near = -3;
float far = -1000;

GLuint ctm_location; // The index of the uniform variable named ctm
// ALWAYS initialize a transformation matrix to the identity matrix
mat4 ctm = {{1, 0, 0, 0}, {0, 1, 0, 0}, {0, 0, 1, 0}, {0, 0, 0, 1}};
mat4 idty = {{1, 0, 0, 0}, {0, 1, 0, 0}, {0, 0, 1, 0}, {0, 0, 0, 1}};

vec4 vrp = {10, 8, 10, 1};
vec4 vpn = {10, 8, 10, 0};
vec4 vup = {0, 1, 0, 0};
mat4 proj = {
    {1, 0, 0, 0},
    {0, 1, 0, 0},
    {0, 0, 1, 0},
    {0, 0, 0, 1}
};

mat4 model_view;
GLuint model_view_location;
GLuint projection_location;

typedef struct {
    vec4 reflect_ambient;
    vec4 reflect_diffuse;
    vec4 reflect_specular;
    float shininess;
} material;

// enum trick from l_s_03 
typedef enum {
    LEFT_WALL, RIGHT_WALL, FLOOR, TABLE, LEFT_CHAIR, RIGHT_CHAIR, LIGHT_BULB, BALL,
    NUM_OBJECTS
} object_name;

// ball
int   ball_moving = 0;                 
vec4  ball_position = {0, 0, 0, 1};
vec4  ball_direction = {0, 0, 0, 0};   
float ball_speed = 0.05;               

material materials[NUM_OBJECTS] = {
    /* LEFT_WALL   */ {{0.79, 0.70, 0.53, 1.0}, {0.79, 0.70, 0.53, 1.0}, {0.0, 0.0, 0.0, 1.0},   1.0},
    /* RIGHT_WALL  */ {{0.79, 0.70, 0.53, 1.0}, {0.79, 0.70, 0.53, 1.0}, {0.0, 0.0, 0.0, 1.0},   1.0},
    /* FLOOR       */ {{0.76, 0.78, 0.80, 1.0}, {0.76, 0.78, 0.80, 1.0}, {0.0, 0.0, 0.0, 1.0},   1.0},
    /* TABLE       */ {{0.0,  1.0,  0.0,  1.0}, {0.0,  1.0,  0.0,  1.0}, {1.0, 1.0, 1.0, 1.0}, 500.0},
    /* LEFT_CHAIR  */ {{0.0,  0.0,  1.0,  1.0}, {0.0,  0.0,  1.0,  1.0}, {1.0, 1.0, 1.0, 1.0}, 100.0},
    /* RIGHT_CHAIR */ {{0.0,  0.0,  1.0,  1.0}, {0.0,  0.0,  1.0,  1.0}, {1.0, 1.0, 0.0, 1.0}, 100.0},
    /* LIGHT_BULB  */ {{1.0,  0.45, 0.09, 1.0}, {1.0,  0.45, 0.09, 1.0}, {1.0, 1.0, 1.0, 1.0}, 100.0},
    /* BALL        */ {{1.0,  0.0,  0.0,  1.0}, {1.0,  0.0,  0.0,  1.0}, {1.0, 1.0, 1.0, 1.0}, 100.0},
};

int left_wall_index;
int right_wall_index;
int floor_index;
int table_index;
int left_chair_index;
int right_chair_index;
int light_bulb_index;
int ball_index;

int obj_start[NUM_OBJECTS];
int obj_count[NUM_OBJECTS];

vec4 bulb_start = {0.5, 1.4, 0.5, 1};


vec4 light_position[NUM_LIGHTS] = {{1, 3, 1, 1}, {3, 3, 1, 1}, {1, 3, 3, 1}, {3, 3, 3, 1}, {0.5, 1.4, 0.5, 1}};                     
vec4 light_ambient[NUM_LIGHTS]  = {{0.3, 0.3, 0.3, 1}, {0.3, 0.3, 0.3, 1}, {0.3, 0.3, 0.3, 1}, {0.3, 0.3, 0.3, 1}, {0.25, 0.11, 0.02, 1}};                  
vec4 light_diffuse[NUM_LIGHTS]  = {{1, 1, 1, 1}, {1, 1, 1, 1}, {1, 1, 1, 1}, {1, 1, 1, 1}, {1.0, 0.45, 0.09, 1}};                   
vec4 light_specular[NUM_LIGHTS] = {{1, 1, 1, 1}, {1, 1, 1, 1}, {1, 1, 1, 1}, {1, 1, 1, 1}, {1.0, 0.45, 0.09, 1}};
int  light_on[NUM_LIGHTS]       = {1, 1, 1, 1, 0};                          

// flashlight 
int   flashlight_on = 0;
vec4  flashlight_direction = {0, 0, -1, 0};   
float flashlight_exponent  = 1000;            // higher = more narrow
vec4  flashlight_diffuse   = {1, 1, 1, 1};
vec4  flashlight_specular  = {1, 1, 1, 1};
int   right_button_down = 0;

GLfloat attenuation_constant  = 0.25;
GLfloat attenuation_linear    = 0.0;
GLfloat attenuation_quadratic = 1.0;

GLfloat ambient_scale  = 0.3;
GLfloat diffuse_scale  = 0.75;
GLfloat specular_scale = 1.0;

// toggles
int ambient_on  = 1;
int diffuse_on  = 1;
int specular_on = 1;

GLuint ambient_product_location;
GLuint diffuse_product_location;
GLuint specular_product_location;
GLuint light_position_location;
GLuint light_on_location;
GLuint is_shadow_location;
GLuint shininess_location;
GLuint attenuation_constant_location;
GLuint attenuation_linear_location;
GLuint attenuation_quadratic_location;
// flashlight
GLuint flashlight_on_location;
GLuint flashlight_direction_location; 
GLuint flashlight_exponent_location;
GLuint flash_diffuse_product_location; 

GLfloat degree = 0.0;     // The current degree
int is_animating = 0;     // Whether the program is currently animating


//func declarations
void set_flashlight(int x, int y);
void throw_ball(int x, int y);

int add_square(vec4 *positions, vec4 *normals, int idx, vec4 A, vec4 B, vec4 C, vec4 D) {    // normal
    vec4 N = v4_norm(v4_cross(v4_sub(B, A), v4_sub(C, A)));

    // triangle 1
    positions[idx] = A; normals[idx++] = N;
    positions[idx] = B; normals[idx++] = N;
    positions[idx] = C; normals[idx++] = N;
    // triangle 2
    positions[idx] = A; normals[idx++] = N;
    positions[idx] = C; normals[idx++] = N;
    positions[idx] = D; normals[idx++] = N;

    return idx;
}

int add_sphere(vec4 *positions, vec4 *normals, int idx, vec4 center, float radius) {  
    float step = 360.0f / ROUNDNESS;
    vec4 start = {0, 0, radius, 1};
    mat4 T = mat_translate(center.x, center.y, center.z);

    // top half
    for (int j = 0; j < (ROUNDNESS/4); j++) {
        for (int i = 0; i < ROUNDNESS; i++) {
            vec4 A = mat_v4_mul(mat_mul(mat_rot_y(i*step),     mat_rot_x(j*-step)),     start);
            vec4 B = mat_v4_mul(mat_mul(mat_rot_y((i+1)*step), mat_rot_x((j)*-step)),   start);
            vec4 C = mat_v4_mul(mat_mul(mat_rot_y(i*step),     mat_rot_x((j+1)*-step)), start);
            vec4 D = mat_v4_mul(mat_mul(mat_rot_y((i+1)*step), mat_rot_x((j+1)*-step)), start);

            vec4 nA = v4_norm((vec4){A.x, A.y, A.z, 0});
            vec4 nB = v4_norm((vec4){B.x, B.y, B.z, 0});
            vec4 nC = v4_norm((vec4){C.x, C.y, C.z, 0});
            vec4 nD = v4_norm((vec4){D.x, D.y, D.z, 0});

            positions[idx] = mat_v4_mul(T, A); normals[idx++] = nA;
            positions[idx] = mat_v4_mul(T, B); normals[idx++] = nB;
            positions[idx] = mat_v4_mul(T, C); normals[idx++] = nC;
            positions[idx] = mat_v4_mul(T, B); normals[idx++] = nB;
            positions[idx] = mat_v4_mul(T, D); normals[idx++] = nD;
            positions[idx] = mat_v4_mul(T, C); normals[idx++] = nC;
        }
    }

    // bottom half
    for (int j = 0; j < (ROUNDNESS/4); j++) {
        for (int i = 0; i < ROUNDNESS; i++) {
            vec4 A = mat_v4_mul(mat_mul(mat_rot_y(i*-step),     mat_rot_x(j*step)),     start);
            vec4 B = mat_v4_mul(mat_mul(mat_rot_y((i+1)*-step), mat_rot_x((j)*step)),   start);
            vec4 C = mat_v4_mul(mat_mul(mat_rot_y(i*-step),     mat_rot_x((j+1)*step)), start);
            vec4 D = mat_v4_mul(mat_mul(mat_rot_y((i+1)*-step), mat_rot_x((j+1)*step)), start);

            vec4 nA = v4_norm((vec4){A.x, A.y, A.z, 0});
            vec4 nB = v4_norm((vec4){B.x, B.y, B.z, 0});
            vec4 nC = v4_norm((vec4){C.x, C.y, C.z, 0});
            vec4 nD = v4_norm((vec4){D.x, D.y, D.z, 0});

            positions[idx] = mat_v4_mul(T, A); normals[idx++] = nA;
            positions[idx] = mat_v4_mul(T, B); normals[idx++] = nB;
            positions[idx] = mat_v4_mul(T, C); normals[idx++] = nC;
            positions[idx] = mat_v4_mul(T, B); normals[idx++] = nB;
            positions[idx] = mat_v4_mul(T, D); normals[idx++] = nD;
            positions[idx] = mat_v4_mul(T, C); normals[idx++] = nC;
        }
    }

    return idx;
}

void init(void) {
    num_vertices = 1500000;
    float max, s;  
    vec4* colors = (vec4*) malloc(sizeof(vec4) * num_vertices);
    vec4* positions = (vec4*) malloc(sizeof(vec4) * num_vertices); 
    vec4* normals = (vec4*) malloc(sizeof(vec4) * num_vertices); 
    srand((unsigned)time(NULL));   /* seed once */
    
    int idx = 0;
    // left wall
    idx = add_square(positions, normals, idx, (vec4){0,0,4,1}, (vec4){0,0,0,1}, (vec4){0,3,0,1}, (vec4){0,3,4,1});
    left_wall_index = idx;
 
    // right wall
    idx = add_square(positions, normals, idx, (vec4){0,0,0,1}, (vec4){4,0,0,1}, (vec4){4,3,0,1}, (vec4){0,3,0,1});
    right_wall_index = idx;
 
    // floor
    idx = add_square(positions, normals, idx, (vec4){0,0,4,1}, (vec4){4,0,4,1}, (vec4){4,0,0,1}, (vec4){0,0,0,1});
    floor_index = idx;
 
    // table
    idx = add_square(positions, normals, idx, (vec4){0,1,1,1}, (vec4){1,1,1,1}, (vec4){1,1,0,1}, (vec4){0,1,0,1});
    table_index = idx;
 
    // left chair
    idx = add_sphere(positions, normals, idx, (vec4){0.5, 0.4, 1.5, 1}, 0.4);
    left_chair_index = idx;
 
    // right chair
    idx = add_sphere(positions, normals, idx, (vec4){1.5, 0.4, 0.5, 1}, 0.4);
    right_chair_index = idx;
 
    // light bulb
    idx = add_sphere(positions, normals, idx, bulb_start, 0.05);
    light_bulb_index = idx;
 
    // ball
    idx = add_sphere(positions, normals, idx, (vec4){0, 0, 0, 1}, 0.1);
    ball_index = idx;

    num_vertices = idx;

    GLuint program = initShader("vshader.glsl", "fshader.glsl");
    glUseProgram(program);

    GLuint vao;
#ifdef __APPLE__                                     // include Mac OS verions of headers
    glGenVertexArraysAPPLE(1, &vao);
    glBindVertexArrayAPPLE(vao);
#else                                                // Non-mac operating system
    glGenVertexArrays(1, &vao);
    glBindVertexArray(vao);
#endif                                               // __APPLE__

    GLuint buffer;
    glGenBuffers(1, &buffer);
    glBindBuffer(GL_ARRAY_BUFFER, buffer);
    glBufferData(GL_ARRAY_BUFFER,
		 sizeof(vec4) * num_vertices * 3,    // The number of bytes to allocate
		 NULL,
		 GL_STATIC_DRAW);
    glBufferSubData(GL_ARRAY_BUFFER,
		    0,                               // The starting offset of the allocated memory
		    sizeof(vec4) * num_vertices,     // The number of bytes to transfer
		    positions);                      // The array of data to transfer
    glBufferSubData(GL_ARRAY_BUFFER,
		    sizeof(vec4) * num_vertices,     // The starting offset of the allocated memory
		    sizeof(vec4) * num_vertices,     // The number of bytes to transfer
		    colors);                         // The array of data to transfer
    glBufferSubData(GL_ARRAY_BUFFER,
		    sizeof(vec4) * num_vertices * 2,     // The starting offset of the allocated memory
		    sizeof(vec4) * num_vertices,     // The number of bytes to transfer
		    normals);                         // The array of data to transfer

    free(positions);                                 // positions is no longer needed
    // free(colors);                                    // colors is no longer needed
    free(normals);
    
    GLuint vPosition = glGetAttribLocation(program, "vPosition");
    if(vPosition == -1)
	printf("[WARNING] Cannot allocate the attribute 'vPosition' or it is not used in a glsl.\n");
    
    glEnableVertexAttribArray(vPosition);
    glVertexAttribPointer(vPosition,                 // The index
			  4,                         // The number of components in each data
			  GL_FLOAT,                  // The type of each component
			  GL_FALSE,                  // Whether to normalize
			  0,                         // Number of byte offset between data
			  (GLvoid *) 0);             // The offset of the first data


    GLuint vNormal = glGetAttribLocation(program, "vNormal");
    if(vNormal == -1)
	printf("[WARNING] Cannot allocate the attribute 'vNormal' or it is not used in a glsl.\n");
    glEnableVertexAttribArray(vNormal);
    glVertexAttribPointer(vNormal,                    // The index
			  4,                         // The number of components in each data
			  GL_FLOAT,                  // The type of each component
			  GL_FALSE,                  // Whether to normalize
			  0,                         // Number of byte offset between data
			  (GLvoid *) (sizeof(vec4) * num_vertices * 2)); // The offset of the first data

    model_view_location = glGetUniformLocation(program, "model_view");
    projection_location = glGetUniformLocation(program, "projection");
    ctm_location = glGetUniformLocation(program, "ctm");

    ambient_product_location  = glGetUniformLocation(program, "ambient_product");
    diffuse_product_location  = glGetUniformLocation(program, "diffuse_product");
    specular_product_location = glGetUniformLocation(program, "specular_product");
    light_position_location   = glGetUniformLocation(program, "light_position");
    light_on_location         = glGetUniformLocation(program, "light_on");
    is_shadow_location = glGetUniformLocation(program, "is_shadow");
    shininess_location        = glGetUniformLocation(program, "shininess");
    attenuation_constant_location  = glGetUniformLocation(program, "attenuation_constant");
    attenuation_linear_location    = glGetUniformLocation(program, "attenuation_linear");
    attenuation_quadratic_location = glGetUniformLocation(program, "attenuation_quadratic");          
    flashlight_on_location          = glGetUniformLocation(program, "flashlight_on");
    flashlight_direction_location   = glGetUniformLocation(program, "flashlight_direction");
    flashlight_exponent_location    = glGetUniformLocation(program, "flashlight_exponent");
    flash_diffuse_product_location  = glGetUniformLocation(program, "flash_diffuse_product");

    if(ambient_product_location == -1 || diffuse_product_location == -1 ||
       specular_product_location == -1 || light_position_location == -1 ||
       light_on_location == -1 || shininess_location == -1 || is_shadow_location == -1)
	printf("[WARNING] A lighting uniform was not found in the shaders.\n");    

    glEnable(GL_DEPTH_TEST);                         // Enable hidden surface removal
    glClearColor(0.0, 0.0, 0.0, 1.0);                // The color to be used for glClear()
    glDepthRange(1,0);                               // Make the near plane maps to 1.0

    glPolygonMode(GL_FRONT, GL_FILL);                // Fill a front face with a solid color
    glPolygonMode(GL_BACK, GL_LINE);                 // Draw a back face with just lines
}

void draw_object(int o, int first, int last) {
    // multipy for every light against this object's material
    vec4 ambient_product[NUM_LIGHTS]; 
    vec4 diffuse_product[NUM_LIGHTS];
    vec4 specular_product[NUM_LIGHTS];

    for (int i = 0; i < NUM_LIGHTS; i++) {
        ambient_product[i]  = v4_mul(ambient_scale  * ambient_on, v4_product(light_ambient[i],  materials[o].reflect_ambient)); 
        diffuse_product[i]  = v4_mul(diffuse_scale  * diffuse_on, v4_product(light_diffuse[i],  materials[o].reflect_diffuse));
        specular_product[i] = v4_mul(specular_scale * specular_on, v4_product(light_specular[i], materials[o].reflect_specular));
    }

    // flashlight
    vec4 flash_diffuse_product  = v4_mul(diffuse_scale  * diffuse_on, v4_product(flashlight_diffuse,  materials[o].reflect_diffuse));
    glUniform4fv(flash_diffuse_product_location,  1, (GLfloat *) &flash_diffuse_product);

    glUniform4fv(ambient_product_location,  NUM_LIGHTS, (GLfloat *) ambient_product);
    glUniform4fv(diffuse_product_location,  NUM_LIGHTS, (GLfloat *) diffuse_product);
    glUniform4fv(specular_product_location, NUM_LIGHTS, (GLfloat *) specular_product);
    glUniform1f(shininess_location, materials[o].shininess);

    glDrawArrays(GL_TRIANGLES,   // Type of primitive mode to draw
                 first,          // The first index
                 last - first);  // The number of vertices to draw
}


void display(void) {
    glClear(GL_COLOR_BUFFER_BIT |                    // Clear the color buffer
	    GL_DEPTH_BUFFER_BIT);                    // Clear the depth buffer


    // n - opposite of viewing direction, normalized
    vec4 n = v4_norm((vec4){vpn.x, vpn.y, vpn.z, 0});
    // u - cross product of VUP and n
    vec4 u = v4_cross(vup, n);
    // v - n x u
    vec4 v = v4_cross(n, u);

    mat4 rot = {
        {u.x, v.x, n.x, 0.0},
        {u.y, v.y, n.y, 0.0},
        {u.z, v.z, n.z, 0.0},
        {0.0, 0.0, 0.0, 1.0}
    };


    model_view = mat_mul(rot, mat_mul(mat_translate(-vrp.x, -vrp.y, -vrp.z), ctm));    
    mat4 proj = fustrum(left, right, bottom, top, near, far);
    // mat4 proj = idty;

    // mat4 view = mat_translate(-vrp.x, -vrp.y, -vrp.z);
    // mat4 final_ctm = mat_mul(proj, mat_mul(view, ctm));



    glUniformMatrix4fv(model_view_location,                 // The index of the uniform variable
		       1,                            // The number of components to be sent (1 matrix)
		       GL_FALSE,                     // Do not transpose
		       (GLfloat *) &model_view);             // The data to be sent
    
    glUniformMatrix4fv(projection_location,                 // The index of the uniform variable
		       1,                            // The number of components to be sent (1 matrix)
		       GL_FALSE,                     // Do not transpose
		       (GLfloat *) &proj);             // The data to be sent

    // send light (what does this segment do?? send these values into the GPU?)
    glUniform4fv(light_position_location, NUM_LIGHTS, (GLfloat *) light_position);
    glUniform1iv(light_on_location, NUM_LIGHTS, (GLint *) light_on);
    glUniform1f(attenuation_constant_location,  attenuation_constant);
    glUniform1f(attenuation_linear_location,    attenuation_linear);
    glUniform1f(attenuation_quadratic_location, attenuation_quadratic);
    // flashlight 
    glUniform1i(flashlight_on_location, flashlight_on);
    glUniform4fv(flashlight_direction_location, 1, (GLfloat *) &flashlight_direction);
    glUniform1f(flashlight_exponent_location, flashlight_exponent);

    glUniform1i(is_shadow_location, 0);

    glUniformMatrix4fv(ctm_location, 1, GL_FALSE, (GLfloat *) &idty);
    // draw the objects separately
    draw_object(LEFT_WALL,   0,                 left_wall_index);
    draw_object(RIGHT_WALL,  left_wall_index,   right_wall_index);
    draw_object(FLOOR,       right_wall_index,  floor_index);
    draw_object(TABLE,       floor_index,       table_index);
    draw_object(LEFT_CHAIR,  table_index,       left_chair_index);
    draw_object(RIGHT_CHAIR, left_chair_index,  right_chair_index);

    // moving the bulb (do this separately from static objects)
    mat4 bulb_ctm = mat_translate(light_position[BULB].x - bulb_start.x,
                                  light_position[BULB].y - bulb_start.y,
                                  light_position[BULB].z - bulb_start.z);
    glUniformMatrix4fv(ctm_location, 1, GL_FALSE, (GLfloat *) &bulb_ctm);
    draw_object(LIGHT_BULB,  right_chair_index, light_bulb_index);

    // ball
    if (ball_moving) {
        mat4 ball_ctm = mat_translate(ball_position.x, ball_position.y, ball_position.z);
        glUniformMatrix4fv(ctm_location, 1, GL_FALSE, (GLfloat *) &ball_ctm);
        draw_object(BALL, light_bulb_index, ball_index);
    }

    // Shadows of the table and chairs
    if (light_on[BULB]) {
        glUniform1i(is_shadow_location, 1);
        glUniformMatrix4fv(ctm_location, 1, GL_FALSE, (GLfloat *) &idty);

            draw_object(TABLE, floor_index, table_index);
            draw_object(LEFT_CHAIR,  table_index,      left_chair_index);
            draw_object(RIGHT_CHAIR, left_chair_index, right_chair_index);

        glUniform1i(is_shadow_location, 0);
    }


    
    // reset
    glUniformMatrix4fv(ctm_location, 1, GL_FALSE, (GLfloat *) &idty);

    glutSwapBuffers();                               // Swap the drawing buffer with the display buffer
}

void keyboard(unsigned char key, int mousex, int mousey) {
    if(key == 'q') {
#ifdef __APPLE__
	exit(0);                // Exit the program
#else
    	glutLeaveMainLoop();    // Terminate the main loop (to exit the program)
#endif
    }        
    else if(key == '1') { light_on[0] = 1 - light_on[0]; } 
    else if(key == '2') { light_on[1] = 1 - light_on[1]; }   
    else if(key == '3') { light_on[2] = 1 - light_on[2]; }   
    else if(key == '4') { light_on[3] = 1 - light_on[3]; }  
    else if(key == '5') { light_on[BULB] = 1 - light_on[BULB]; }
    else if(key == 'a') { ambient_on  = 1 - ambient_on;  }
    else if(key == 'd') { diffuse_on  = 1 - diffuse_on;  }
    else if(key == 's') { specular_on = 1 - specular_on; }
    else if(key == 'f') { flashlight_on = 1 - flashlight_on; }
    else if(key == '.') { throw_ball(mousex, mousey); }
    glutPostRedisplay();        // Redraw the whole scene
}

void special(int key, int x, int y) {
    float step = 0.1;
    if(key == GLUT_KEY_RIGHT)          light_position[BULB].x += step;   
    else if(key == GLUT_KEY_LEFT)      light_position[BULB].x -= step;   
    else if(key == GLUT_KEY_DOWN)      light_position[BULB].z += step; 
    else if(key == GLUT_KEY_UP)        light_position[BULB].z -= step;  
    else if(key == GLUT_KEY_PAGE_UP)   light_position[BULB].y += step;   
    else if(key == GLUT_KEY_PAGE_DOWN) light_position[BULB].y -= step;  
    glutPostRedisplay();
}

void set_flashlight(int x, int y) {
    // 1. window coordinates to opengl coords 
    float mx = ((float)x - 256.0f) / 256.0f;
    float my = (256.0f - (float)y) / 256.0f;

    // 2. (from tuesday lecture)
    vec4 p = {mx, my, 1.0, 1.0};
    mat4 proj = fustrum(left, right, bottom, top, near, far);
    p = mat_v4_mul(mat_inv(proj), p);

    // 3.
    p = v4_mul(1.0 / p.w, p);

    // 4. 
    p.w = 0.0;
    flashlight_direction = v4_norm(p);
    glutPostRedisplay();
}

// THROW BALL INTO SCENE
void throw_ball(int x, int y) {
    // SAME/SIMILAR STEPS AS FLASHLIGHT
    float mx = ((float)x - 256.0f) / 256.0f;
    float my = (256.0f - (float)y) / 256.0f;
    vec4 p = {mx, my, 0.0, 1.0};
    mat4 proj = fustrum(left, right, bottom, top, near, far);
    p = mat_v4_mul(mat_inv(proj), p);
    p = v4_mul(1.0 / p.w, p);

    // Eye frame -> world frame: undo the model view
    mat4 inv_model_view = mat_inv(model_view);
    ball_position  = mat_v4_mul(inv_model_view, p);
    p.w = 0.0;
    ball_direction = v4_norm(mat_v4_mul(inv_model_view, p));

    ball_moving = 1;     // a new throw replaces any ball already flying
    glutPostRedisplay();
}

vec4 prev = {0,0,0,0};
void motion(int x, int y) {
    // flashlight
    if(right_button_down) {
        set_flashlight(x, y);
        return;
    }
    // convert the 0-512 window into -256-256 with center (0,0)
    float mx = (((float)x - 256.0f)/256.0f);
    float my = ((256.0f - (float)y)/256.0f);
    // mat_v4_mul(mat_mul(mat_rot_y(mx*90),mat_rot_x(my*90)),c);

    // check if cursor is outside the sphere. If so, reset prev and return
    if((pow(mx,2.0f) + pow(my,2.0f)) > 1.0f) {
        prev.w=0;
        return;
    }
    
    // where the mouse is relative to the sphere (mouse pos -> glass ball pos)
    vec4 cur = {mx,my,sqrt(1-pow(mx,2)-pow(my,2)),1};

    // check if prev is valid, if not, set prev to cur and return
    if(prev.w==0) {
        prev = cur;
        return;
    }

    // CALCULATE rotation matrix
    // R = Rx(−θx) Ry(θy) Rz(θ) Ry(−θy) Rx(θx)
    vec4 u = v4_cross(prev, cur);   // "u is the cross prodcut of two vectors"
    vec4 v = v4_norm(u);            // normalized
    float d = sqrt(pow(v.y,2) + pow(v.z,2));   
    float conv = 180.0f / PI;
    float cost = v4_dot(prev,cur) - 1;

    float th_x = acos(v.z/d) * conv;
        if(v.y < 0) {th_x = -th_x;}
    float th_y = asin(v.x) * conv;
    float th = acos(cost) * conv;

    mat4 r = mat_mul(mat_rot_y(-th_y), mat_rot_x(th_x));
    r = mat_mul(mat_rot_z(th), r);
    r = mat_mul(mat_rot_y(th_y), r);
    r = mat_mul(mat_rot_x(-th_x), r);


    ctm = mat_mul(r, ctm);
    prev = cur;
}



void mouse(int button, int state, int x, int y) {
    float s;
    if(button == 0) {
        prev.w=0;
    }

    if(button == 4) { // UP - ZOOM IN
        s = 1/1.05;
        left = left * s;
        right= right* s;
        bottom= bottom * s;
        top = top* s;
    }
    else if(button == 3) { // DOWN - ZOOM OUT
        s = 1.05;
        left = left * s;
        right= right* s;
        bottom= bottom * s;
        top = top* s;
    }
    else if(button == 2 && state == GLUT_DOWN) {    // right button pressed
        right_button_down = 1;
        set_flashlight(x, y);                  // aim at the click right away
    }
    else if(button == 2 && state == GLUT_UP) {      // right button released
        right_button_down = 0;
    }

}

void idle(void) {
    if (ball_moving) {
        ball_position = v4_add(ball_position, v4_mul(ball_speed, ball_direction));
    }
        
        glutPostRedisplay();
    // }
}

void usage(void) {
    printf("Usage:\n");
    printf("  Rotate the scene     : Left mouse button and drag\n");
    printf("  Zoom in and out      : Scroll wheel\n");
    printf("  Ceiling lights on/off: 1, 2, 3, and 4\n");
    printf("  Light bulb on/off    : 5\n");
    printf("  Light bulb +x/-x axes: right/left arrows\n");
    printf("  Light bulb +z/-z axes: down/up arrows\n");
    printf("  Light bulb +y/-y axes: page up/page down\n");
    printf("  Flashlight on/off    : f\n");
    printf("  Flashlight direction : right mouse button and drag\n");
    printf("  Ambient light on/off : a\n");
    printf("  Diffuse light on/off : d\n");
    printf("  Specular light on/off: s\n");
    printf("  Throw a ball         : '.' (period)\n");
    printf("  Exit/quit the program: q\n");
}

int main(int argc, char **argv) {
    glutInit(&argc, argv);
    glutInitDisplayMode(GLUT_RGBA |         // Use Red, Green, Blue, and Alpha
			GLUT_DOUBLE |       // Double buffers
			GLUT_DEPTH);        // Allow depth
    glutInitWindowSize(512, 512);           // Width and height of the window in number of pixels
    glutInitWindowPosition(100,100);        // The position from the top-left corner
    glutCreateWindow("Project 3");           // The name of the window
#ifndef __APPLE__                           // If running on a non-mac OS
    glewInit();
#endif                                      // End if
    init();                                 // Call the init function (user-defined above)
    glutDisplayFunc(display);               // The function to call when redrawing is required
    glutKeyboardFunc(keyboard);             // The function to call when a key is pressed
    glutSpecialFunc(special);
    glutMouseFunc(mouse);

    glutMotionFunc(motion);
    glutIdleFunc(idle);                     // The function to call when idle
    usage();                                // Print the usage on the screen
    glutMainLoop();                         // Enter an infinite loop

    return 0;
}
