/* RoKi-GL - Robot Kinetics library: visualization using OpenGL
 * Copyright (C) 2000 Tomomichi Sugihara (Zhidao)
 *
 * rkgl_envmap - environment mapping (reflection/refraction/shadow).
 */

#include <roki_gl/rkgl_envmap.h>

/* cube map for reflection and refraction mapping */

/* near boundary of viewvolume to render the environment */
#define RKGL_CUBEMAP_NEAR 0.1

/* initialize a cube map. */
rkglCubeMap *rkglCubeMapInit(rkglCubeMap *cubemap)
{
  cubemap->size = RKGL_CUBEMAP_TEXTURE_SIZE;
  cubemap->texid = 0;
  cubemap->fb = 0;
  cubemap->rb = 0;
  return cubemap;
}

/* allocate six faces of the currently bound cube map texture. */
static void _rkglCubeMapGenTexture(int size)
{
  int i;

  for( i=0; i<6; i++ )
    glTexImage2D( rkgl_cubemap_id[i], 0, GL_RGBA, size, size, 0, GL_RGBA, GL_UNSIGNED_BYTE, 0 );
  glTexParameteri( GL_TEXTURE_CUBE_MAP, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE );
  glTexParameteri( GL_TEXTURE_CUBE_MAP, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE );
  glTexParameteri( GL_TEXTURE_CUBE_MAP, GL_TEXTURE_WRAP_R, GL_CLAMP_TO_EDGE );
  glTexParameteri( GL_TEXTURE_CUBE_MAP, GL_TEXTURE_MAG_FILTER, GL_LINEAR );
  glTexParameteri( GL_TEXTURE_CUBE_MAP, GL_TEXTURE_MIN_FILTER, GL_LINEAR );
}

/* create a cube map. */
bool rkglCubeMapCreate(rkglCubeMap *cubemap, int size)
{
  GLint fb_prev;
  bool ret = true;

  rkglCubeMapInit( cubemap );
  if( size > 0 ) cubemap->size = size;
  /* cube map texture */
  glGenTextures( 1, &cubemap->texid );
  glBindTexture( GL_TEXTURE_CUBE_MAP, cubemap->texid );
  _rkglCubeMapGenTexture( cubemap->size );
  glBindTexture( GL_TEXTURE_CUBE_MAP, 0 );
  /* renderbuffer for depth shared by all faces */
  glGenRenderbuffersEXT( 1, &cubemap->rb );
  glBindRenderbufferEXT( GL_RENDERBUFFER_EXT, cubemap->rb );
  glRenderbufferStorageEXT( GL_RENDERBUFFER_EXT, GL_DEPTH_COMPONENT, cubemap->size, cubemap->size );
  glBindRenderbufferEXT( GL_RENDERBUFFER_EXT, 0 );
  /* framebuffer */
  glGetIntegerv( GL_FRAMEBUFFER_BINDING_EXT, &fb_prev );
  glGenFramebuffersEXT( 1, &cubemap->fb );
  glBindFramebufferEXT( GL_FRAMEBUFFER_EXT, cubemap->fb );
  glFramebufferRenderbufferEXT( GL_FRAMEBUFFER_EXT, GL_DEPTH_ATTACHMENT_EXT, GL_RENDERBUFFER_EXT, cubemap->rb );
  glFramebufferTexture2DEXT( GL_FRAMEBUFFER_EXT, GL_COLOR_ATTACHMENT0_EXT, rkgl_cubemap_id[0], cubemap->texid, 0 );
  if( glCheckFramebufferStatusEXT( GL_FRAMEBUFFER_EXT ) != GL_FRAMEBUFFER_COMPLETE_EXT ){
    ZRUNWARN( "the current framebuffer status is unsupported" );
    ret = false;
  }
  glBindFramebufferEXT( GL_FRAMEBUFFER_EXT, fb_prev );
  return ret;
}

/* destroy a cube map. */
void rkglCubeMapDestroy(rkglCubeMap *cubemap)
{
  if( cubemap->fb != 0 ) glDeleteFramebuffersEXT( 1, &cubemap->fb );
  if( cubemap->rb != 0 ) glDeleteRenderbuffersEXT( 1, &cubemap->rb );
  if( cubemap->texid != 0 ) glDeleteTextures( 1, &cubemap->texid );
  cubemap->texid = 0;
  cubemap->fb = 0;
  cubemap->rb = 0;
}

