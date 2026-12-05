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
varying vec3 view;\
varying vec4 reflect_val;\
varying vec4 refract_val;\
varying vec3 fresnel;\
uniform float ior;\
uniform vec3 reflectivity;\
uniform mat4 ViewTranspose;\
void main(void)\
{\
  pos = vec3( gl_ModelViewMatrix * gl_Vertex );\
  norm = normalize( gl_NormalMatrix * gl_Normal );\
  view = normalize( -pos );\
  refract_val = ViewTranspose * vec4( refract( -view, norm, 1.0/ior ), 0.0 );\
  reflect_val = ViewTranspose * vec4( reflect( -view, norm ), 0.0 );\
  fresnel = reflectivity + ( 1.0 - reflectivity ) * pow( 1.0 - max( dot( view, norm ), 0.0 ), 5.0 );\
  gl_Position = ftransform();\
}"

#define RKGL_SHADER_FRAG_FRESNEL "\
varying vec3 pos;\
varying vec3 norm;\
varying vec3 view;\
varying vec4 reflect_val;\
varying vec4 refract_val;\
varying vec3 fresnel;\
uniform samplerCube environment_sampler;\
uniform float environment_size;\
uniform float transmission;\
uniform float spread;\
const int fresnel_tap_num = 16;\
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
void main(void)\
{\
  vec3 lv = gl_LightSource[0].position.xyz - pos * gl_LightSource[0].position.w;\
  float d = length( lv );\
  lv = normalize( lv );\
  vec4 ambient = gl_FrontLightProduct[0].ambient;\
  float cos_norm_lv = dot( norm, lv );\
  vec4 diffuse = gl_FrontLightProduct[0].diffuse * max( 0.0, cos_norm_lv );\
  vec3 hv = normalize( lv + view );\
  float ref_shininess = pow( max( dot( norm, hv ), 0.0 ), gl_FrontMaterial.shininess );\
  if( cos_norm_lv <= 0.0 ) ref_shininess = 0.0;\
  vec4 specular = gl_FrontLightProduct[0].specular * ref_shininess;\
  vec4 color_reflect = environment_color( reflect_val.stp );\
  vec4 color_refract = environment_color( refract_val.stp );\
  gl_FragColor.rgb = mix( mix( ambient.rgb + diffuse.rgb, color_refract.rgb, transmission ), color_reflect.rgb, fresnel ) + specular.rgb;\
  gl_FragColor.a = 1.0;\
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

#define rkglShaderSetViewMatTranspose(s) rkglShaderSetUniformMatT( s, "ViewTranspose", GL_MODELVIEW_MATRIX )

#define rkglShaderCreateFresnel() rkglShaderCreate( RKGL_SHADER_VERT_FRESNEL, RKGL_SHADER_FRAG_FRESNEL )

#endif /* __RKGL_GLSL_FRESNEL_H__ */
