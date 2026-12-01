/* RoKi-GL - Robot Kinetics library: visualization using OpenGL
 * Copyright (C) 2000 Tomomichi Sugihara (Zhidao)
 *
 * rkgl_envmap - environment mapping (reflection/refraction/shadow).
 */

#include <roki_gl/rkgl_envmap.h>

/* reflection and refraction mapping */

#ifdef __cplusplus
#define _vec3D_(x,y,z) { x, y, z }
#else
#define _vec3D_(x,y,z) { { x, y, z } }
#endif /* __cplusplus */

void rkglReflectionRefraction(int width, int height, rkglCamera *cam, rkglLight *light, void (* draw)(void), zVec3D *center)
{
  rkglCamera view;
  static const zVec3D viewvec[] = {
    _vec3D_( 1.0, 0.0, 0.0 ),
    _vec3D_(-1.0, 0.0, 0.0 ),
    _vec3D_( 0.0, 1.0, 0.0 ),
    _vec3D_( 0.0,-1.0, 0.0 ),
    _vec3D_( 0.0, 0.0, 1.0 ),
    _vec3D_( 0.0, 0.0,-1.0 ),
  };
  static const zVec3D upvec[] = {
    _vec3D_( 0.0,-1.0, 0.0 ),
    _vec3D_( 0.0,-1.0, 0.0 ),
    _vec3D_( 0.0, 0.0, 1.0 ),
    _vec3D_( 0.0, 0.0,-1.0 ),
    _vec3D_( 0.0,-1.0, 0.0 ),
    _vec3D_( 0.0,-1.0, 0.0 ),
  };
  int i;

  rkglCameraSetPlatform( &view, NULL );
  rkglCameraCopyBackground( cam, &view );
  for( i=0; i<6; i++ ){
    rkglClear();
    rkglCameraSetViewport( &view, 0, 0, width, height );
    rkglCameraSetViewvolumeZFovy( &view, 0.1, 100.0, 90.0 );
    rkglCameraSetViewvolumeXYPerspective( &view, 1.0 );
    rkglCameraLookAt( &view,
      center->c.x, center->c.y, center->c.z,
      center->c.x+viewvec[i].c.x, center->c.y+viewvec[i].c.y, center->c.z+viewvec[i].c.z,
      upvec[i].c.x, upvec[i].c.y, upvec[i].c.z );
    rkglCameraPut( &view );
    rkglLightPut( light );
    glPushMatrix();
    draw();
    glPopMatrix();
    glCopyTexSubImage2D( rkgl_cubemap_id[i], 0, 0, 0, 0, 0, width, height );
  }
  rkglCameraLoadViewport( cam );
  rkglCameraLoadViewvolume( cam );
}

#undef _vec3D_

/* shadow mapping */

static void _rkglShadowInit(rkglShadow *shadow, int width, int height, double radius, double darkness_ratio, double blur)
{
  shadow->width = width;
  shadow->height = height;
  shadow->radius = radius;
  shadow->darkness_ratio = darkness_ratio;
  shadow->blur = blur; /* dummy */
  rkglResetViewvolume();
  rkglResetViewframe();

  /* assign texture for shadow map. */
  glGenTextures( 1, &shadow->texid );
  glBindTexture( GL_TEXTURE_2D, shadow->texid );
  glTexImage2D( GL_TEXTURE_2D, 0, GL_DEPTH_COMPONENT, width, height, 0, GL_DEPTH_COMPONENT, GL_UNSIGNED_BYTE, 0 );
  rkglTextureSetClamp();
  rkglTextureSetFilterLinear();

  /* use framebuffer for high-resolution texture. */
  glGenFramebuffersEXT( 1, &shadow->fb );
  glBindFramebufferEXT( GL_FRAMEBUFFER_EXT, shadow->fb );
  glFramebufferTexture2DEXT( GL_FRAMEBUFFER_EXT, GL_DEPTH_ATTACHMENT_EXT, GL_TEXTURE_2D, shadow->texid, 0 );
  glDrawBuffer( GL_NONE );
  glReadBuffer( GL_NONE );
  if( glCheckFramebufferStatusEXT( GL_FRAMEBUFFER_EXT ) != GL_FRAMEBUFFER_COMPLETE_EXT )
    ZRUNWARN( "the current framebuffer status is unsupported" );
  glBindFramebufferEXT( GL_FRAMEBUFFER_EXT, 0 );

  rkglShadowEnableAntiZFighting( shadow );
}