#ifdef __cplusplus
#define _vec3D_(x,y,z) { x, y, z }
#else
#define _vec3D_(x,y,z) { { x, y, z } }
#endif /* __cplusplus */

/* update a cube map. */
void rkglCubeMapUpdate(rkglCubeMap *cubemap, rkglCamera *cam, rkglLight *light, const zVec3D *center, void (* draw)(void))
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
  GLint fb_prev;
  int i;

  glGetIntegerv( GL_FRAMEBUFFER_BINDING_EXT, &fb_prev );
  glBindFramebufferEXT( GL_FRAMEBUFFER_EXT, cubemap->fb );
  rkglCameraInit( &view );
  rkglCameraCopyBackground( cam, &view );
  rkglCameraAdjustViewport( &view, 0, 0, cubemap->size, cubemap->size );
  rkglCameraSetViewvolumeZFovy( &view, RKGL_CUBEMAP_NEAR, cam->zfar, 90.0 );
  rkglCameraSetViewvolumeXYPerspective( &view, 1.0 );
  rkglCameraPutViewvolume( &view );
  for( i=0; i<6; i++ ){
    glFramebufferTexture2DEXT( GL_FRAMEBUFFER_EXT, GL_COLOR_ATTACHMENT0_EXT, rkgl_cubemap_id[i], cubemap->texid, 0 );
    rkglClear();
    rkglCameraLookAt( &view,
      center->c.x, center->c.y, center->c.z,
      center->c.x+viewvec[i].c.x, center->c.y+viewvec[i].c.y, center->c.z+viewvec[i].c.z,
      upvec[i].c.x, upvec[i].c.y, upvec[i].c.z );
    rkglCameraPut( &view );
    rkglLightPut( light );
    glPushMatrix();
    draw();
    glPopMatrix();
  }
  glBindFramebufferEXT( GL_FRAMEBUFFER_EXT, fb_prev );
  rkglCameraLoadViewport( cam );
  rkglCameraLoadViewvolume( cam );
}

#undef _vec3D_

/* shadow mapping */

/* initialize parameters for shadow mapping. */
rkglShadow *rkglShadowInit(rkglShadow *shadow)
{
  rkglShadowSetSize( shadow, 1024, 1024 );
  rkglShadowSetRadius( shadow, 1.0 );
  zVec3DZero( &shadow->center );
  rkglShadowSetDarknessRatio( shadow, 0.2 );
  rkglShadowSetBlur( shadow, 0 );
  rkglShadowSetSource( shadow, NULL );
  rkglShadowEnableAntiZFighting( shadow );
  shadow->texid = 0;
  shadow->fb = 0;
  shadow->shader_program = 0;
  return shadow;
}

/* allocate a texture and a framebuffer for a shadow map. */
static bool _rkglShadowCreate(rkglShadow *shadow)
{
  bool ret = true;

  /* assign texture for shadow map. */
  glGenTextures( 1, &shadow->texid );
  glBindTexture( GL_TEXTURE_2D, shadow->texid );
  glTexImage2D( GL_TEXTURE_2D, 0, GL_DEPTH_COMPONENT, shadow->width, shadow->height, 0, GL_DEPTH_COMPONENT, GL_UNSIGNED_BYTE, 0 );
  rkglTextureSetClamp();
  rkglTextureSetFilterLinear();

  /* use framebuffer for high-resolution texture. */
  glGenFramebuffersEXT( 1, &shadow->fb );
  glBindFramebufferEXT( GL_FRAMEBUFFER_EXT, shadow->fb );
  glFramebufferTexture2DEXT( GL_FRAMEBUFFER_EXT, GL_DEPTH_ATTACHMENT_EXT, GL_TEXTURE_2D, shadow->texid, 0 );
  glDrawBuffer( GL_NONE );
  glReadBuffer( GL_NONE );
  if( glCheckFramebufferStatusEXT( GL_FRAMEBUFFER_EXT ) != GL_FRAMEBUFFER_COMPLETE_EXT ){
    ZRUNWARN( "the current framebuffer status is unsupported" );
    ret = false;
  }
  glBindFramebufferEXT( GL_FRAMEBUFFER_EXT, 0 );
  return ret;
}

