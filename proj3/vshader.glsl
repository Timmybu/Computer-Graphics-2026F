#version 120

attribute vec4 vPosition;
attribute vec4 vNormal;

uniform mat4 model_view;
uniform mat4 projection;
uniform mat4 ctm;
uniform vec4 light_position[5];
uniform int is_shadow;
// uniform mat4 model;

//uniform mat4 ctm;

// vec4 light_position = vec4(5, 10, 5, 1);

varying vec4 N;
varying vec4 position;
varying vec4 L_position[5];

void main()
{
    // vec4 temp_position
    // if(use light == 1)
    // L = norm(light pos - temp pos)
    // N = norm(model view * ctm * vnormal)
    

    // vec4 L = normalize(light_position);

    if(is_shadow == 0) {
        position = model_view * ctm * vPosition;
        N = normalize(model_view *ctm * vNormal);
    }
    else {
        vec4 l_pos = light_position[4];              
        vec4 pos = ctm * vPosition;
        float x = l_pos.x - l_pos.y * (l_pos.x - pos.x) / (l_pos.y - pos.y);
        float z = l_pos.z - l_pos.y * (l_pos.z - pos.z) / (l_pos.y - pos.y);
        position = model_view * vec4(x, 0.001, z, 1.0);   // just above the floor
        N = vec4(0.0, 1.0, 0.0, 0.0);                
    }

    // normalize(vec4(0,0,0,1) - model_view * ctm * vPosition);

    // color = max(dot(L, N), 0.0) * vec4(0.8, 0.8, 0.8, 1.0);
    // color = vec4(0.8,0.8,0.8,1)
    // color = vColor * max(dot(L,N), 0);

    gl_Position =  projection * position;

    // once per light
    L_position[0] = model_view * light_position[0];
    L_position[1] = model_view * light_position[1];
    L_position[2] = model_view * light_position[2];
    L_position[3] = model_view * light_position[3];
    L_position[4] = model_view * light_position[4];
}