GLuint rkglShadowInit(rkglShadow *shadow, int width, int height, double radius, double darkness_ratio, double blur)
{
  _rkglShadowInit( shadow, width, height, radius, darkness_ratio, blur );

  glTexParameteri( GL_TEXTURE_2D, GL_TEXTURE_COMPARE_MODE, GL_COMPARE_R_TO_TEXTURE );
  glTexParameteri( GL_TEXTURE_2D, GL_TEXTURE_COMPARE_FUNC, GL_LEQUAL );
  glTexParameteri( GL_TEXTURE_2D, GL_DEPTH_TEXTURE_MODE, GL_ALPHA );
  glAlphaFunc( GL_GEQUAL, 0.5f );

  glBindTexture( GL_TEXTURE_2D, shadow->texid );
  rkglTextureGenProjectionEye();
  glBindTexture( GL_TEXTURE_2D, 0 );
  return ( shadow->shader_program = 0 );
}

/* distance of a point light that approximates a directional light in shadow mapping,
 * relative to the radius of the shadowed area. */
#define RKGL_SHADOW_DIRECTIONAL_LIGHT_DISTANCE 100.0

static void _rkglShadowSetLight(rkglShadow *shadow, rkglLight *light)
{
  double p[3], d, s = 1;

  d = sqrt( zSqr(light->pos[0]) + zSqr(light->pos[1]) + zSqr(light->pos[2]) );
  if( light->pos[3] == 0 && d > 0 ){ /* a directional light is approximated by a distant point light */
    s = RKGL_SHADOW_DIRECTIONAL_LIGHT_DISTANCE * shadow->radius / d;
    d = RKGL_SHADOW_DIRECTIONAL_LIGHT_DISTANCE * shadow->radius;
  }
  p[0] = light->pos[0] * s;
  p[1] = light->pos[1] * s;
  p[2] = light->pos[2] * s;
  gluPerspective( 2*zRad2Deg( atan2( shadow->radius, d ) ),
    (GLdouble)shadow->width/shadow->height, d*0.1, d*10 + shadow->radius );
  gluLookAt( p[0], p[1], p[2], 0.0, 0.0, 0.0, p[1] - p[2], p[2] - p[0], p[0] - p[1] );
  glGetDoublev( GL_MODELVIEW_MATRIX, shadow->_lightview );
}

static void _rkglShadowMap(rkglShadow *shadow, rkglCamera *cam, rkglLight *light, void (* scene)(void))
{
  glBindFramebufferEXT( GL_FRAMEBUFFER_EXT, shadow->fb );

  glDisable( GL_SCISSOR_TEST );
  glClear( GL_DEPTH_BUFFER_BIT );
  glViewport( 0, 0, shadow->width, shadow->height );
  rkglResetViewvolume();
  rkglResetViewframe();
  _rkglShadowSetLight( shadow, light );

  glColorMask( GL_FALSE, GL_FALSE, GL_FALSE, GL_FALSE );
  glDisable( GL_LIGHTING );
  glCullFace( GL_FRONT );
  if( shadow->antizfighting ){
    glEnable( GL_POLYGON_OFFSET_FILL );
    rkglTextureOffsetShadow();
    scene();
    glDisable( GL_POLYGON_OFFSET_FILL );
  } else{
    scene();
  }
  glBindFramebufferEXT( GL_FRAMEBUFFER_EXT, 0 );
}

static void _rkglShadowResetProjection(rkglShadow *shadow, rkglCamera *cam, rkglLight *light)
{
  glEnable( GL_SCISSOR_TEST );
  rkglCameraLoadViewport( cam );
  rkglCameraLoadViewvolume( cam );
  glColorMask( GL_TRUE, GL_TRUE, GL_TRUE, GL_TRUE );
  glEnable( GL_LIGHTING );
  glCullFace( GL_BACK );

  rkglClear();
  rkglCameraPut( cam );
  rkglLightPut( light );
}

static void _rkglShadowPut(rkglShadow *shadow, rkglCamera *cam, rkglLight *light, void (* scene)(void))
{
  GLfloat dim[4], blk[4];

  _rkglShadowResetProjection( shadow, cam, light );
  /* shadowy lighting */
  dim[0] = light->diffuse[0] * shadow->darkness_ratio;
  dim[1] = light->diffuse[1] * shadow->darkness_ratio;
  dim[2] = light->diffuse[2] * shadow->darkness_ratio;
  dim[3] = 1.0;
  blk[0] = light->specular[0] * shadow->darkness_ratio;
  blk[1] = light->specular[1] * shadow->darkness_ratio;
  blk[2] = light->specular[2] * shadow->darkness_ratio;
  blk[3] = 1.0;
  glLightfv( light->id, GL_DIFFUSE, dim );
  glLightfv( light->id, GL_SPECULAR, blk );
  scene();
}