/* create a shadow map. */
bool rkglShadowCreate(rkglShadow *shadow)
{
  if( !_rkglShadowCreate( shadow ) ) return false;
  glTexParameteri( GL_TEXTURE_2D, GL_TEXTURE_COMPARE_MODE, GL_COMPARE_R_TO_TEXTURE );
  glTexParameteri( GL_TEXTURE_2D, GL_TEXTURE_COMPARE_FUNC, GL_LEQUAL );
  glTexParameteri( GL_TEXTURE_2D, GL_DEPTH_TEXTURE_MODE, GL_ALPHA );
  glAlphaFunc( GL_GEQUAL, 0.5f );
  rkglTextureGenProjectionEye();
  glBindTexture( GL_TEXTURE_2D, 0 );
  return true;
}

/* destroy a shadow map. */
void rkglShadowDestroy(rkglShadow *shadow)
{
#ifdef __ROKI_GL_USE_GLEW
  if( shadow->shader_program != 0 ) glDeleteProgram( shadow->shader_program );
#endif /* __ROKI_GL_USE_GLEW */
  if( shadow->fb != 0 ) glDeleteFramebuffersEXT( 1, &shadow->fb );
  if( shadow->texid != 0 ) glDeleteTextures( 1, &shadow->texid );
  shadow->texid = 0;
  shadow->fb = 0;
  shadow->shader_program = 0;
}

/* distance of a point light that approximates a directional light in shadow mapping,
 * relative to the radius of the shadowed area. */
#define RKGL_SHADOW_DIRECTIONAL_LIGHT_DISTANCE 100.0

/* set the view from the light source toward the center of the shadowed area. */
static void _rkglShadowSetLight(rkglShadow *shadow)
{
  zVec3D eye, v;
  double d;

  zVec3DCreate( &v, shadow->source->pos[0], shadow->source->pos[1], shadow->source->pos[2] );
  if( shadow->source->pos[3] == 0 ){ /* a directional light is approximated by a distant point light */
    if( ( d = zVec3DNorm( &v ) ) > 0 )
      zVec3DMulDRC( &v, RKGL_SHADOW_DIRECTIONAL_LIGHT_DISTANCE * shadow->radius / d );
    zVec3DAdd( &shadow->center, &v, &eye );
  } else{
    zVec3DCopy( &v, &eye );
    zVec3DSubDRC( &v, &shadow->center );
  }
  d = zVec3DNorm( &v );
  gluPerspective( 2*zRad2Deg( atan2( shadow->radius, d ) ),
    (GLdouble)shadow->width/shadow->height, d*0.1, d*10 + shadow->radius );
  /* the up vector is the z-axis unless the light source is right above or below the center */
  if( zIsTiny( sqrt( zSqr(v.c.x) + zSqr(v.c.y) ) / d ) )
    gluLookAt( eye.c.x, eye.c.y, eye.c.z, shadow->center.c.x, shadow->center.c.y, shadow->center.c.z, 1, 0, 0 );
  else
    gluLookAt( eye.c.x, eye.c.y, eye.c.z, shadow->center.c.x, shadow->center.c.y, shadow->center.c.z, 0, 0, 1 );
  glGetDoublev( GL_MODELVIEW_MATRIX, shadow->_lightview );
}

