/* RoKi-GL - Robot Kinetics library: visualization using OpenGL
 * Copyright (C) 2000 Tomomichi Sugihara (Zhidao)
 *
 * rkgl_glsl_shadowmap - programmable shaders with GLSL : shadow mapping.
 */

/* NOTE: never include this header file in user programs. */

#ifndef __RKGL_GLSL_SHADOWMAP_H__
#define __RKGL_GLSL_SHADOWMAP_H__

#define RKGL_SHADER_VERT_SHADOW "\
varying vec3 pos;\
varying vec3 norm;\
void main(void)\
{\
  pos = vec3( gl_ModelViewMatrix * gl_Vertex );\
  norm = normalize( gl_NormalMatrix * gl_Normal ).xyz;\
  gl_TexCoord[0] = gl_TextureMatrix[0] * gl_ModelViewMatrix * gl_Vertex;\
  gl_Position = ftransform();\
}"

#define RKGL_SHADER_FRAG_SHADOW "\
varying vec3 pos;\
varying vec3 norm;\
varying vec4 shadow;\
uniform sampler2DShadow shadow_map;\
uniform float shadow_ratio;\
uniform float shadow_blur;\
uniform int light_id;\
float lookup_shadow_color(float x, float y)\
{\
  return shadow2DProj( shadow_map, gl_TexCoord[0] + vec4( x, y, 0, 0 ) ).r;\
}\
void main (void)\
{\
  vec3 lv = gl_LightSource[light_id].position.xyz - pos * gl_LightSource[light_id].position.w;\
  float d = length( lv );\
  float attenuation = gl_LightSource[light_id].position.w == 0.0 ? 1.0 :\
    1.0 / ( gl_LightSource[light_id].constantAttenuation\
          + gl_LightSource[light_id].linearAttenuation * d\
          + gl_LightSource[light_id].quadraticAttenuation * d * d );\
  lv = normalize( lv );\
  vec4 ambient = gl_LightSource[light_id].ambient;\
  float cos_norm_lv = dot( norm, lv );\
  vec4 diffuse = gl_FrontLightProduct[light_id].diffuse * max( 0.0, cos_norm_lv );\
  vec3 view = normalize( -pos );\
  vec3 hv = normalize( lv + view );\
  float ref_shininess = pow( max( dot( norm, hv ), 0.0 ), gl_FrontMaterial.shininess );\
  if( cos_norm_lv <= 0.0 ) ref_shininess = 0.0;\
  vec4 specular = gl_FrontLightProduct[light_id].specular * ref_shininess;\
  float s = (       lookup_shadow_color(-shadow_blur,-shadow_blur )\
            + 2.0 * lookup_shadow_color(         0.0,-shadow_blur )\
                  + lookup_shadow_color( shadow_blur,-shadow_blur )\
            + 2.0 * lookup_shadow_color(-shadow_blur,         0.0 )\
            + 4.0 * lookup_shadow_color(         0.0,         0.0 )\
            + 2.0 * lookup_shadow_color( shadow_blur,         0.0 )\
                  + lookup_shadow_color(-shadow_blur, shadow_blur )\
            + 2.0 * lookup_shadow_color(         0.0, shadow_blur )\
                  + lookup_shadow_color( shadow_blur, shadow_blur ) ) / 16.0;\
  diffuse *= clamp( s, shadow_ratio, 1.0 );\
  gl_FragColor.rgb = ( ambient.rgb + diffuse.rgb + specular.rgb ) * attenuation;\
  gl_FragColor.a   =   ambient.a   + diffuse.a   + specular.a;\
}"

#define rkglShaderSetShadowMap( shader, i )   glUniform1i( glGetUniformLocation( shader, "shadow_map" ), i )
#define rkglShaderSetShadowDarknessRatio( shader, f ) glUniform1f( glGetUniformLocation( shader, "shadow_ratio" ), f )
#define rkglShaderSetShadowBlur( shader, f )  glUniform1f( glGetUniformLocation( shader, "shadow_blur" ), f )

#define rkglShaderCreateShadow() rkglShaderCreate( RKGL_SHADER_VERT_SHADOW, RKGL_SHADER_FRAG_SHADOW )

#define rkglShaderSetShadowLightID( shader, i ) glUniform1i( glGetUniformLocation( shader, "light_id" ), i )

/*! \brief create a shadow map and a shader program for shadow mapping with GLSL.
 *
 * rkglShadowCreateGLSL() allocates a texture and a framebuffer for a shadow map of \a shadow, and
 * creates a shader program for it. They are released by rkglShadowDestroy().
 * \return
 * rkglShadowCreateGLSL() returns the false value if the framebuffer is not available or it fails
 * to create the shader program. Otherwise, the true value is returned.
 */
__ROKI_GL_EXPORT bool rkglShadowCreateGLSL(rkglShadow *shadow);
/*! \brief draw a scene with shadows by GLSL (see rkglShadowDraw()). */
__ROKI_GL_EXPORT void rkglShadowDrawGLSL(rkglShadow *shadow, rkglCamera *cam, void (* scene)(void));

#endif /* __RKGL_GLSL_SHADOWMAP_H__ */
