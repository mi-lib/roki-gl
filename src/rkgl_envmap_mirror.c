/* RoKi-GL - Robot Kinetics library: visualization using OpenGL
 * Copyright (C) 2000 Tomomichi Sugihara (Zhidao)
 *
 * rkgl_envmap_mirror - environment mapping: planar mirror reflection.
 */

#include <roki_gl/rkgl_envmap.h>

/* planar mirror reflection */

/* initialize a planar mirror. */
rkglMirror *rkglMirrorInit(rkglMirror *mirror)
{
  mirror->width = mirror->height = RKGL_MIRROR_TEXTURE_SIZE;
  zVec3DCopy( ZVEC3DZ, &mirror->norm );
  mirror->offset = 0;
  rkglMirrorSetReflectivity( mirror, 0, 0, 0 );
  rkglMirrorSetRoughness( mirror, 0 );
  mirror->frame = NULL;
  mirror->shape = NULL;
  zVec3DZero( &mirror->_point );
  zVec3DCopy( ZVEC3DZ, &mirror->_norm );
  mirror->_list = -1;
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

/* set the shape of a mirror with the plane in the local frame, which is already computed by rkglShapeIsMirror(). */
static rkglMirror *_rkglMirrorSetShape(rkglMirror *mirror, zFrame3D *frame, zShape3D *shape, const zVec3D *point, const zVec3D *norm)
{
  mirror->frame = frame;
  mirror->shape = shape;
  zVec3DCopy( point, &mirror->_point );
  zVec3DCopy( norm, &mirror->_norm );
  rkglMirrorSetOpticalInfo( mirror, zShape3DOptic(shape) );
  rkglMirrorUpdatePlane( mirror );
  return mirror;
}

/* set the shape of a mirror. */
rkglMirror *rkglMirrorSetShape(rkglMirror *mirror, zFrame3D *frame, zShape3D *shape)
{
  zVec3D point, norm;

  return rkglShapeIsMirror( shape, &point, &norm ) ?
    _rkglMirrorSetShape( mirror, frame, shape, &point, &norm ) : NULL;
}

/* update the plane of a mirror according to the frame. */
void rkglMirrorUpdatePlane(rkglMirror *mirror)
{
  zVec3D point, norm;

  if( !mirror->frame ){
    rkglMirrorSetPlane( mirror, &mirror->_point, &mirror->_norm );
    return;
  }
  zXform3D( mirror->frame, &mirror->_point, &point );
  zMulMat3DVec3D( zFrame3DAtt(mirror->frame), &mirror->_norm, &norm );
  rkglMirrorSetPlane( mirror, &point, &norm );
}

/* array of planar mirrors, which assumes a single GL context */
static rkglMirrorArray __rkgl_mirror_array;

/* capacity of the array of mirrors. */
int rkglMirrorArrayCapacity(void){ return zArrayCapacity( &__rkgl_mirror_array ); }

/* number of mirrors in use. */
int rkglMirrorArraySize(void){ return zArraySize( &__rkgl_mirror_array ); }

/* a mirror in the array. */
rkglMirror *rkglMirrorArrayElem(int i){ return zArrayElem( &__rkgl_mirror_array, i ); }

/* find a mirror made from a shape in the array. */
rkglMirror *rkglMirrorArrayFindShape(const zShape3D *shape)
{
  int i;

  for( i=0; i<zArraySize(&__rkgl_mirror_array); i++ )
    if( zArrayElemNC(&__rkgl_mirror_array,i)->shape == shape )
      return zArrayElemNC(&__rkgl_mirror_array,i);
  return NULL;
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
  if( mirror->_list >= 0 ) glDeleteLists( mirror->_list, 1 );
  mirror->_list = -1;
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

/* GLSL-dependent part of the array of planar mirrors */

static int __rkgl_mirror_width = RKGL_MIRROR_TEXTURE_SIZE;
static int __rkgl_mirror_height = RKGL_MIRROR_TEXTURE_SIZE;

/* create the array of mirrors. */
bool rkglMirrorArrayCreate(int capacity, int width, int height)
{
  if( zArrayCapacity(&__rkgl_mirror_array) > 0 ){
    ZRUNWARN( "array of mirrors already created" );
    return false;
  }
  zArrayAlloc( &__rkgl_mirror_array, rkglMirror, capacity > 0 ? capacity : RKGL_MIRROR_ARRAY_CAPACITY );
  if( zArrayCapacity(&__rkgl_mirror_array) == 0 ) return false;
  zArraySetSize( &__rkgl_mirror_array, 0 );
  __rkgl_mirror_width = width > 0 ? width : RKGL_MIRROR_TEXTURE_SIZE;
  __rkgl_mirror_height = height > 0 ? height : RKGL_MIRROR_TEXTURE_SIZE;
  return true;
}

/* destroy the array of mirrors. */
void rkglMirrorArrayDestroy(void)
{
  int i;

  for( i=0; i<zArraySize(&__rkgl_mirror_array); i++ )
    rkglMirrorDestroy( zArrayElemNC(&__rkgl_mirror_array,i) );
  zArrayFree( &__rkgl_mirror_array );
}

/* check if a shape has a positive reflectivity. */
static bool _rkglShapeIsReflective(const zShape3D *shape)
{
  const zOpticalInfo *oi;

  return ( oi = zShape3DOptic(shape) ) &&
    ( oi->reflectivity.r > 0 || oi->reflectivity.g > 0 || oi->reflectivity.b > 0 );
}

/* add a mirror made from a shape to the array. */
rkglMirror *rkglMirrorArrayAdd(zFrame3D *frame, zShape3D *shape)
{
  rkglMirror *mirror;
  zVec3D point, norm;

  if( zArrayCapacity(&__rkgl_mirror_array) == 0 || !_rkglShapeIsReflective( shape ) ) return NULL;
  if( ( mirror = rkglMirrorArrayFindShape( shape ) ) ) return mirror;
  if( !rkglShapeIsMirror( shape, &point, &norm ) ){
    /* a reflective shape other than planar mirrors is drawn by the array of Fresnel shapes if created */
    if( rkglFresnelArrayCapacity() == 0 )
      ZRUNWARN( "a reflective shape %s is not an opaque planar polyhedron, drawn as a usual shape", zName(shape) );
    return NULL;
  }
  if( zArraySize(&__rkgl_mirror_array) == zArrayCapacity(&__rkgl_mirror_array) ){
    ZRUNWARN( "too many mirrors (max. %d), %s drawn as a usual shape", zArrayCapacity(&__rkgl_mirror_array), zName(shape) );
    return NULL;
  }
  mirror = zArrayElemNC( &__rkgl_mirror_array, zArraySize(&__rkgl_mirror_array) );
  if( !rkglMirrorCreate( mirror, __rkgl_mirror_width, __rkgl_mirror_height ) ){
    rkglMirrorDestroy( mirror );
    return NULL;
  }
  _rkglMirrorSetShape( mirror, frame, shape, &point, &norm );
  mirror->_list = rkglBeginList();
  rkglShape( shape, NULL, RKGL_FACE, NULL );
  glEndList();
  zArraySize(&__rkgl_mirror_array)++;
  return mirror;
}

/* delete a mirror made from a shape from the array. */
void rkglMirrorArrayDelete(const zShape3D *shape)
{
  int i;

  for( i=0; i<zArraySize(&__rkgl_mirror_array); i++ )
    if( zArrayElemNC(&__rkgl_mirror_array,i)->shape == shape ){
      rkglMirrorDestroy( zArrayElemNC(&__rkgl_mirror_array,i) );
      zArrayDelete( &__rkgl_mirror_array, rkglMirror, i );
      return;
    }
}

/* add mirrors made from shapes of a multishape to the array. */
void rkglMirrorArrayAddMultiShape(zFrame3D *frame, zMultiShape3D *ms)
{
  int i;

  for( i=0; i<zMultiShape3DShapeNum(ms); i++ )
    rkglMirrorArrayAdd( frame, zMultiShape3DShape(ms,i) );
}

/* delete mirrors made from shapes of a multishape from the array. */
void rkglMirrorArrayDeleteMultiShape(const zMultiShape3D *ms)
{
  int i;

  for( i=0; i<zMultiShape3DShapeNum(ms); i++ )
    rkglMirrorArrayDelete( zMultiShape3DShape(ms,i) );
}

/* draw the surface of a mirror. */
static void _rkglMirrorDrawSurface(rkglMirror *mirror)
{
  glPushMatrix();
  if( mirror->frame ) rkglXform( mirror->frame );
  glCallList( mirror->_list );
  glPopMatrix();
}

/* the scene and the mirror being processed, which are referred by callback functions */
static void (* __rkgl_mirror_scene)(void) = NULL;
static int __rkgl_mirror_current = -1;

/* the scene reflected by the current mirror, including the surfaces of the other mirrors. */
static void _rkglMirrorArrayScene(void)
{
  int i;

  __rkgl_mirror_scene();
  for( i=0; i<zArraySize(&__rkgl_mirror_array); i++ )
    if( i != __rkgl_mirror_current )
      _rkglMirrorDrawSurface( zArrayElemNC(&__rkgl_mirror_array,i) );
  rkglFresnelArrayPutGLSL();
}

/* the surface of the current mirror. */
static void _rkglMirrorArraySurface(void)
{
  _rkglMirrorDrawSurface( zArrayElemNC(&__rkgl_mirror_array,__rkgl_mirror_current) );
}

/* draw reflected images of all mirrors. */
void rkglMirrorArrayReflectGLSL(rkglCamera *cam, rkglLight *light, void (* scene)(void))
{
  rkglMirror *mirror;

  __rkgl_mirror_scene = scene;
  for( __rkgl_mirror_current=0; __rkgl_mirror_current<zArraySize(&__rkgl_mirror_array); __rkgl_mirror_current++ ){
    mirror = zArrayElemNC( &__rkgl_mirror_array, __rkgl_mirror_current );
    rkglMirrorUpdatePlane( mirror );
    rkglMirrorReflectGLSL( mirror, cam, light, _rkglMirrorArrayScene );
  }
  __rkgl_mirror_current = -1;
  __rkgl_mirror_scene = NULL;
}

/* draw the surfaces of all mirrors. */
void rkglMirrorArrayPutGLSL(void)
{
  for( __rkgl_mirror_current=0; __rkgl_mirror_current<zArraySize(&__rkgl_mirror_array); __rkgl_mirror_current++ )
    rkglMirrorPutGLSL( zArrayElemNC(&__rkgl_mirror_array,__rkgl_mirror_current), _rkglMirrorArraySurface );
  __rkgl_mirror_current = -1;
}

/* draw the surfaces of all mirrors as usual shapes. */
void rkglMirrorArrayDrawSurface(void)
{
  int i;

  for( i=0; i<zArraySize(&__rkgl_mirror_array); i++ )
    _rkglMirrorDrawSurface( zArrayElemNC(&__rkgl_mirror_array,i) );
}

#endif /* __ROKI_GL_USE_GLEW */
