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
#define ROUNDNESS 32
#define SPRING 3
#define SIZE (float)0.5
#define PI 3.14159265359

int num_vertices;    // The number of vertices
int first_index;     // The first index to draw
int stl_index;
float left = -1; 
float right = 1;
float bottom = -1;
float top = 1;
float near = -1;
float far = -1000;
char* stl_file = NULL;

GLuint ctm_location; // The index of the uniform variable named ctm
// ALWAYS initialize a transformation matrix to the identity matrix
mat4 ctm = {{1, 0, 0, 0}, {0, 1, 0, 0}, {0, 0, 1, 0}, {0, 0, 0, 1}};
mat4 idty = {{1, 0, 0, 0}, {0, 1, 0, 0}, {0, 0, 1, 0}, {0, 0, 0, 1}};

vec4 vrp = {220, 50, -100, 1};
vec4 vpn = {0, 0, -1, 1};
vec4 vup = {0, 1, 0, 0};
mat4 proj = {
    {1, 0, 0, 0},
    {0, 1, 0, 0},
    {0, 0, 1, 0},
    {0, 0, 0, 1}
};

mat4 model_view;
GLuint model_view_location;
GLuint model_location;
GLuint projection_location;

GLfloat degree = 0.0;     // The current degree
int is_animating = 0;     // Whether the program is currently animating

int FLYING_UP = 0;
int FLYING_DOWN = 0;
int WALK_FORWARD = 0;
int WALK_BACKWARD = 0;
int WALK_LEFT = 0;
int WALK_RIGHT = 0;
int TURN_LEFT = 0;
int TURN_RIGHT = 0;


void init(void) {
    num_vertices = 1500000;
    float max, s;  
    vec4* colors = (vec4*) malloc(sizeof(vec4) * num_vertices);
    vec4* positions = (vec4*) malloc(sizeof(vec4) * num_vertices); 
    vec4* normals = (vec4*) malloc(sizeof(vec4) * num_vertices); 
    srand((unsigned)time(NULL));   /* seed once */
    
    int idx = 0;
    

    if(stl_file != NULL) {
        int stl_count;
        vec4 *stl = stl_read(stl_file, &stl_count, &max);

        for (int i = 0; i < stl_count /3; i++) {
            vec4 a = stl[i * 3];
            vec4 b = stl[i * 3 + 1];
            vec4 c = stl[i * 3 + 2];
            
            vec4 u = v4_sub(a,b);
            vec4 v = v4_sub(a,c);
            vec4 n = v4_cross(u,v);

            positions[idx] = a;
            normals[idx] = n; 
            idx++;
            
            positions[idx] = b; 
            normals[idx] = n; 
            idx++;
            
            positions[idx] = c; 
            normals[idx] = n; 
            idx++;
}

    }
    stl_index = idx;
    num_vertices = idx;


    // // COLORS
    // for(int i = 0; i < (num_vertices / 3); i++) {
    //     float r = (float)rand()/(float)(RAND_MAX);
    //     float g = (float)rand()/(float)(RAND_MAX);
    //     float b = (float)rand()/(float)(RAND_MAX);
    //     colors[3 * i + 0] = (vec4) {r, b, g, 1.0};
    //     colors[3 * i + 1] = (vec4) {r, b, g, 1.0};
    //     colors[3 * i + 2] = (vec4) {r, b, g, 1.0};
    // }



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

    model_location = glGetUniformLocation(program, "model");
    if(model_location == -1) 
    printf("[WARNING] model bug\n");
    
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
    model_location = glGetUniformLocation(program, "model");

    if(ctm_location == -1)                           // Check ctm_location
	printf("[WARNING] Cannot allocate the uniform variable 'ctm' or it is not used in a glsl.\n");
    
    glEnable(GL_DEPTH_TEST);                         // Enable hidden surface removal
    glClearColor(0.0, 0.0, 0.0, 1.0);                // The color to be used for glClear()
    glDepthRange(1,0);                               // Make the near plane maps to 1.0

    glPolygonMode(GL_FRONT, GL_FILL);                // Fill a front face with a solid color
    glPolygonMode(GL_BACK, GL_LINE);                 // Draw a back face with just lines
}

