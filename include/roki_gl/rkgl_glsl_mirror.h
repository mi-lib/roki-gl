/* RoKi-GL - Robot Kinetics library: visualization using OpenGL
 * Copyright (C) 2000 Tomomichi Sugihara (Zhidao)
 *
 * rkgl_glsl_mirror - programmable shaders with GLSL : planar mirror reflection.
 */

/* NOTE: never include this header file in user programs. */

#ifndef __RKGL_GLSL_MIRROR_H__
#define __RKGL_GLSL_MIRROR_H__

#define RKGL_SHADER_VERT_MIRROR "\
varying vec3 pos;\
varying vec3 norm;\
varying vec4 proj;\
void main(void)\
{\
  pos = vec3( gl_ModelViewMatrix * gl_Vertex );\
  norm = normalize( gl_NormalMatrix * gl_Normal );\
  proj = ftransform();\
  gl_Position = proj;\
}"

#define RKGL_SHADER_FRAG_MIRROR "\
varying vec3 pos;\
varying vec3 norm;\
varying vec4 proj;\
uniform sampler2D mirror_sampler;\
uniform sampler2D mirror_depth_sampler;\
uniform mat4 mirror_proj_inv;\
uniform vec4 mirror_plane;\
uniform vec2 mirror_size;\
uniform vec3 reflectivity;\
uniform float spread;\
const int mirror_tap_num = 16;\
vec4 mirror_color(vec2 uv)\
{\
  if( spread <= 0.0 ) return texture2D( mirror_sampler, uv );\
  vec4 p = mirror_proj_inv * vec4( vec3( uv, texture2D( mirror_depth_sampler, uv ).r ) * 2.0 - 1.0, 1.0 );\
  p.xyz /= p.w;\
  vec2 r = spread * abs( dot( mirror_plane, vec4( p.xyz, 1.0 ) ) ) * 0.5\
         * vec2( gl_ProjectionMatrix[0][0], gl_ProjectionMatrix[1][1] ) / max( -p.z, 1.0e-3 );\
  float rl = length( r );\
  if( rl > 0.1 ){ r *= 0.1 / rl; rl = 0.1; }\
  float bias = log2( max( 1.0, 4.0 * rl * max( mirror_size.x, mirror_size.y ) / sqrt( float(mirror_tap_num) ) ) );\
  vec4 c = vec4( 0.0 );\
  for( int i=0; i<mirror_tap_num; i++ ){\
    float a = 2.3999632 * float(i);\
    c += texture2D( mirror_sampler, uv + r * sqrt( ( float(i) + 0.5 ) / float(mirror_tap_num) ) * vec2( cos( a ), sin( a ) ), bias );\
  }\
  return c / float(mirror_tap_num);\
}\
void main(void)\
{\
  vec3 lv = gl_LightSource[0].position.xyz - pos * gl_LightSource[0].position.w;\
  float d = length( lv );\
  float attenuation = gl_LightSource[0].position.w == 0.0 ? 1.0 :\
    1.0 / ( gl_LightSource[0].constantAttenuation\
          + gl_LightSource[0].linearAttenuation * d\
          + gl_LightSource[0].quadraticAttenuation * d * d );\
  lv = normalize( lv );\
  vec3 n = normalize( norm );\
  vec4 ambient = gl_FrontLightProduct[0].ambient;\
  float cos_norm_lv = dot( n, lv );\
  vec4 diffuse = gl_FrontLightProduct[0].diffuse * max( 0.0, cos_norm_lv );\
  vec3 view = normalize( -pos );\
  vec3 hv = normalize( lv + view );\
  float ref_shininess = pow( max( dot( n, hv ), 0.0 ), gl_FrontMaterial.shininess );\
  if( cos_norm_lv <= 0.0 ) ref_shininess = 0.0;\
  vec4 specular = gl_FrontLightProduct[0].specular * ref_shininess;\
  vec3 fresnel = reflectivity + ( 1.0 - reflectivity ) * pow( 1.0 - max( dot( n, view ), 0.0 ), 5.0 );\
  vec4 color_reflect = mirror_color( 0.5 * proj.xy / proj.w + 0.5 );\
  gl_FragColor.rgb = mix( ( ambient.rgb + diffuse.rgb ) * attenuation, color_reflect.rgb, fresnel ) + specular.rgb * attenuation;\
  gl_FragColor.a = 1.0;\
}"

#define rkglShaderSetMirrorSampler(s,i)      rkglShaderSetUniform1i( s, "mirror_sampler", i )
#define rkglShaderSetMirrorDepthSampler(s,i) rkglShaderSetUniform1i( s, "mirror_depth_sampler", i )
#define rkglShaderSetMirrorReflectivity(s,c) rkglShaderSetUniform3f( s, "reflectivity", (c)->r, (c)->g, (c)->b )
#define rkglShaderSetMirrorSpread(s,r)       rkglShaderSetUniform1f( s, "spread", r )

#define rkglShaderCreateMirror() rkglShaderCreate( RKGL_SHADER_VERT_MIRROR, RKGL_SHADER_FRAG_MIRROR )

#endif /* __RKGL_GLSL_MIRROR_H__ */
