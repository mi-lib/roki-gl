/* RoKi-GL - Robot Kinetics library: visualization using OpenGL
 * Copyright (C) 2000 Tomomichi Sugihara (Zhidao)
 *
 * rkgl_glsl_fresnel - programmable shaders with GLSL : reflection and refraction mapping.
 */

/* NOTE: never include this header file in user programs. */

#ifndef __RKGL_GLSL_FRESNEL_H__
#define __RKGL_GLSL_FRESNEL_H__

#define RKGL_SHADER_VERT_FRESNEL "\
varying vec3 pos;\
varying vec3 norm;\
void main(void)\
{\
  pos = vec3( gl_ModelViewMatrix * gl_Vertex );\
  norm = normalize( gl_NormalMatrix * gl_Normal );\
  gl_Position = ftransform();\
}"

/* refraction at two surfaces is based on C. Wyman, An Approximate Image-Space Approach for Interactive
 * Refraction, 2005, where the distance to the back surface is approximated by that along the line of sight.
 * a line of sight without the back surface is regarded to pass through a thin sheet without bending.
 * the parallax of the environment is corrected by intersecting reflected and refracted rays with a proxy
 * axis-aligned box that approximates the surroundings. */
#define RKGL_SHADER_FRAG_FRESNEL "\
varying vec3 pos;\
varying vec3 norm;\
uniform mat4 ViewTranspose;\
uniform vec3 reflectivity;\
uniform float transmission;\
uniform float ior;\
uniform samplerCube environment_sampler;\
uniform float environment_size;\
uniform vec3 environment_center;\
uniform float spread;\
uniform int two_surface;\
uniform sampler2D back_sampler;\
uniform vec4 back_viewport;\
uniform vec2 back_size;\
uniform int parallax;\
uniform vec3 proxy_min;\
uniform vec3 proxy_max;\
const int fresnel_tap_num = 16;\
vec3 world_dir(vec3 d)\
{\
  return ( ViewTranspose * vec4( d, 0.0 ) ).xyz;\
}\
vec3 world_pos(vec3 p)\
{\
  return world_dir( p - vec3( ViewTranspose[0][3], ViewTranspose[1][3], ViewTranspose[2][3] ) );\
}\
vec3 parallax_dir(vec3 p, vec3 d)\
{\
  if( parallax == 0 || any( lessThan( p, proxy_min ) ) || any( greaterThan( p, proxy_max ) ) ) return d;\
  d = ( step( 0.0, d ) * 2.0 - 1.0 ) * max( abs( d ), 1.0e-6 );\
  vec3 tf = max( ( proxy_max - p ) / d, ( proxy_min - p ) / d );\
  return p + min( min( tf.x, tf.y ), tf.z ) * d - environment_center;\
}\
vec4 environment_color(vec3 d)\
{\
  if( spread <= 0.0 ) return textureCube( environment_sampler, d );\
  d = normalize( d );\
  float r = min( 0.5 * spread, 1.0 );\
  vec3 t = normalize( cross( d, abs( d.z ) < 0.999 ? vec3( 0.0, 0.0, 1.0 ) : vec3( 1.0, 0.0, 0.0 ) ) );\
  vec3 b = cross( d, t );\
  float bias = log2( max( 1.0, 4.0 * r * environment_size / ( 1.5707963 * sqrt( float(fresnel_tap_num) ) ) ) );\
  vec4 c = vec4( 0.0 );\
  for( int i=0; i<fresnel_tap_num; i++ ){\
    float a = 2.3999632 * float(i);\
    c += textureCube( environment_sampler, d + r * sqrt( ( float(i) + 0.5 ) / float(fresnel_tap_num) ) * ( cos( a ) * t + sin( a ) * b ), bias );\
  }\
  return c / float(fresnel_tap_num);\
}\
vec3 refract_two_surface(vec3 v, vec3 t, inout vec3 p)\
{\
  vec4 b = texture2D( back_sampler, ( gl_FragCoord.xy - back_viewport.xy ) / back_size );\
  if( b.a >= 0.0 ) return -v;\
  vec3 bp = gl_ProjectionMatrix[3][3] == 0.0 ? p * ( b.a / p.z ) : vec3( p.xy, b.a );\
  vec3 pe = p + length( bp - p ) * t;\
  vec4 c = gl_ProjectionMatrix * vec4( pe, 1.0 );\
  vec4 be = texture2D( back_sampler, ( c.xy / c.w * 0.5 + 0.5 ) * back_viewport.zw / back_size );\
  if( be.a < 0.0 ) b = be;\
  p = pe;\
  vec3 n = -normalize( b.xyz );\
  vec3 te = refract( t, n, ior );\
  return dot( te, te ) > 0.0 ? te : reflect( t, n );\
}\
void main(void)\
{\
  vec3 n = normalize( norm );\
  vec3 v = normalize( -pos );\
  vec3 lv = normalize( gl_LightSource[0].position.xyz - pos * gl_LightSource[0].position.w );\
  vec4 ambient = gl_FrontLightProduct[0].ambient;\
  float cos_norm_lv = dot( n, lv );\
  vec4 diffuse = gl_FrontLightProduct[0].diffuse * max( 0.0, cos_norm_lv );\
  vec3 hv = normalize( lv + v );\
  float ref_shininess = pow( max( dot( n, hv ), 0.0 ), gl_FrontMaterial.shininess );\
  if( cos_norm_lv <= 0.0 ) ref_shininess = 0.0;\
  vec4 specular = gl_FrontLightProduct[0].specular * ref_shininess;\
  vec3 fresnel = reflectivity + ( 1.0 - reflectivity ) * pow( 1.0 - max( dot( v, n ), 0.0 ), 5.0 );\
  vec3 color = ambient.rgb + diffuse.rgb;\
  if( transmission > 0.0 ){\
    vec3 p = pos;\
    vec3 t = refract( -v, n, 1.0 / ior );\
    if( two_surface != 0 ) t = refract_two_surface( v, t, p );\
    color = mix( color, environment_color( parallax_dir( world_pos( p ), world_dir( t ) ) ).rgb, transmission );\
  }\
  color = mix( color, environment_color( parallax_dir( world_pos( pos ), world_dir( reflect( -v, n ) ) ) ).rgb, fresnel );\
  gl_FragColor.rgb = color + specular.rgb;\
  gl_FragColor.a = 1.0;\
}"