static void _rkglShadowMap(rkglShadow *shadow, void (* scene)(void))
{
  glBindFramebufferEXT( GL_FRAMEBUFFER_EXT, shadow->fb );

  glDisable( GL_SCISSOR_TEST );
  glClear( GL_DEPTH_BUFFER_BIT );
  glViewport( 0, 0, shadow->width, shadow->height );
  rkglResetViewvolume();
  rkglResetViewframe();
  _rkglShadowSetLight( shadow );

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

static void _rkglShadowResetProjection(rkglShadow *shadow, rkglCamera *cam)
{
  glEnable( GL_SCISSOR_TEST );
  rkglCameraLoadViewport( cam );
  rkglCameraLoadViewvolume( cam );
  glColorMask( GL_TRUE, GL_TRUE, GL_TRUE, GL_TRUE );
  glEnable( GL_LIGHTING );
  glCullFace( GL_BACK );

  rkglClear();
  rkglCameraPut( cam );
  if( shadow->source ) rkglLightPut( shadow->source );
}

static void _rkglShadowPut(rkglShadow *shadow, rkglCamera *cam, void (* scene)(void))
{
  GLfloat dim[4], blk[4];

  _rkglShadowResetProjection( shadow, cam );
  /* shadowy lighting */
  dim[0] = shadow->source->diffuse[0] * shadow->darkness_ratio;
  dim[1] = shadow->source->diffuse[1] * shadow->darkness_ratio;
  dim[2] = shadow->source->diffuse[2] * shadow->darkness_ratio;
  dim[3] = 1.0;
  blk[0] = shadow->source->specular[0] * shadow->darkness_ratio;
  blk[1] = shadow->source->specular[1] * shadow->darkness_ratio;
  blk[2] = shadow->source->specular[2] * shadow->darkness_ratio;
  blk[3] = 1.0;
  glLightfv( shadow->source->id, GL_DIFFUSE, dim );
  glLightfv( shadow->source->id, GL_SPECULAR, blk );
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

static void _rkglShadowSunnyside(rkglShadow *shadow, rkglCamera *cam, void (* scene)(void))
{
  _rkglShadowXformMap( shadow, cam );
  glMatrixMode( GL_MODELVIEW );
  rkglLightLoad( shadow->source );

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

/* draw a scene without shadows. */
static void _rkglShadowDrawNoShadow(rkglShadow *shadow, rkglCamera *cam, void (* scene)(void))
{
  _rkglShadowResetProjection( shadow, cam );
  scene();
}

/* draw a scene with shadows. */
void rkglShadowDraw(rkglShadow *shadow, rkglCamera *cam, void (* scene)(void))
{
  if( !shadow->source ){
    _rkglShadowDrawNoShadow( shadow, cam, scene );
    return;
  }
  /* create shadow texture */
  _rkglShadowMap( shadow, scene );
  /* draw base image as shadow */
  _rkglShadowPut( shadow, cam, scene );
  /* draw sunnyside */
  _rkglShadowSunnyside( shadow, cam, scene );
}

/* parse ZTK format */

static void *_rkglShadowSizeFromZTK(void *obj, int i, void *arg, ZTK *ztk){
  int w, h;
  w = ZTKInt(ztk);
  h = ZTKInt(ztk);
  rkglShadowSetSize( (rkglShadow*)obj, w, h );
  return obj;
}
static void *_rkglShadowRadiusFromZTK(void *obj, int i, void *arg, ZTK *ztk){
  rkglShadowSetRadius( (rkglShadow*)obj, ZTKDouble(ztk) );
  return obj;
}
static void *_rkglShadowCenterFromZTK(void *obj, int i, void *arg, ZTK *ztk){
  double x, y, z;
  x = ZTKDouble(ztk);
  y = ZTKDouble(ztk);
  z = ZTKDouble(ztk);
  rkglShadowSetCenter( (rkglShadow*)obj, x, y, z );
  return obj;
}
static void *_rkglShadowDarknessFromZTK(void *obj, int i, void *arg, ZTK *ztk){
  rkglShadowSetDarknessRatio( (rkglShadow*)obj, ZTKDouble(ztk) );
  return obj;
}
static void *_rkglShadowBlurFromZTK(void *obj, int i, void *arg, ZTK *ztk){
  rkglShadowSetBlur( (rkglShadow*)obj, ZTKDouble(ztk) );
  return obj;
}
static void *_rkglShadowLightFromZTK(void *obj, int i, void *arg, ZTK *ztk){
  rkglLight *light = NULL;
  if( arg ) light = rkglLightArrayFindByName( (const rkglLightArray*)arg, ZTKVal(ztk) );
  if( !light ) ZRUNWARN( "light %s not found, no shadow cast", ZTKVal(ztk) );
  rkglShadowSetSource( (rkglShadow*)obj, light );
  return obj;
}

static bool _rkglShadowSizeFPrint(FILE *fp, int i, const void *obj){
  fprintf( fp, "%d, %d\n", ((rkglShadow*)obj)->width, ((rkglShadow*)obj)->height );
  return true;
}
static bool _rkglShadowRadiusFPrint(FILE *fp, int i, const void *obj){
  fprintf( fp, "%g\n", ((rkglShadow*)obj)->radius );
  return true;
}
static bool _rkglShadowCenterFPrint(FILE *fp, int i, const void *obj){
  fprintf( fp, "%g, %g, %g\n", ((rkglShadow*)obj)->center.c.x, ((rkglShadow*)obj)->center.c.y, ((rkglShadow*)obj)->center.c.z );
  return true;
}
static bool _rkglShadowDarknessFPrint(FILE *fp, int i, const void *obj){
  fprintf( fp, "%g\n", ((rkglShadow*)obj)->darkness_ratio );
  return true;
}
static bool _rkglShadowBlurFPrint(FILE *fp, int i, const void *obj){
  fprintf( fp, "%g\n", ((rkglShadow*)obj)->blur );
  return true;
}
static bool _rkglShadowLightFPrint(FILE *fp, int i, const void *obj){
  if( !((rkglShadow*)obj)->source || !zNamePtr(((rkglShadow*)obj)->source) ) return false;
  fprintf( fp, "%s\n", zName(((rkglShadow*)obj)->source) );
  return true;
}

static const ZTKPrp __ztk_prp_shadow[] = {
  { ZTK_KEY_ROKIGL_SHADOW_SIZE,     1, _rkglShadowSizeFromZTK,     _rkglShadowSizeFPrint },
  { ZTK_KEY_ROKIGL_SHADOW_RADIUS,   1, _rkglShadowRadiusFromZTK,   _rkglShadowRadiusFPrint },
  { ZTK_KEY_ROKIGL_SHADOW_CENTER,   1, _rkglShadowCenterFromZTK,   _rkglShadowCenterFPrint },
  { ZTK_KEY_ROKIGL_SHADOW_DARKNESS, 1, _rkglShadowDarknessFromZTK, _rkglShadowDarknessFPrint },
  { ZTK_KEY_ROKIGL_SHADOW_BLUR,     1, _rkglShadowBlurFromZTK,     _rkglShadowBlurFPrint },
  { ZTK_KEY_ROKIGL_SHADOW_LIGHT,    1, _rkglShadowLightFromZTK,    _rkglShadowLightFPrint },
};

static void *_rkglShadowFromZTK(void *obj, int i, void *arg, ZTK *ztk){
  rkglLight *light;

  if( !_ZTKEvalKey( obj, arg, ztk, __ztk_prp_shadow ) ) return NULL;
  /* the only light is chosen if no light is specified */
  if( ZTKCountKey( ztk, ZTK_KEY_ROKIGL_SHADOW_LIGHT ) == 0 &&
      arg && zArraySize((rkglLightArray*)arg) == 1 ){
    light = zArrayElemNC((rkglLightArray*)arg,0);
    ZRUNWARN( "light of shadow not specified, the only light %s chosen", zName(light) );
    rkglShadowSetSource( (rkglShadow*)obj, light );
  }
  return obj;
}
static bool _rkglShadowFPrintZTK(FILE *fp, int i, const void *obj){
  rkglShadowFPrintZTK( fp, (const rkglShadow *)obj );
  return true;
}

static const ZTKPrp __ztk_prp_tag_shadow[] = {
  { ZTK_TAG_ROKIGL_SHADOW, 1, _rkglShadowFromZTK, _rkglShadowFPrintZTK },
};

/* read parameters for shadow mapping from a ZTK format processor. */
rkglShadow *rkglShadowFromZTK(rkglShadow *shadow, const rkglLightArray *lightarray, ZTK *ztk)
{
  rkglShadowInit( shadow );
  if( ZTKCountTag( ztk, ZTK_TAG_ROKIGL_SHADOW ) == 0 ) return NULL;
  return (rkglShadow *)_ZTKEvalTag( shadow, (void *)lightarray, ztk, __ztk_prp_tag_shadow );
}

/* print out parameters for shadow mapping to a file. */
void rkglShadowFPrintZTK(FILE *fp, const rkglShadow *shadow)
{
  if( !shadow ) return;
  _ZTKPrpKeyFPrint( fp, shadow, __ztk_prp_shadow );
  fprintf( fp, "\n" );
}

/* read parameters for shadow mapping from a ZTK format file. */
rkglShadow *rkglShadowReadZTK(rkglShadow *shadow, const rkglLightArray *lightarray, const char filename[])
{
  ZTK ztk;

  ZTKInit( &ztk );
  ZTKParse( &ztk, filename );
  shadow = rkglShadowFromZTK( shadow, lightarray, &ztk );
  ZTKDestroy( &ztk );
  return shadow;
}

/* write parameters for shadow mapping to a ZTK format file. */
bool rkglShadowWriteZTK(const rkglShadow *shadow, const char filename[])
{
  FILE *fp;

  if( !( fp = zOpenZTKFile( filename, "w" ) ) ){
    ZOPENERROR( filename );
    return false;
  }
  _ZTKPrpTagFPrint( fp, shadow, __ztk_prp_tag_shadow );
  fclose( fp );
  return true;
}

#ifdef __ROKI_GL_USE_GLEW
/* shadow map using GLSL */

/* create a shadow map and a shader program for shadow mapping with GLSL. */
bool rkglShadowCreateGLSL(rkglShadow *shadow)
{
  if( !_rkglShadowCreate( shadow ) ) return false;
  glTexParameteri( GL_TEXTURE_2D, GL_TEXTURE_COMPARE_MODE, GL_COMPARE_R_TO_TEXTURE );
  glTexParameteri( GL_TEXTURE_2D, GL_TEXTURE_COMPARE_FUNC, GL_LEQUAL );
  glTexParameteri( GL_TEXTURE_2D, GL_DEPTH_TEXTURE_MODE, GL_LUMINANCE );
  glBindTexture( GL_TEXTURE_2D, 0 );
  return ( shadow->shader_program = rkglShaderCreateShadow() ) != 0;
}

static void _rkglShadowPutGLSL(rkglShadow *shadow, rkglCamera *cam, void (* scene)(void))
{
  _rkglShadowResetProjection( shadow, cam );
  _rkglShadowXformMap( shadow, cam );

  glMatrixMode( GL_MODELVIEW );
  glEnable( GL_TEXTURE_2D );
  glBindTexture( GL_TEXTURE_2D, shadow->texid );
  glUseProgram( shadow->shader_program );
  rkglShaderSetShadowMap( shadow->shader_program, 0 );
  rkglShaderSetShadowDarknessRatio( shadow->shader_program, shadow->darkness_ratio );
  rkglShaderSetShadowBlur( shadow->shader_program, shadow->blur );
  rkglShaderSetShadowLightID( shadow->shader_program, shadow->source->id - GL_LIGHT0 );
  scene();
  glUseProgram( 0 );
  glBindTexture( GL_TEXTURE_2D, 0 );
  glDisable( GL_TEXTURE_2D );
}

/* draw a scene with shadows by GLSL. */
void rkglShadowDrawGLSL(rkglShadow *shadow, rkglCamera *cam, void (* scene)(void))
{
  if( !shadow->source ){
    _rkglShadowDrawNoShadow( shadow, cam, scene );
    return;
  }
  /* create shadow texture */
  _rkglShadowMap( shadow, scene );
  /* draw image with shadow */
  _rkglShadowPutGLSL( shadow, cam, scene );
}
#endif /* __ROKI_GL_USE_GLEW */

/* planar mirror reflection */

/* initialize a planar mirror. */
rkglMirror *rkglMirrorInit(rkglMirror *mirror)
{
  mirror->width = mirror->height = RKGL_MIRROR_TEXTURE_SIZE;
  zVec3DCopy( ZVEC3DZ, &mirror->norm );
  mirror->offset = 0;
  rkglMirrorSetReflectivity( mirror, 0, 0, 0 );
  rkglMirrorSetRoughness( mirror, 0 );
  mirror->texid = 0;
  mirror->depthid = 0;
  mirror->fb = 0;
  mirror->shader_program = 0;
  mirror->_active = false;
  return mirror;
}

/* set the reflectivity and the roughness of a mirror for those of optical parameters. */
rkglMirror *rkglMirrorSetOpticalInfo(rkglMirror *mirror, const zOpticalInfo *oi)
{
  zRGBCopy( &oi->reflectivity, &mirror->reflectivity );
  rkglMirrorSetRoughness( mirror, oi->roughness );
  return mirror;
}

/* set the plane of a mirror. */
void rkglMirrorSetPlane(rkglMirror *mirror, const zVec3D *point, const zVec3D *norm)
{
  if( zVec3DNormalize( norm, 0, &mirror->norm ) == 0 ){
    ZRUNWARN( "invalid normal vector of a mirror plane" );
    zVec3DCopy( ZVEC3DZ, &mirror->norm );
  }
  mirror->offset = zVec3DInnerProd( &mirror->norm, point );
}

#ifdef __ROKI_GL_USE_GLEW
/* planar mirror reflection using GLSL */

/* create a planar mirror. */
bool rkglMirrorCreate(rkglMirror *mirror, int width, int height)
{
  GLint fb_prev;
  bool ret = true;

  rkglMirrorInit( mirror );
  if( width > 0 ) mirror->width = width;
  if( height > 0 ) mirror->height = height;
  /* texture of reflected image, which is mipmapped for blurring */
  glGenTextures( 1, &mirror->texid );
  glBindTexture( GL_TEXTURE_2D, mirror->texid );
  glTexImage2D( GL_TEXTURE_2D, 0, GL_RGBA8, mirror->width, mirror->height, 0, GL_RGBA, GL_UNSIGNED_BYTE, 0 );
  glTexParameteri( GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE );
  glTexParameteri( GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE );
  glTexParameteri( GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR );
  glTexParameteri( GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR );
  glGenerateMipmapEXT( GL_TEXTURE_2D );
  /* texture of depth of reflected image */
  glGenTextures( 1, &mirror->depthid );
  glBindTexture( GL_TEXTURE_2D, mirror->depthid );
  glTexImage2D( GL_TEXTURE_2D, 0, GL_DEPTH_COMPONENT24, mirror->width, mirror->height, 0, GL_DEPTH_COMPONENT, GL_UNSIGNED_INT, 0 );
  glTexParameteri( GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE );
  glTexParameteri( GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE );
  glTexParameteri( GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST );
  glTexParameteri( GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST );
  glTexParameteri( GL_TEXTURE_2D, GL_TEXTURE_COMPARE_MODE, GL_NONE );
  glBindTexture( GL_TEXTURE_2D, 0 );
  /* framebuffer */
  glGetIntegerv( GL_FRAMEBUFFER_BINDING_EXT, &fb_prev );
  glGenFramebuffersEXT( 1, &mirror->fb );
  glBindFramebufferEXT( GL_FRAMEBUFFER_EXT, mirror->fb );
  glFramebufferTexture2DEXT( GL_FRAMEBUFFER_EXT, GL_COLOR_ATTACHMENT0_EXT, GL_TEXTURE_2D, mirror->texid, 0 );
  glFramebufferTexture2DEXT( GL_FRAMEBUFFER_EXT, GL_DEPTH_ATTACHMENT_EXT, GL_TEXTURE_2D, mirror->depthid, 0 );
  if( glCheckFramebufferStatusEXT( GL_FRAMEBUFFER_EXT ) != GL_FRAMEBUFFER_COMPLETE_EXT ){
    ZRUNWARN( "the current framebuffer status is unsupported" );
    ret = false;
  }
  glBindFramebufferEXT( GL_FRAMEBUFFER_EXT, fb_prev );
  /* shader program */
  if( ( mirror->shader_program = rkglShaderCreateMirror() ) == 0 ) ret = false;
  return ret;
}

/* destroy a planar mirror. */
void rkglMirrorDestroy(rkglMirror *mirror)
{
  if( mirror->fb != 0 ) glDeleteFramebuffersEXT( 1, &mirror->fb );
  if( mirror->texid != 0 ) glDeleteTextures( 1, &mirror->texid );
  if( mirror->depthid != 0 ) glDeleteTextures( 1, &mirror->depthid );
  if( mirror->shader_program != 0 ) glDeleteProgram( mirror->shader_program );
  mirror->texid = 0;
  mirror->depthid = 0;
  mirror->fb = 0;
  mirror->shader_program = 0;
}

/* spread of reflected images per distance from the mirror plane for a roughness r.
 * the deviation of microfacet slopes is alpha/sqrt(2) with alpha = r^2 (the Beckmann distribution),
 * so that the reflected direction deviates by sqrt(2) alpha. the reflected image is blurred by a
 * uniform disk, whose radial deviation is 1/sqrt(2) of its radius, in the shader. the angle of the
 * radius is a half of the spread, which leads the spread 4 alpha. */
static double _rkglMirrorSpread(double roughness)
{
  return 4 * roughness * roughness;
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
  rkglShaderSetMirrorReflectivity( mirror->shader_program, &mirror->reflectivity );
  rkglShaderSetMirrorSpread( mirror->shader_program, _rkglMirrorSpread( mirror->roughness ) );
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

#endif /* __ROKI_GL_USE_GLEW */
