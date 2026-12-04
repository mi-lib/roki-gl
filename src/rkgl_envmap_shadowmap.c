/* RoKi-GL - Robot Kinetics library: visualization using OpenGL
 * Copyright (C) 2000 Tomomichi Sugihara (Zhidao)
 *
 * rkgl_envmap_shadowmap - environment mapping: shadow mapping.
 */

#include <roki_gl/rkgl_envmap.h>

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
