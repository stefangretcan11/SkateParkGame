#version 410 core

in vec3 fNormal;
in vec4 fPosEye;
in vec2 fTexCoords;

out vec4 fColor;
vec3 surfaceColor;

//lighting
uniform	vec3 lightDir;
uniform	vec3 lightColor;

//texture
uniform sampler2D diffuseTexture;
uniform sampler2D specularTexture;

vec3 ambient;
float ambientStrength = 0.2f;
vec3 diffuse;
vec3 specular;
float specularStrength = 0.5f;
float shininess = 32.0f;
uniform bool lampsOn;
uniform mat4 view;
uniform mat4 model;

const vec3 lampPositions[3] = vec3[3](
    vec3(-9.20, 3.98, -5.70),
    vec3( 8.90, 3.98, -5.90),
    vec3(10.02, 3.98,  5.15)
);

uniform int renderMode;

vec3 getSurfaceNormal() {
    if (renderMode == 5) {
        // Calculam doua directii de aa lungul fetei triunghiului
        vec3 dx = dFdx(fPosEye.xyz);
        vec3 dy = dFdy(fPosEye.xyz);

        // Produsul vectorial da normala fetei
        return normalize(cross(dx, dy));
    }

    // Pentru celelalte moduri folosim normala interpolata
    return normalize(fNormal);
}

void computeLightComponents()
{		
	vec3 cameraPosEye = vec3(0.0f);//in eye coordinates, the viewer is situated at the origin
	
	//transform normal
	vec3 normalEye = getSurfaceNormal();
	
	//compute light direction
	vec3 lightDirN = normalize(lightDir);
	
	//compute view direction 
	vec3 viewDirN = normalize(cameraPosEye - fPosEye.xyz); //normala pt directia de la fragment spre sursa de lumina.
		
	//compute ambient light
	ambient = ambientStrength * lightColor;
	
	//compute diffuse light
	diffuse = max(dot(normalEye, lightDirN), 0.0f) * lightColor;
	
	//compute specular light
	vec3 reflection = reflect(-lightDirN, normalEye);
	float specCoeff = pow(max(dot(viewDirN, reflection), 0.0f), shininess);
	specular = specularStrength * specCoeff * lightColor;
}


//pt umbra

in vec4 fragPosLightSpace;
uniform sampler2D shadowMap;

float computeShadow() {
    // Impartim la w pentru a obtine coordonatele proiectate dinspre lumina
    vec3 coords = fragPosLightSpace.xyz / fragPosLightSpace.w;

    coords = coords * 0.5 + 0.5; // Transformam coordonatele din [-1, 1] in [0, 1] pentru harta de adancime

    if (coords.z > 1.0) {
        return 0.0;
    }

    float closestDepth = texture(shadowMap, coords.xy).r;
    float alignment = dot(normalize(fNormal), normalize(lightDir));//cosinusul unghiului dintre normala suprafetei si directia spre lumina
    float bias = max(0.002 * (1.0 - alignment), 0.0005);//avem o tolenranta mai mare cand cade oblic, si val minima reduce auto umbrirea din erorile de precize

    if (coords.z - bias > closestDepth) {
        return 1.0;
    }

    return 0.0;
}

void main() 
{
	computeLightComponents();
	
	if (renderMode == 3) {
    // In modul solid, suprafata este gri si fara luciu
    surfaceColor = vec3(0.55);
    specular = vec3(0.0);
} else {
    // In celelalte moduri, luam culoarea si luciul din texturi.
    surfaceColor = texture(diffuseTexture, fTexCoords).rgb;
    specular *= texture(specularTexture, fTexCoords).rgb;
}

// Aplicam culoarea suprafetei la lumina ambientala si difuza.
ambient *= surfaceColor;
diffuse *= surfaceColor;

float shadow = computeShadow();
vec3 color = min(ambient + (1.0 - shadow) * (diffuse + specular), 1.0);


    if (lampsOn) {
        vec3 warmLight = vec3(1.0, 0.75, 0.40);
        vec3 surfaceColor = texture(diffuseTexture, fTexCoords).rgb;
        vec3 normal = getSurfaceNormal();
        mat4 modelView = view * model;

        for (int i = 0; i < 3; ++i) {
            vec3 lampEye = (modelView * vec4(lampPositions[i], 1.0)).xyz;
            vec3 toLamp = lampEye - fPosEye.xyz;
            float falloff = 1.5 / (1.0 + 0.15 * dot(toLamp, toLamp));
            float strength = max(dot(normal, normalize(toLamp)), 0.0);

            vec3 lampDirection = vec3(0.0, -1.0, 0.0);
            vec3 directionEye = normalize(mat3(modelView) * lampDirection);
            //asta am aici pentru ca sa verifica daca e in spate, daca e in spate atunci nu o luminez
            vec3 fromLamp = normalize(-toLamp);

            if (dot(directionEye, fromLamp) >= cos(radians(40.0))) {
                color += surfaceColor * warmLight * strength * falloff;
            }
        }

        if (distance(fTexCoords, vec2(0.4375, 0.5625)) < 0.01) {
            color = warmLight;
        }
    }
  

    if (renderMode == 3) {
        surfaceColor = vec3(0.55);
        specular = vec3(0.0);
    } else {
        specular *= texture(specularTexture, fTexCoords).rgb;
    }

    ambient *= surfaceColor;
    fColor = vec4(color, 1.0f);
}
