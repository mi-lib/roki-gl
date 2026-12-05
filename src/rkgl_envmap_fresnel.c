/* RoKi-GL - Robot Kinetics library: visualization using OpenGL
 * Copyright (C) 2000 Tomomichi Sugihara (Zhidao)
 *
 * rkgl_envmap_fresnel - environment mapping: reflection and refraction of a shape with a cube map.
 */

#include <roki_gl/rkgl_envmap.h>

/* reflection and refraction of a shape with a cube map */

/* initialize a Fresnel shape. */
rkglFresnel *rkglFresnelInit(rkglFresnel *fresnel)
{
  zRGBSet( &fresnel->reflectivity, 0, 0, 0 );
  fresnel->transmission = 0;
  fresnel->ior = 1;
  rkglFresnelSetRoughness( fresnel, 0 );
  zVec3DZero( &fresnel->center );
  fresnel->frame = NULL;
  fresnel->shape = NULL;
  fresnel->proxy_enabled = false;
  zAABox3DInit( &fresnel->proxy );
  zVec3DZero( &fresnel->_center );
  fresnel->_list = -1;
  rkglCubeMapInit( &fresnel->cubemap );
  fresnel->shader_program = 0;
  fresnel->_back_program = 0;
  fresnel->_back_texid = 0;
  fresnel->_back_rb = 0;
  fresnel->_back_fb = 0;
  fresnel->_back_width = fresnel->_back_height = 0;
  return fresnel;
}

/* set the reflectivity, the transmission, the index of refraction and the roughness of a Fresnel shape. */
rkglFresnel *rkglFresnelSetOpticalInfo(rkglFresnel *fresnel, const zOpticalInfo *oi)
{
  zRGBCopy( &oi->reflectivity, &fresnel->reflectivity );
  fresnel->transmission = oi->transmission;
  fresnel->ior = oi->ior;
  rkglFresnelSetRoughness( fresnel, oi->roughness );
  return fresnel;
}

/* center of a shape in its local frame, which is the mean of the vertices for a polyhedron
 * since the barycenter of an open polyhedron is not defined. */
static zVec3D *_rkglShapeCenter(const zShape3D *shape, zVec3D *center)
{
  zPH3D *ph;
  int i;

  if( strcmp( shape->com->typestr, "polyhedron" ) != 0 )
    return zShape3DBarycenter( shape, center );
  zVec3DZero( center );
  if( zPH3DVertNum( ( ph = zShape3DPH(shape) ) ) == 0 ) return center;
  for( i=0; i<zPH3DVertNum(ph); i++ )
    zVec3DAddDRC( center, zPH3DVert(ph,i) );
  return zVec3DDivDRC( center, zPH3DVertNum(ph) );
}

/* set the shape of a Fresnel shape. */
rkglFresnel *rkglFresnelSetShape(rkglFresnel *fresnel, zFrame3D *frame, zShape3D *shape)
{
  if( !rkglShapeIsFresnel( shape ) ) return NULL;
  fresnel->frame = frame;
  fresnel->shape = shape;
  _rkglShapeCenter( shape, &fresnel->_center );
  rkglFresnelSetOpticalInfo( fresnel, zShape3DOptic(shape) );
  rkglFresnelUpdateCenter( fresnel );
  return fresnel;
}

/* update the center of the cube map of a Fresnel shape according to the frame. */
void rkglFresnelUpdateCenter(rkglFresnel *fresnel)
{
  if( fresnel->frame )
    zXform3D( fresnel->frame, &fresnel->_center, &fresnel->center );
  else
    zVec3DCopy( &fresnel->_center, &fresnel->center );
}

/* set a proxy of the surroundings of a Fresnel shape. */
void rkglFresnelSetProxy(rkglFresnel *fresnel, const zAABox3D *proxy)
{
  if( ( fresnel->proxy_enabled = proxy ? true : false ) )
    zAABox3DCopy( proxy, &fresnel->proxy );
}

/* array of Fresnel shapes, which assumes a single GL context */
static rkglFresnelArray __rkgl_fresnel_array;

/* capacity of the array of Fresnel shapes. */
int rkglFresnelArrayCapacity(void){ return zArrayCapacity( &__rkgl_fresnel_array ); }

/* number of Fresnel shapes in use. */
int rkglFresnelArraySize(void){ return zArraySize( &__rkgl_fresnel_array ); }

