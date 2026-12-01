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
uniform float reflectivity;\
uniform float roughness;\
const int mirror_tap_num = 16;\
vec4 mirror_color(vec2 uv)\
{\
  if( roughness <= 0.0 ) return texture2D( mirror_sampler, uv );\
  vec4 p = mirror_proj_inv * vec4( vec3( uv, texture2D( mirror_depth_sampler, uv ).r ) * 2.0 - 1.0, 1.0 );\
  p.xyz /= p.w;\
  vec2 r = roughness * abs( dot( mirror_plane, vec4( p.xyz, 1.0 ) ) ) * 0.5\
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
  float fresnel = reflectivity + ( 1.0 - reflectivity ) * pow( 1.0 - max( dot( n, view ), 0.0 ), 5.0 );\
  vec4 color_reflect = mirror_color( 0.5 * proj.xy / proj.w + 0.5 );\
  gl_FragColor.rgb = mix( ( ambient.rgb + diffuse.rgb ) * attenuation, color_reflect.rgb, fresnel ) + specular.rgb * attenuation;\
  gl_FragColor.a = 1.0;\
}"

#define rkglShaderSetMirrorSampler(s,i)      rkglShaderSetUniform1i( s, "mirror_sampler", i )
#define rkglShaderSetMirrorDepthSampler(s,i) rkglShaderSetUniform1i( s, "mirror_depth_sampler", i )
#define rkglShaderSetMirrorReflectivity(s,r) rkglShaderSetUniform1f( s, "reflectivity", r )
#define rkglShaderSetMirrorRoughness(s,r)    rkglShaderSetUniform1f( s, "roughness", r )

#define rkglShaderCreateMirror() rkglShaderCreate( RKGL_SHADER_VERT_MIRROR, RKGL_SHADER_FRAG_MIRROR )

/*! \brief initialize a planar mirror.
 *
 * rkglMirrorInitGLSL() initializes a planar mirror \a mirror. It allocates a texture for reflected
 * images with the size \a width x \a height and creates a shader program.
 * \a reflectivity is the reflectivity at the normal incidence (0.04-0.05 for polished stones, tiles
 * and resins, and close to 1 for a perfect mirror).
 * \a roughness is the spread of reflected images per distance from the mirror plane; an object
 * close to the plane is reflected sharply, and a distant one blurrily. Zero means a perfect mirror.
 * The mirror plane is set to the xy-plane facing to the z-axis. It can be changed by
 * rkglMirrorSetPlane().
 * \return
 * rkglMirrorInitGLSL() returns the identifier of the shader program, or zero if it fails.
 */
__ROKI_GL_EXPORT GLuint rkglMirrorInitGLSL(rkglMirror *mirror, int width, int height, double reflectivity, double roughness);

/*! \brief set the plane of a mirror.
 *
 * rkglMirrorSetPlane() sets the plane of a mirror \a mirror, which passes through \a point with
 * the normal vector \a norm. The reflective side is the one to which \a norm directs.
 */
__ROKI_GL_EXPORT void rkglMirrorSetPlane(rkglMirror *mirror, const zVec3D *point, const zVec3D *norm);

/*! \brief draw a scene with planar mirrors.
 *
 * rkglMirrorReflectGLSL() draws a reflected scene of a planar mirror \a mirror viewed from a camera
 * \a cam lit by \a light into the texture of \a mirror. \a scene is a function to draw objects to
 * be reflected, which should not include the surface of \a mirror itself.
 *
 * rkglMirrorPutGLSL() draws the surface of a mirror \a mirror by a function \a surface on the
 * current render with the texture made by rkglMirrorReflectGLSL(). The surface has to lie on the
 * mirror plane, while its shape is arbitrary. The material of the surface is used for the colors
 * seen through the reflection. The camera and the light have to be put in the same way with
 * those given to rkglMirrorReflectGLSL() in advance.
 *
 * rkglMirrorDrawGLSL() draws a scene with a single mirror at once. Namely, it calls
 * rkglMirrorReflectGLSL(), draws \a scene, and calls rkglMirrorPutGLSL().
 *
 * For multiple mirrors, call rkglMirrorReflectGLSL() for every mirror first, draw the objects, and
 * then call rkglMirrorPutGLSL() for every mirror. An image of a mirror reflected by another mirror
 * is not reproduced.
 */
__ROKI_GL_EXPORT void rkglMirrorReflectGLSL(rkglMirror *mirror, rkglCamera *cam, rkglLight *light, void (* scene)(void));
__ROKI_GL_EXPORT void rkglMirrorPutGLSL(rkglMirror *mirror, void (* surface)(void));
__ROKI_GL_EXPORT void rkglMirrorDrawGLSL(rkglMirror *mirror, rkglCamera *cam, rkglLight *light, void (* scene)(void), void (* surface)(void));

/*! \brief delete textures, a framebuffer and a shader program of a mirror. */
__ROKI_GL_EXPORT void rkglMirrorDeleteGLSL(rkglMirror *mirror);

#endif /* __RKGL_GLSL_MIRROR_H__ */