/* back surface of a shape for refraction at two surfaces, which stores the normal vector in the eye
 * frame and the depth (the z-coordinate in the eye frame). */
#define RKGL_SHADER_VERT_FRESNEL_BACK "\
varying vec3 pos;\
varying vec3 norm;\
void main(void)\
{\
  pos = vec3( gl_ModelViewMatrix * gl_Vertex );\
  norm = gl_NormalMatrix * gl_Normal;\
  gl_Position = ftransform();\
}"

#define RKGL_SHADER_FRAG_FRESNEL_BACK "\
varying vec3 pos;\
varying vec3 norm;\
void main(void)\
{\
  gl_FragColor = vec4( normalize( norm ), pos.z );\
}"

#define rkglShaderSetFresnelReflectivity(s,c)       rkglShaderSetUniform3f( s, "reflectivity", (c)->r, (c)->g, (c)->b )
#define rkglShaderSetFresnelTransmission(s,t)       rkglShaderSetUniform1f( s, "transmission", t )
#define rkglShaderSetFresnelIOR(s,n)                rkglShaderSetUniform1f( s, "ior", n )
#define rkglShaderSetFresnelOpticalInfo(s,oi) do{\
  rkglShaderSetFresnelReflectivity( s, &(oi)->reflectivity );\
  rkglShaderSetFresnelTransmission( s, (oi)->transmission );\
  rkglShaderSetFresnelIOR( s, (oi)->ior );\
} while(0)
#define rkglShaderSetFresnelEnvironmentSampler(s,i) rkglShaderSetUniform1i( s, "environment_sampler", i )
#define rkglShaderSetFresnelEnvironmentSize(s,n)    rkglShaderSetUniform1f( s, "environment_size", n )
#define rkglShaderSetFresnelSpread(s,v)             rkglShaderSetUniform1f( s, "spread", v )
#define rkglShaderSetFresnelEnvironmentCenter(s,p)  rkglShaderSetUniform3f( s, "environment_center", (p)->c.x, (p)->c.y, (p)->c.z )
#define rkglShaderSetFresnelBackSampler(s,i)        rkglShaderSetUniform1i( s, "back_sampler", i )

#define rkglShaderSetViewMatTranspose(s) rkglShaderSetUniformMatT( s, "ViewTranspose", GL_MODELVIEW_MATRIX )

/* the sampler of the back surface is assigned to the texture unit 1 by default, so as not to share the
 * unit 0 with the sampler of the environment. */
__ROKI_GL_EXPORT GLuint rkglShaderCreateFresnel(void);
#define rkglShaderCreateFresnelBack() rkglShaderCreate( RKGL_SHADER_VERT_FRESNEL_BACK, RKGL_SHADER_FRAG_FRESNEL_BACK )

#endif /* __RKGL_GLSL_FRESNEL_H__ */