/* a Fresnel shape in the array. */
rkglFresnel *rkglFresnelArrayElem(int i){ return zArrayElem( &__rkgl_fresnel_array, i ); }

/* find a Fresnel shape made from a shape in the array. */
rkglFresnel *rkglFresnelArrayFindShape(const zShape3D *shape)
{
  int i;

  for( i=0; i<zArraySize(&__rkgl_fresnel_array); i++ )
    if( zArrayElemNC(&__rkgl_fresnel_array,i)->shape == shape )
      return zArrayElemNC(&__rkgl_fresnel_array,i);
  return NULL;
}

#ifdef __ROKI_GL_USE_GLEW
/* reflection and refraction of a shape using GLSL */

/* create a Fresnel shape. */
bool rkglFresnelCreate(rkglFresnel *fresnel, int size)
{
  bool ret = true;

  rkglFresnelInit( fresnel );
  if( !rkglCubeMapCreate( &fresnel->cubemap, size ) ) ret = false;
  if( ( fresnel->shader_program = rkglShaderCreateFresnel() ) == 0 ) ret = false;
  /* the back surface is not drawn without floating-point textures, where refraction is
   * computed only at the front surface */
  if( ( GLEW_VERSION_3_0 || GLEW_ARB_texture_float ) &&
      ( fresnel->_back_program = rkglShaderCreateFresnelBack() ) == 0 ) ret = false;
  return ret;
}

/* destroy the buffers of the back surface of a Fresnel shape. */
static void _rkglFresnelDestroyBack(rkglFresnel *fresnel)
{
  if( fresnel->_back_fb != 0 ) glDeleteFramebuffersEXT( 1, &fresnel->_back_fb );
  if( fresnel->_back_rb != 0 ) glDeleteRenderbuffersEXT( 1, &fresnel->_back_rb );
  if( fresnel->_back_texid != 0 ) glDeleteTextures( 1, &fresnel->_back_texid );
  fresnel->_back_fb = fresnel->_back_rb = fresnel->_back_texid = 0;
  fresnel->_back_width = fresnel->_back_height = 0;
}

/* create the buffers of the back surface of a Fresnel shape with a size, if they are smaller. */
static bool _rkglFresnelCreateBack(rkglFresnel *fresnel, int width, int height)
{
  GLint fb_prev;
  bool ret = true;

  if( width <= fresnel->_back_width && height <= fresnel->_back_height ) return true;
  width = zMax( width, fresnel->_back_width );
  height = zMax( height, fresnel->_back_height );
  _rkglFresnelDestroyBack( fresnel );
  fresnel->_back_width = width;
  fresnel->_back_height = height;
  /* normal vector and depth in the eye frame */
  glGenTextures( 1, &fresnel->_back_texid );
  glBindTexture( GL_TEXTURE_2D, fresnel->_back_texid );
  glTexImage2D( GL_TEXTURE_2D, 0, GL_RGBA32F_ARB, width, height, 0, GL_RGBA, GL_FLOAT, 0 );
  glTexParameteri( GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE );
  glTexParameteri( GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE );
  glTexParameteri( GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST );
  glTexParameteri( GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST );
  glBindTexture( GL_TEXTURE_2D, 0 );
  /* renderbuffer for depth */
  glGenRenderbuffersEXT( 1, &fresnel->_back_rb );
  glBindRenderbufferEXT( GL_RENDERBUFFER_EXT, fresnel->_back_rb );
  glRenderbufferStorageEXT( GL_RENDERBUFFER_EXT, GL_DEPTH_COMPONENT24, width, height );
  glBindRenderbufferEXT( GL_RENDERBUFFER_EXT, 0 );
  /* framebuffer */
  glGetIntegerv( GL_FRAMEBUFFER_BINDING_EXT, &fb_prev );
  glGenFramebuffersEXT( 1, &fresnel->_back_fb );
  glBindFramebufferEXT( GL_FRAMEBUFFER_EXT, fresnel->_back_fb );
  glFramebufferTexture2DEXT( GL_FRAMEBUFFER_EXT, GL_COLOR_ATTACHMENT0_EXT, GL_TEXTURE_2D, fresnel->_back_texid, 0 );
  glFramebufferRenderbufferEXT( GL_FRAMEBUFFER_EXT, GL_DEPTH_ATTACHMENT_EXT, GL_RENDERBUFFER_EXT, fresnel->_back_rb );
  if( glCheckFramebufferStatusEXT( GL_FRAMEBUFFER_EXT ) != GL_FRAMEBUFFER_COMPLETE_EXT ){
    ZRUNWARN( "the framebuffer of the back surface is unsupported, refraction computed only at the front surface" );
    ret = false;
  }
  glBindFramebufferEXT( GL_FRAMEBUFFER_EXT, fb_prev );
  if( !ret ){
    _rkglFresnelDestroyBack( fresnel );
    glDeleteProgram( fresnel->_back_program );
    fresnel->_back_program = 0;
  }
  return ret;
}