static void _rkglShadowXformMap(rkglShadow *shadow, rkglCamera *cam)
{
  GLdouble viewframe[16];

  rkglGetViewframe( viewframe );
  glMatrixMode( GL_TEXTURE );
  glLoadIdentity();
  glTranslated( 0.5, 0.5, 0.5 );
  glScaled( 0.5, 0.5, 0.5 );
  glMultMatrixd( shadow->_lightview );
  rkglMultInvMatrixd( viewframe );
}

static void _rkglShadowSunnyside(rkglShadow *shadow, rkglCamera *cam, rkglLight *light, void (* scene)(void))
{
  _rkglShadowXformMap( shadow, cam );
  glMatrixMode( GL_MODELVIEW );
  rkglLightLoad( light );

  glBindTexture( GL_TEXTURE_2D, shadow->texid );
  rkglTextureEnableProjection();
  glEnable( GL_ALPHA_TEST );
  glDepthFunc( GL_LEQUAL );
  scene();
  glDepthFunc( GL_LESS );
  glDisable( GL_ALPHA_TEST );
  rkglTextureDisableProjection();
  glBindTexture( GL_TEXTURE_2D, 0 );
}

void rkglShadowDraw(rkglShadow *shadow, rkglCamera *cam, rkglLight *light, void (* scene)(void))
{
  /* create shadow texture */
  _rkglShadowMap( shadow, cam, light, scene );
  /* draw base image as shadow */
  _rkglShadowPut( shadow, cam, light, scene );
  /* draw sunnyside */
  _rkglShadowSunnyside( shadow, cam, light, scene );
}

#ifdef __ROKI_GL_USE_GLEW
/* shadow map using GLSL */

GLuint rkglShadowInitGLSL(rkglShadow *shadow, int width, int height, double radius, double darkness_ratio, double blur)
{
  _rkglShadowInit( shadow, width, height, radius, darkness_ratio, blur );

  glTexParameteri( GL_TEXTURE_2D, GL_TEXTURE_COMPARE_MODE, GL_COMPARE_R_TO_TEXTURE );
  glTexParameteri( GL_TEXTURE_2D, GL_TEXTURE_COMPARE_FUNC, GL_LEQUAL );
  glTexParameteri( GL_TEXTURE_2D, GL_DEPTH_TEXTURE_MODE, GL_LUMINANCE );

  return ( shadow->shader_program = rkglShaderCreateShadow() );
}

static void _rkglShadowPutGLSL(rkglShadow *shadow, rkglCamera *cam, rkglLight *light, void (* scene)(void))
{
  _rkglShadowResetProjection( shadow, cam, light );
  _rkglShadowXformMap( shadow, cam );

  glMatrixMode( GL_MODELVIEW );
  glEnable( GL_TEXTURE_2D );
  glUseProgram( shadow->shader_program );
  rkglShaderSetShadowMap( shadow->shader_program, 0 );
  rkglShaderSetShadowDarknessRatio( shadow->shader_program, shadow->darkness_ratio );
  rkglShaderSetShadowBlur( shadow->shader_program, shadow->blur );
  scene();
  glDisable( GL_TEXTURE_2D );
  glUseProgram( 0 );
}

void rkglShadowDrawGLSL(rkglShadow *shadow, rkglCamera *cam, rkglLight *light, void (* scene)(void))
{
  /* create shadow texture */
  _rkglShadowMap( shadow, cam, light, scene );
  /* draw image with shadow */
  _rkglShadowPutGLSL( shadow, cam, light, scene );
}

/* planar mirror reflection using GLSL */

