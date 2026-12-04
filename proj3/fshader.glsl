#version 120

varying vec4 N;
varying vec4 position;
varying vec4 L_position[5];

uniform vec4 ambient_product[5]; 
uniform vec4 diffuse_product[5];
uniform vec4 specular_product[5];

// used for turning off specific lights
uniform int light_on[5];
uniform int is_shadow;

//flashlight
uniform int flashlight_on;
uniform vec4 flashlight_direction;          
uniform float flashlight_exponent;          
uniform vec4 flash_diffuse_product;

uniform float shininess;
uniform float attenuation_constant;
uniform float attenuation_linear;
uniform float attenuation_quadratic;

vec4 eye_point = vec4(0.0, 0.0, 0.0, 1.0);  
vec4 ambient, diffuse, specular;

void main()
{
    vec4 NN = normalize(N);                     
    vec4 VV = normalize(eye_point - position);
 
    vec4 color = vec4(0.0, 0.0, 0.0, 0.0);
	float count = 0.0;

	for (int i = 0; i < 5; i++) {
		if (light_on[i] == 1) {
            vec4 L_temp = L_position[i] - position;
            vec4 L = normalize(L_temp);
            float distance = length(L_temp);
            vec4 H = normalize(L + VV);          
 
            ambient  = ambient_product[i];
            diffuse  = max(dot(L, NN), 0.0) * diffuse_product[i];
            specular = pow(max(dot(NN, H), 0.0), shininess) * specular_product[i];
 
            float attenuation = 1.0 / (attenuation_constant +
                                       (attenuation_linear * distance) +
                                       (attenuation_quadratic * distance * distance));
 
            color = color + ambient + attenuation * (diffuse + specular);
        }
	}

	// flashlight 
	if(flashlight_on == 1) {
		vec4 L = VV;   // the flashlight is at the eye
		float spot = pow(max(dot(L, -flashlight_direction), 0.0), flashlight_exponent);
		vec4 diffuse_f = max(dot(L, NN), 0.0) * flash_diffuse_product;
		color = color + spot * diffuse_f;
	}

	color.w = 1.0;
		if (is_shadow == 1){
			color = vec4(0.0, 0.0, 0.0, 1.0);   //black shadows
		}
	gl_FragColor = color;
}