/* draw the back surface of a Fresnel shape with the current view to the texture, where the viewport
 * is stored in viewport. */
static bool _rkglFresnelDrawBack(rkglFresnel *fresnel, void (* surface)(void), GLint viewport[4])
{
  GLint fb_prev, cullface;
  GLfloat clearcolor[4];
  GLboolean cull, blend, scissor;

  glGetIntegerv( GL_VIEWPORT, viewport );
  if( fresnel->_back_program == 0 ||
      !_rkglFresnelCreateBack( fresnel, viewport[2], viewport[3] ) ) return false;
  /* save the states */
  glGetIntegerv( GL_FRAMEBUFFER_BINDING_EXT, &fb_prev );
  glGetFloatv( GL_COLOR_CLEAR_VALUE, clearcolor );
  glGetIntegerv( GL_CULL_FACE_MODE, &cullface );
  cull = glIsEnabled( GL_CULL_FACE );
  blend = glIsEnabled( GL_BLEND );
  scissor = glIsEnabled( GL_SCISSOR_TEST );
  /* draw the back surface, where no back surface is marked by a non-negative depth */
  glBindFramebufferEXT( GL_FRAMEBUFFER_EXT, fresnel->_back_fb );
  glViewport( 0, 0, viewport[2], viewport[3] );
  glDisable( GL_SCISSOR_TEST );
  glDisable( GL_BLEND );
  glEnable( GL_CULL_FACE );
  glCullFace( GL_FRONT );
  glClearColor( 0, 0, 0, 0 );
  glClear( GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT );
  glUseProgram( fresnel->_back_program );
  surface();
  glUseProgram( 0 );
  /* restore the states */
  glBindFramebufferEXT( GL_FRAMEBUFFER_EXT, fb_prev );
  glViewport( viewport[0], viewport[1], viewport[2], viewport[3] );
  glClearColor( clearcolor[0], clearcolor[1], clearcolor[2], clearcolor[3] );
  glCullFace( cullface );
  if( !cull ) glDisable( GL_CULL_FACE );
  if( blend ) glEnable( GL_BLEND );
  if( scissor ) glEnable( GL_SCISSOR_TEST );
  return true;
}

/* destroy a Fresnel shape. */
void rkglFresnelDestroy(rkglFresnel *fresnel)
{
  rkglCubeMapDestroy( &fresnel->cubemap );
  _rkglFresnelDestroyBack( fresnel );
  if( fresnel->shader_program != 0 ) glDeleteProgram( fresnel->shader_program );
  if( fresnel->_back_program != 0 ) glDeleteProgram( fresnel->_back_program );
  if( fresnel->_list >= 0 ) glDeleteLists( fresnel->_list, 1 );
  fresnel->shader_program = 0;
  fresnel->_back_program = 0;
  fresnel->_list = -1;
}

/* render the surroundings of a Fresnel shape to the cube map. */
void rkglFresnelUpdateGLSL(rkglFresnel *fresnel, rkglCamera *cam, rkglLight *light, void (* scene)(void))
{
  rkglCubeMapUpdate( &fresnel->cubemap, cam, light, &fresnel->center, scene );
}

/* angular spread of reflected and refracted images for a roughness r, which is the same with that of
 * planar mirrors (see _rkglMirrorSpread() in rkgl_envmap_mirror.c). the surroundings are blurred by a
 * uniform cone, the half angle of which is a half of the spread, in the shader. */
static double _rkglFresnelSpread(double roughness)
{
  return 4 * roughness * roughness;
}