GLuint rkglMirrorInitGLSL(rkglMirror *mirror, int width, int height, double reflectivity, double roughness)
{
  mirror->width = width;
  mirror->height = height;
  zVec3DCopy( ZVEC3DZ, &mirror->norm );
  mirror->offset = 0;
  rkglMirrorSetReflectivity( mirror, reflectivity );
  rkglMirrorSetRoughness( mirror, roughness );

  /* texture of reflected image, which is mipmapped for blurring */
  glGenTextures( 1, &mirror->texid );
  glBindTexture( GL_TEXTURE_2D, mirror->texid );
  glTexImage2D( GL_TEXTURE_2D, 0, GL_RGBA8, width, height, 0, GL_RGBA, GL_UNSIGNED_BYTE, 0 );
  glTexParameteri( GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE );
  glTexParameteri( GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE );
  glTexParameteri( GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR );
  glTexParameteri( GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR );
  glGenerateMipmapEXT( GL_TEXTURE_2D );
  /* texture of depth of reflected image */
  glGenTextures( 1, &mirror->depthid );
  glBindTexture( GL_TEXTURE_2D, mirror->depthid );
  glTexImage2D( GL_TEXTURE_2D, 0, GL_DEPTH_COMPONENT24, width, height, 0, GL_DEPTH_COMPONENT, GL_UNSIGNED_INT, 0 );
  glTexParameteri( GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE );
  glTexParameteri( GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE );
  glTexParameteri( GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST );
  glTexParameteri( GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST );
  glTexParameteri( GL_TEXTURE_2D, GL_TEXTURE_COMPARE_MODE, GL_NONE );
  glBindTexture( GL_TEXTURE_2D, 0 );

  glGenFramebuffersEXT( 1, &mirror->fb );
  glBindFramebufferEXT( GL_FRAMEBUFFER_EXT, mirror->fb );
  glFramebufferTexture2DEXT( GL_FRAMEBUFFER_EXT, GL_COLOR_ATTACHMENT0_EXT, GL_TEXTURE_2D, mirror->texid, 0 );
  glFramebufferTexture2DEXT( GL_FRAMEBUFFER_EXT, GL_DEPTH_ATTACHMENT_EXT, GL_TEXTURE_2D, mirror->depthid, 0 );
  if( glCheckFramebufferStatusEXT( GL_FRAMEBUFFER_EXT ) != GL_FRAMEBUFFER_COMPLETE_EXT )
    ZRUNWARN( "the current framebuffer status is unsupported" );
  glBindFramebufferEXT( GL_FRAMEBUFFER_EXT, 0 );

  return ( mirror->shader_program = rkglShaderCreateMirror() );
}

void rkglMirrorSetPlane(rkglMirror *mirror, const zVec3D *point, const zVec3D *norm)
{
  if( zVec3DNormalize( norm, 0, &mirror->norm ) == 0 ){
    ZRUNWARN( "invalid normal vector of a mirror plane" );
    zVec3DCopy( ZVEC3DZ, &mirror->norm );
  }
  mirror->offset = zVec3DInnerProd( &mirror->norm, point );
}

/* mirror plane in the eye frame, where the reflective side is positive. */
static void _rkglMirrorPlaneEye(rkglMirror *mirror, const double viewframe[16], double plane[4])
{
  int i;

  for( i=0; i<3; i++ )
    plane[i] = viewframe[i] * mirror->norm.e[0] + viewframe[4+i] * mirror->norm.e[1] + viewframe[8+i] * mirror->norm.e[2];
  plane[3] = -( plane[0] * viewframe[12] + plane[1] * viewframe[13] + plane[2] * viewframe[14] ) - mirror->offset;
}

/* modify the near clipping plane of a projection matrix to a given plane in the eye frame,
 * based on E. Lengyel, Oblique View Frustum Depth Projection and Clipping, 2005. */
static bool _rkglMirrorObliqueProjection(double proj[16], const double plane[4])
{
  double v[4], q[4], s;
  int i;

  v[0] = plane[0] > 0 ? 1 : ( plane[0] < 0 ? -1 : 0 );
  v[1] = plane[1] > 0 ? 1 : ( plane[1] < 0 ? -1 : 0 );
  v[2] = v[3] = 1;
  if( !rkglXformInvProjectiond( proj, v, q ) ) return false;
  if( zIsTiny( ( s = plane[0]*q[0] + plane[1]*q[1] + plane[2]*q[2] + plane[3]*q[3] ) ) ) return false;
  for( s=2.0/s, i=0; i<4; i++ )
    proj[i*4+2] = plane[i] * s - proj[i*4+3];
  return true;
}

/* reflection matrix about the mirror plane. */
static void _rkglMirrorReflectionMatrix(rkglMirror *mirror, double m[16])
{
  int i, j;

  for( j=0; j<3; j++ ){
    for( i=0; i<3; i++ )
      m[j*4+i] = ( i == j ? 1.0 : 0.0 ) - 2 * mirror->norm.e[i] * mirror->norm.e[j];
    m[j*4+3] = 0;
    m[12+j] = 2 * mirror->offset * mirror->norm.e[j];
  }
  m[15] = 1;
}

