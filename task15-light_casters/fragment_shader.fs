#version 330 core
out vec4 frag_color;

in vec3 v_frag_pos;
in vec3 v_normal;
in vec2 v_tex_coord;

// ------------------------------------------- //
struct Material {
  sampler2D diffuse;    // diffuse map (also used for ambient)
  sampler2D specular;   // specular map
  float     shininess;
};

struct DirLight {
  vec3 direction;

  vec3 ambient;
  vec3 diffuse;
  vec3 specular;
};

struct PointLight {
  vec3 position;

  float constant;
  float linear;
  float quadratic;

  vec3 ambient;
  vec3 diffuse;
  vec3 specular;
};

struct SpotLight {
  vec3  position;
  vec3  direction;
  float cut_off;         // cosine of the inner cone angle
  float outer_cut_off;   // cosine of the outer cone angle

  float constant;
  float linear;
  float quadratic;

  vec3 ambient;
  vec3 diffuse;
  vec3 specular;
};

#define NR_POINT_LIGHTS 4

uniform vec3       view_pos;
uniform int        render_mode;
uniform Material   material;
uniform DirLight   dir_light;
uniform PointLight point_lights[NR_POINT_LIGHTS];
uniform SpotLight  spot_light;

// ------------------------------------------- //
/** Light with a direction only: parallel rays, no attenuation. */
vec3
calcDirLight(DirLight light, vec3 normal, vec3 view_dir) {
  // --- ToDo: ambient, diffuse and specular part
  // --- use the diffuse map for ambient and diffuse, the specular map for
  // --- the specular part
  return vec3(0.0);
}

// ------------------------------------------- //
/** Light with a position that shines in all directions. */
vec3
calcPointLight(PointLight light, vec3 normal, vec3 frag_pos, vec3 view_dir) {
  // --- ToDo: like the directional light, but
  // --- - the light direction depends on the fragment position
  // --- - all three parts are attenuated with the distance
  return vec3(0.0);
}

// ------------------------------------------- //
/** Flashlight: position, direction, inner and outer cone. */
vec3
calcSpotLight(SpotLight light, vec3 normal, vec3 frag_pos, vec3 view_dir) {
  // --- ToDo: like the point light, plus
  // --- - soft edges between inner cone (cut_off) and outer cone
  // ---   (outer_cut_off)
  return vec3(0.0);
}

// ------------------------------------------- //
void
main() {
  vec3 normal   = normalize(v_normal);
  vec3 view_dir = normalize(view_pos - v_frag_pos);

  // --- render_mode: 0 = all lights, 1 = directional, 2 = point, 3 = spot
  int  mode   = render_mode % 4;
  vec3 result = vec3(0.0);
  if (mode == 0 || mode == 1)
    result += calcDirLight(dir_light, normal, view_dir);
  if (mode == 0 || mode == 2)
    for (int i = 0; i < NR_POINT_LIGHTS; i++)
      result += calcPointLight(point_lights[i], normal, v_frag_pos, view_dir);
  if (mode == 0 || mode == 3)
    result += calcSpotLight(spot_light, normal, v_frag_pos, view_dir);

  frag_color = vec4(result, 1.0);
}
