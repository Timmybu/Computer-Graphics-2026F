#version 120

attribute vec4 vPosition;
// attribute vec4 vColor;
attribute vec4 vNormal;

// varying vec4 color;

uniform mat4 model_view;
uniform mat4 projection;
uniform vec4 light_position[4];
// uniform mat4 model;

//uniform mat4 ctm;

// vec4 light_position = vec4(5, 10, 5, 1);

varying vec4 N;
varying vec4 position;
varying vec4 L_position[4];

void main()
{
    // vec4 temp_position
    // if(use light == 1)
    // L = norm(light pos - temp pos)
    // N = norm(model view * ctm * vnormal)
    

    // vec4 L = normalize(light_position);
    position = model_view * vPosition;
    N = normalize(model_view * vNormal);
    // normalize(vec4(0,0,0,1) - model_view * ctm * vPosition);

    // color = max(dot(L, N), 0.0) * vec4(0.8, 0.8, 0.8, 1.0);
    // color = vec4(0.8,0.8,0.8,1)
    // color = vColor * max(dot(L,N), 0);

    gl_Position =  projection * position;

    // once per light
    for (int i = 0; i < 4; i++) {
        L_position[i] = model_view * light_position[i];
    }
}