void display(void) {
    glClear(GL_COLOR_BUFFER_BIT |                    // Clear the color buffer
	    GL_DEPTH_BUFFER_BIT);                    // Clear the depth buffer


    // n - opposite of viewing direction, normalized
    vec4 n = v4_norm((vec4){-vpn.x, -vpn.y, -vpn.z, -vpn.w});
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


    mat4 model_view = mat_mul(rot, mat_mul(mat_translate(-vrp.x, -vrp.y, -vrp.z), mat_mul(ctm, mat_rot_x(-90))));    
    mat4 model = mat_mul(ctm, mat_rot_x(-90));
    mat4 proj = fustrum(left, right, bottom, top, near, far);
    // mat4 proj = idty;

    // mat4 view = mat_translate(-vrp.x, -vrp.y, -vrp.z);
    // mat4 final_ctm = mat_mul(proj, mat_mul(view, ctm));



    glUniformMatrix4fv(model_view_location,                 // The index of the uniform variable
		       1,                            // The number of components to be sent (1 matrix)
		       GL_FALSE,                     // Do not transpose
		       (GLfloat *) &model_view);             // The data to be sent

    glUniformMatrix4fv(model_location,                 // The index of the uniform variable
            1,                            // The number of components to be sent (1 matrix)
            GL_FALSE,                     // Do not transpose
            (GLfloat *) &model);             // The data to be sent
    
    glUniformMatrix4fv(projection_location,                 // The index of the uniform variable
		       1,                            // The number of components to be sent (1 matrix)
		       GL_FALSE,                     // Do not transpose
		       (GLfloat *) &proj);             // The data to be sent
    

    glDrawArrays(GL_TRIANGLES,                       // Type of primitive mode to draw
		 first_index,                        // The first index
		 num_vertices);                      // The number of vertices to draw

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
    else if(key == 'w') { left = left + 0.1; }
    else if(key == 's') { left = left - 0.1; }
    else if(key == 'e') { right = right + 0.1; }
    else if(key == 'd') { right = right - 0.1; }
    else if(key == 'r') { bottom = bottom + 0.1; }
    else if(key == 'f') { bottom = bottom - 0.1; }
    else if(key == 't') { top = top + 0.1; }
    else if(key == 'g') { top = top - 0.1; }
    else if(key == 'y') { near = near + 0.1; }
    else if(key == 'h') { near = near - 0.1; }
    else if(key == 'u') { far = far + 50; }
    else if(key == 'j') { far = far - 50; }

    else if(key == 'z') { 
        if(TURN_RIGHT==0 && TURN_LEFT < 4) {
            TURN_LEFT+=1;

        }
        else if(TURN_RIGHT != 0){
            TURN_RIGHT-=1;
        } 
    }
    else if(key == 'x') { 
        if(TURN_LEFT==0 && TURN_RIGHT < 4) {
            TURN_RIGHT+=1;

        }
        else if(TURN_LEFT != 0){
            TURN_LEFT-=1;
        } 
    }

    else if(key == ' ') {
        if(FLYING_DOWN==0 && FLYING_UP < 4) {
            FLYING_UP+=1;

        }
        else if(FLYING_DOWN != 0){
            FLYING_DOWN-=1;
        }
    }
    else if(key == 'p') {
        printf("L:%f|R:%f|B:%f|T:%f|N:%f|F:%f", left,right,bottom,top,near,far);
    }
    glutPostRedisplay();        // Redraw the whole scene
}