/* draw the surface of a Fresnel shape with the cube map. */
void rkglFresnelPutGLSL(rkglFresnel *fresnel, void (* surface)(void))
{
  GLint viewport[4];
  bool two_surface;

  two_surface = fresnel->transmission > 0 && _rkglFresnelDrawBack( fresnel, surface, viewport );
  glUseProgram( fresnel->shader_program );
  rkglShaderSetFresnelReflectivity( fresnel->shader_program, &fresnel->reflectivity );
  rkglShaderSetFresnelTransmission( fresnel->shader_program, fresnel->transmission );
  rkglShaderSetFresnelIOR( fresnel->shader_program, fresnel->ior );
  rkglShaderSetFresnelSpread( fresnel->shader_program, _rkglFresnelSpread( fresnel->roughness ) );
  rkglShaderSetFresnelEnvironmentSize( fresnel->shader_program, fresnel->cubemap.size );
  /* the current modelview matrix has to be the viewing transformation */
  rkglShaderSetViewMatTranspose( fresnel->shader_program );
  glActiveTexture( GL_TEXTURE0 );
  rkglCubeMapBind( &fresnel->cubemap );
  rkglShaderSetFresnelEnvironmentSampler( fresnel->shader_program, 0 );
  rkglShaderSetFresnelEnvironmentCenter( fresnel->shader_program, &fresnel->center );
  /* refraction at two surfaces */
  rkglShaderSetUniform1i( fresnel->shader_program, "two_surface", two_surface ? 1 : 0 );
  if( two_surface ){
    glActiveTexture( GL_TEXTURE1 );
    glBindTexture( GL_TEXTURE_2D, fresnel->_back_texid );
    rkglShaderSetFresnelBackSampler( fresnel->shader_program, 1 );
    glUniform4f( glGetUniformLocation( fresnel->shader_program, "back_viewport" ), viewport[0], viewport[1], viewport[2], viewport[3] );
    glUniform2f( glGetUniformLocation( fresnel->shader_program, "back_size" ), fresnel->_back_width, fresnel->_back_height );
    glActiveTexture( GL_TEXTURE0 );
  }
  /* parallax correction with the proxy of the surroundings */
  rkglShaderSetUniform1i( fresnel->shader_program, "parallax", fresnel->proxy_enabled ? 1 : 0 );
  if( fresnel->proxy_enabled ){
    rkglShaderSetUniform3f( fresnel->shader_program, "proxy_min", fresnel->proxy.min.c.x, fresnel->proxy.min.c.y, fresnel->proxy.min.c.z );
    rkglShaderSetUniform3f( fresnel->shader_program, "proxy_max", fresnel->proxy.max.c.x, fresnel->proxy.max.c.y, fresnel->proxy.max.c.z );
  }
  surface();
  if( two_surface ){
    glActiveTexture( GL_TEXTURE1 );
    glBindTexture( GL_TEXTURE_2D, 0 );
    glActiveTexture( GL_TEXTURE0 );
  }
  rkglCubeMapUnbind();
  glUseProgram( 0 );
}

void rkglFresnelDrawGLSL(rkglFresnel *fresnel, rkglCamera *cam, rkglLight *light, void (* scene)(void), void (* surface)(void))
{
  /* render the surroundings */
  rkglFresnelUpdateGLSL( fresnel, cam, light, scene );
  /* draw objects */
  rkglClear();
  rkglCameraPut( cam );
  rkglLightPut( light );
  scene();
  /* draw the surface */
  rkglFresnelPutGLSL( fresnel, surface );
}

/* GLSL-dependent part of the array of Fresnel shapes */

static int __rkgl_fresnel_size = RKGL_CUBEMAP_TEXTURE_SIZE;

/* proxy of the surroundings applied to Fresnel shapes added to the array */
static bool __rkgl_fresnel_proxy_enabled = false;
static zAABox3D __rkgl_fresnel_proxy;

/* create the array of Fresnel shapes. */
bool rkglFresnelArrayCreate(int capacity, int size)
{
  if( zArrayCapacity(&__rkgl_fresnel_array) > 0 ){
    ZRUNWARN( "array of Fresnel shapes already created" );
    return false;
  }
  zArrayAlloc( &__rkgl_fresnel_array, rkglFresnel, capacity > 0 ? capacity : RKGL_FRESNEL_ARRAY_CAPACITY );
  if( zArrayCapacity(&__rkgl_fresnel_array) == 0 ) return false;
  zArraySetSize( &__rkgl_fresnel_array, 0 );
  __rkgl_fresnel_size = size > 0 ? size : RKGL_CUBEMAP_TEXTURE_SIZE;
  return true;
}