void rkglMirrorReflectGLSL(rkglMirror *mirror, rkglCamera *cam, rkglLight *light, void (* scene)(void))
{
  double viewframe[16], plane[4], clip[4], proj[16], projinv[16], r[16];
  int i;

  glBindFramebufferEXT( GL_FRAMEBUFFER_EXT, mirror->fb );
  glDisable( GL_SCISSOR_TEST );
  glViewport( 0, 0, mirror->width, mirror->height );
  glClearColor( cam->background[0], cam->background[1], cam->background[2], cam->background[3] );
  rkglClear();

  rkglCameraPut( cam );
  rkglGetViewframe( viewframe );
  _rkglMirrorPlaneEye( mirror, viewframe, plane );
  for( i=0; i<4; i++ ){
    mirror->_plane[i] = plane[i];
    clip[i] = -plane[i]; /* clip the real side */
  }
  memcpy( proj, cam->_viewvolume, sizeof(double)*16 );
  /* the camera has to be on the reflective side */
  if( ( mirror->_active = clip[3] < 0 && _rkglMirrorObliqueProjection( proj, clip ) && rkglInvProjectiond( proj, projinv ) ) ){
    for( i=0; i<16; i++ ) mirror->_projinv[i] = projinv[i];
    glMatrixMode( GL_PROJECTION );
    glLoadMatrixd( proj );
    glMatrixMode( GL_MODELVIEW );
    _rkglMirrorReflectionMatrix( mirror, r );
    glMultMatrixd( r );
    rkglLightPut( light );
    glFrontFace( GL_CW ); /* reflection inverts the orientation of faces */
    scene();
    glFrontFace( GL_CCW );
  }
  glBindFramebufferEXT( GL_FRAMEBUFFER_EXT, 0 );
  glBindTexture( GL_TEXTURE_2D, mirror->texid );
  glGenerateMipmapEXT( GL_TEXTURE_2D );
  glBindTexture( GL_TEXTURE_2D, 0 );
  /* restore the camera */
  glEnable( GL_SCISSOR_TEST );
  rkglCameraLoadViewport( cam );
  rkglCameraLoadViewvolume( cam );
  glMatrixMode( GL_MODELVIEW );
}

void rkglMirrorPutGLSL(rkglMirror *mirror, void (* surface)(void))
{
  if( !mirror->_active ){ /* viewed from the back side */
    surface();
    return;
  }
  glUseProgram( mirror->shader_program );
  rkglTextureBindUnit( 1, mirror->depthid );
  rkglTextureBindUnit( 0, mirror->texid );
  rkglShaderSetMirrorSampler( mirror->shader_program, 0 );
  rkglShaderSetMirrorDepthSampler( mirror->shader_program, 1 );
  rkglShaderSetMirrorReflectivity( mirror->shader_program, mirror->reflectivity );
  rkglShaderSetMirrorRoughness( mirror->shader_program, mirror->roughness );
  glUniformMatrix4fv( glGetUniformLocation( mirror->shader_program, "mirror_proj_inv" ), 1, GL_FALSE, mirror->_projinv );
  glUniform4fv( glGetUniformLocation( mirror->shader_program, "mirror_plane" ), 1, mirror->_plane );
  glUniform2f( glGetUniformLocation( mirror->shader_program, "mirror_size" ), mirror->width, mirror->height );
  surface();
  rkglTextureBindUnit( 1, 0 );
  rkglTextureBindUnit( 0, 0 );
  glUseProgram( 0 );
}

void rkglMirrorDrawGLSL(rkglMirror *mirror, rkglCamera *cam, rkglLight *light, void (* scene)(void), void (* surface)(void))
{
  /* create reflected image */
  rkglMirrorReflectGLSL( mirror, cam, light, scene );
  /* draw objects */
  rkglClear();
  rkglCameraPut( cam );
  rkglLightPut( light );
  scene();
  /* draw mirror surface */
  rkglMirrorPutGLSL( mirror, surface );
}

void rkglMirrorDeleteGLSL(rkglMirror *mirror)
{
  glDeleteFramebuffersEXT( 1, &mirror->fb );
  glDeleteTextures( 1, &mirror->texid );
  glDeleteTextures( 1, &mirror->depthid );
  glDeleteProgram( mirror->shader_program );
}

#endif /* __ROKI_GL_USE_GLEW */