void special(int key, int x, int y) {
    // FLYING_UP,
    // FLYING_DOWN,
    // WALK_FORWARD,
    // WALK_BACKWARD,
    // TURN_LEFT,
    // TURN_RIGHT,
    if(key == GLUT_KEY_LEFT) {
        if(WALK_RIGHT==0 && WALK_LEFT < 4) {
            WALK_LEFT+=1;
        }
        else if(WALK_RIGHT != 0){
            WALK_RIGHT-=1;
        }
    }
    else if(key == GLUT_KEY_RIGHT) {
        if(WALK_LEFT==0 && WALK_RIGHT < 4) {
            WALK_RIGHT+=1;
        }
        else if(WALK_LEFT != 0){
            WALK_LEFT-=1;
        }
    }
    else if(key == GLUT_KEY_UP) {
        if(WALK_BACKWARD==0 && WALK_FORWARD < 4) {
            WALK_FORWARD+=1;

        }
        else if(WALK_BACKWARD != 0){
            WALK_BACKWARD-=1;
        }
    }
    else if(key == GLUT_KEY_DOWN) {
        if(WALK_FORWARD==0 && WALK_BACKWARD < 4) {
            WALK_BACKWARD+=1;

        }
        else if(WALK_FORWARD != 0){
            WALK_FORWARD-=1;
        }
    }
    else if(key == GLUT_KEY_SHIFT_L) {
        if(FLYING_UP==0 && FLYING_DOWN < 4) {
            FLYING_DOWN+=1;
        }
        else if(FLYING_UP != 0){
            FLYING_UP-=1;
        }
    }
    // glutPostRedisplay();
}

vec4 prev = {0,0,0,0};
void motion(int x, int y) {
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
        s = 1.02;
        ctm = mat_mul(ctm, mat_scale(s,s,s));
    }
    else if(button == 3) { // DOWN - ZOOM OUT
        float s = 1/1.02;
        ctm = mat_mul(ctm, mat_scale(s,s,s));
    }


}

void idle(void) {
    // if(is_animating) {
        
        if(FLYING_UP) {
            vrp.y = vrp.y + 0.1 * FLYING_UP;
        }
        if(FLYING_DOWN) {
            vrp.y = vrp.y - 0.1 * FLYING_DOWN;
        }
        if(WALK_FORWARD) {
            vrp.x = vrp.x + vpn.x * WALK_FORWARD;
            vrp.y = vrp.y + vpn.y * WALK_FORWARD;
            vrp.z = vrp.z + vpn.z * WALK_FORWARD;
        }
        if(WALK_BACKWARD) {
            vrp.x = vrp.x - vpn.x * WALK_BACKWARD;
            vrp.y = vrp.y - vpn.y * WALK_BACKWARD;
            vrp.z = vrp.z - vpn.z * WALK_BACKWARD;
        }
        if(WALK_LEFT) {
            vrp = mat_v4_mul(mat_rot_y(-90), vrp);
            vrp.x = vrp.x + vpn.x * WALK_LEFT;
            vrp.y = vrp.y + vpn.y * WALK_LEFT;
            vrp.z = vrp.z + vpn.z * WALK_LEFT;
            vrp = mat_v4_mul(mat_rot_y(90), vrp);
        }
        if(WALK_RIGHT) {
            vrp = mat_v4_mul(mat_rot_y(90), vrp);
            vrp.x = vrp.x + vpn.x * WALK_RIGHT;
            vrp.y = vrp.y + vpn.y * WALK_RIGHT;
            vrp.z = vrp.z + vpn.z * WALK_RIGHT;
            vrp = mat_v4_mul(mat_rot_y(-90), vrp);
        }
        if(TURN_LEFT) {
            vpn = mat_v4_mul(mat_rot_y(1 * TURN_LEFT), vpn);
        }
        if(TURN_RIGHT) {
            vpn = mat_v4_mul(mat_rot_y(-1 * TURN_RIGHT), vpn);
        }
        // else if(currentState == LOOK_UP) {
        
        // }
        // else if(currentState == LOOK_DOWN) {
        
        // }
        glutPostRedisplay();
    // }
}

void usage(void) {
    printf("Usage:\n");
    printf(" q - quit\n");
    printf(" f - the front triangle only\n");
    printf(" b - the back triangle only\n");
    printf(" a - both triangles\n");
    printf(" SPACE - start/stop animation\n");
}

int main(int argc, char **argv) {
    glutInit(&argc, argv);
    if(argc > 1) stl_file = argv[1];
    glutInitDisplayMode(GLUT_RGBA |         // Use Red, Green, Blue, and Alpha
			GLUT_DOUBLE |       // Double buffers
			GLUT_DEPTH);        // Allow depth
    glutInitWindowSize(512, 512);           // Width and height of the window in number of pixels
    glutInitWindowPosition(100,100);        // The position from the top-left corner
    glutCreateWindow("Project 2");           // The name of the window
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