/* destroy the array of Fresnel shapes. */
void rkglFresnelArrayDestroy(void)
{
  int i;

  for( i=0; i<zArraySize(&__rkgl_fresnel_array); i++ )
    rkglFresnelDestroy( zArrayElemNC(&__rkgl_fresnel_array,i) );
  zArrayFree( &__rkgl_fresnel_array );
}

/* add a Fresnel shape made from a shape to the array. */
rkglFresnel *rkglFresnelArrayAdd(zFrame3D *frame, zShape3D *shape)
{
  rkglFresnel *fresnel;

  if( zArrayCapacity(&__rkgl_fresnel_array) == 0 || !rkglShapeIsFresnel( shape ) ) return NULL;
  if( ( fresnel = rkglFresnelArrayFindShape( shape ) ) ) return fresnel;
  if( zArraySize(&__rkgl_fresnel_array) == zArrayCapacity(&__rkgl_fresnel_array) ){
    ZRUNWARN( "too many Fresnel shapes (max. %d), %s drawn as a usual shape", zArrayCapacity(&__rkgl_fresnel_array), zName(shape) );
    return NULL;
  }
  fresnel = zArrayElemNC( &__rkgl_fresnel_array, zArraySize(&__rkgl_fresnel_array) );
  if( !rkglFresnelCreate( fresnel, __rkgl_fresnel_size ) ){
    rkglFresnelDestroy( fresnel );
    return NULL;
  }
  rkglFresnelSetShape( fresnel, frame, shape );
  rkglFresnelSetProxy( fresnel, __rkgl_fresnel_proxy_enabled ? &__rkgl_fresnel_proxy : NULL );
  fresnel->_list = rkglBeginList();
  rkglShape( shape, NULL, RKGL_FACE, NULL );
  glEndList();
  zArraySize(&__rkgl_fresnel_array)++;
  return fresnel;
}

/* delete a Fresnel shape made from a shape from the array. */
void rkglFresnelArrayDelete(const zShape3D *shape)
{
  int i;

  for( i=0; i<zArraySize(&__rkgl_fresnel_array); i++ )
    if( zArrayElemNC(&__rkgl_fresnel_array,i)->shape == shape ){
      rkglFresnelDestroy( zArrayElemNC(&__rkgl_fresnel_array,i) );
      zArrayDelete( &__rkgl_fresnel_array, rkglFresnel, i );
      return;
    }
}

/* add Fresnel shapes made from shapes of a multishape to the array. */
void rkglFresnelArrayAddMultiShape(zFrame3D *frame, zMultiShape3D *ms)
{
  int i;

  for( i=0; i<zMultiShape3DShapeNum(ms); i++ )
    rkglFresnelArrayAdd( frame, zMultiShape3DShape(ms,i) );
}

/* delete Fresnel shapes made from shapes of a multishape from the array. */
void rkglFresnelArrayDeleteMultiShape(const zMultiShape3D *ms)
{
  int i;

  for( i=0; i<zMultiShape3DShapeNum(ms); i++ )
    rkglFresnelArrayDelete( zMultiShape3DShape(ms,i) );
}

/* draw the surface of a Fresnel shape. */
static void _rkglFresnelDrawSurface(rkglFresnel *fresnel)
{
  glPushMatrix();
  if( fresnel->frame ) rkglXform( fresnel->frame );
  glCallList( fresnel->_list );
  glPopMatrix();
}

/* the scene and the Fresnel shape being processed, which are referred by callback functions */
static void (* __rkgl_fresnel_scene)(void) = NULL;
static int __rkgl_fresnel_current = -1;

/* the surroundings of the current Fresnel shape, including the surfaces of the other Fresnel shapes and the mirrors. */
static void _rkglFresnelArrayScene(void)
{
  int i;

  __rkgl_fresnel_scene();
  rkglMirrorArrayDrawSurface();
  for( i=0; i<zArraySize(&__rkgl_fresnel_array); i++ )
    if( i != __rkgl_fresnel_current )
      _rkglFresnelDrawSurface( zArrayElemNC(&__rkgl_fresnel_array,i) );
}

