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
  zVec3DZero( &fresnel->_center );
  fresnel->_list = -1;
  rkglCubeMapInit( &fresnel->cubemap );
  fresnel->shader_program = 0;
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
  return ret;
}

/* destroy a Fresnel shape. */
void rkglFresnelDestroy(rkglFresnel *fresnel)
{
  rkglCubeMapDestroy( &fresnel->cubemap );
  if( fresnel->shader_program != 0 ) glDeleteProgram( fresnel->shader_program );
  if( fresnel->_list >= 0 ) glDeleteLists( fresnel->_list, 1 );
  fresnel->shader_program = 0;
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
  surface();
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

#endif /* __ROKI_GL_USE_GLEW */