/* the surface of the current Fresnel shape. */
static void _rkglFresnelArraySurface(void)
{
  _rkglFresnelDrawSurface( zArrayElemNC(&__rkgl_fresnel_array,__rkgl_fresnel_current) );
}

/* render the surroundings of all Fresnel shapes to the cube maps. */
void rkglFresnelArrayUpdateGLSL(rkglCamera *cam, rkglLight *light, void (* scene)(void))
{
  rkglFresnel *fresnel;

  __rkgl_fresnel_scene = scene;
  for( __rkgl_fresnel_current=0; __rkgl_fresnel_current<zArraySize(&__rkgl_fresnel_array); __rkgl_fresnel_current++ ){
    fresnel = zArrayElemNC( &__rkgl_fresnel_array, __rkgl_fresnel_current );
    rkglFresnelUpdateCenter( fresnel );
    rkglFresnelUpdateGLSL( fresnel, cam, light, _rkglFresnelArrayScene );
  }
  __rkgl_fresnel_current = -1;
  __rkgl_fresnel_scene = NULL;
}

/* draw the surfaces of all Fresnel shapes with the cube maps. */
void rkglFresnelArrayPutGLSL(void)
{
  for( __rkgl_fresnel_current=0; __rkgl_fresnel_current<zArraySize(&__rkgl_fresnel_array); __rkgl_fresnel_current++ )
    rkglFresnelPutGLSL( zArrayElemNC(&__rkgl_fresnel_array,__rkgl_fresnel_current), _rkglFresnelArraySurface );
  __rkgl_fresnel_current = -1;
}

/* draw the surfaces of all Fresnel shapes as usual shapes. */
void rkglFresnelArrayDrawSurface(void)
{
  int i;

  for( i=0; i<zArraySize(&__rkgl_fresnel_array); i++ )
    _rkglFresnelDrawSurface( zArrayElemNC(&__rkgl_fresnel_array,i) );
}

/* set a proxy of the surroundings for all Fresnel shapes. */
void rkglFresnelArraySetProxy(const zAABox3D *proxy)
{
  int i;

  if( ( __rkgl_fresnel_proxy_enabled = proxy ? true : false ) )
    zAABox3DCopy( proxy, &__rkgl_fresnel_proxy );
  for( i=0; i<zArraySize(&__rkgl_fresnel_array); i++ )
    rkglFresnelSetProxy( zArrayElemNC(&__rkgl_fresnel_array,i), proxy );
}

/* enlarge an axis-aligned box to include vertices of a polyhedron. */
static void _rkglAABox3DEnlargePH(zAABox3D *box, bool *is_empty, const zPH3D *ph)
{
  int i;

  for( i=0; i<zPH3DVertNum(ph); i++ ){
    if( *is_empty ){
      zVec3DCopy( zPH3DVert(ph,i), &box->min );
      zVec3DCopy( zPH3DVert(ph,i), &box->max );
      *is_empty = false;
    } else
      zAABox3DEnlarge( box, zPH3DVert(ph,i) );
  }
}

/* set a proxy of the surroundings for the bounding box of multishapes. */
void rkglFresnelArraySetProxyMultiShape(const zMultiShape3D *ms, int num)
{
  zAABox3D box;
  zShape3D *shape, ph;
  bool is_empty = true;
  int i, j;

  zAABox3DInit( &box );
  for( j=0; j<num; j++ )
    for( i=0; i<zMultiShape3DShapeNum(&ms[j]); i++ ){
      shape = zMultiShape3DShape(&ms[j],i);
      if( strcmp( shape->com->typestr, "polyhedron" ) == 0 ){
        _rkglAABox3DEnlargePH( &box, &is_empty, zShape3DPH(shape) );
        continue;
      }
      /* primitives are converted to polyhedra */
      if( !zShape3DClone( shape, &ph, NULL ) ) continue;
      if( zShape3DToPH( &ph ) )
        _rkglAABox3DEnlargePH( &box, &is_empty, zShape3DPH(&ph) );
      zShape3DDestroy( &ph );
    }
  rkglFresnelArraySetProxy( is_empty ? NULL : &box );
}

#endif /* __ROKI_GL_USE_GLEW */
