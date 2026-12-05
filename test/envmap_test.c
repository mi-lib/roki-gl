#include <roki_gl/roki_gl.h>

/* NOTE: no GL context is created in this test, which also checks that
 * the tested functions do not require it. */

#define SHADOW_FILE "_envmap_test_shadow.ztk"

bool write_file(const char *filename, const char *str)
{
  FILE *fp;

  if( !( fp = fopen( filename, "w" ) ) ) return false;
  fputs( str, fp );
  fclose( fp );
  return true;
}

bool check_shadow(const rkglShadow *shadow, int w, int h, double radius, double x, double y, double z, double darkness, double blur, const rkglLight *source)
{
  zVec3D center;

  zVec3DCreate( &center, x, y, z );
  return shadow->width == w && shadow->height == h &&
    zIsTiny( shadow->radius - radius ) &&
    zVec3DEqual( &shadow->center, &center ) &&
    zIsTiny( shadow->darkness_ratio - darkness ) &&
    zIsTiny( shadow->blur - blur ) &&
    shadow->source == source;
}

void assert_cubemap(void)
{
  rkglCubeMap cubemap;

  memset( &cubemap, 0xff, sizeof(rkglCubeMap) );
  rkglCubeMapInit( &cubemap );
  zAssert( rkglCubeMapInit,
    cubemap.size == 256 && cubemap.texid == 0 && cubemap.fb == 0 && cubemap.rb == 0 );
}

/* a rectangular plate on the plane x=1 facing toward the x-axis */
zShape3D *create_plate(zShape3D *shape, zOpticalInfo *oi)
{
  zPH3D *ph;

  zShape3DInit( shape );
  if( !zShape3DQueryAssign( shape, "polyhedron" ) ) return NULL;
  ph = zShape3DPH(shape);
  if( !zPH3DAlloc( ph, 4, 2 ) ) return NULL;
  zVec3DCreate( zPH3DVert(ph,0), 1,-1.5,-1.0 );
  zVec3DCreate( zPH3DVert(ph,1), 1, 1.5,-1.0 );
  zVec3DCreate( zPH3DVert(ph,2), 1, 1.5, 1.0 );
  zVec3DCreate( zPH3DVert(ph,3), 1,-1.5, 1.0 );
  zTri3DCreate( zPH3DFace(ph,0), zPH3DVert(ph,0), zPH3DVert(ph,1), zPH3DVert(ph,2) );
  zTri3DCreate( zPH3DFace(ph,1), zPH3DVert(ph,0), zPH3DVert(ph,2), zPH3DVert(ph,3) );
  zShape3DSetOptic( shape, oi );
  return shape;
}

void assert_mirror(void)
{
  rkglMirror mirror;
  zOpticalInfo oi;
  zVec3D point, norm;

  memset( &mirror, 0xff, sizeof(rkglMirror) );
  rkglMirrorInit( &mirror );
  zAssert( rkglMirrorInit,
    mirror.width == RKGL_MIRROR_TEXTURE_SIZE && mirror.height == RKGL_MIRROR_TEXTURE_SIZE &&
    zVec3DEqual( &mirror.norm, ZVEC3DZ ) && mirror.offset == 0 &&
    zRGBIsZero( &mirror.reflectivity ) && mirror.roughness == 0 &&
    mirror.frame == NULL && mirror.shape == NULL && mirror._list == -1 &&
    mirror.texid == 0 && mirror.depthid == 0 && mirror.fb == 0 && mirror.shader_program == 0 );

  rkglMirrorSetReflectivity( &mirror, 0.1, 0.2, 0.3 );
  rkglMirrorSetRoughness( &mirror, 0.4 );
  zAssert( rkglMirrorSetReflectivity + rkglMirrorSetRoughness,
    mirror.reflectivity.r == 0.1f && mirror.reflectivity.g == 0.2f && mirror.reflectivity.b == 0.3f &&
    mirror.roughness == 0.4 );
  rkglMirrorSetRoughness( &mirror, 1.5 );
  zAssert( rkglMirrorSetRoughness (upper limit), mirror.roughness == 1 );
  rkglMirrorSetRoughness( &mirror, -0.5 );
  zAssert( rkglMirrorSetRoughness (lower limit), mirror.roughness == 0 );

  zOpticalInfoInit( &oi );
  zOpticalInfoSetReflectivity( &oi, 0.9, 0.8, 0.7 );
  zOpticalInfoSetRoughness( &oi, 0.25 );
  rkglMirrorSetOpticalInfo( &mirror, &oi );
  zAssert( rkglMirrorSetOpticalInfo,
    mirror.reflectivity.r == 0.9f && mirror.reflectivity.g == 0.8f && mirror.reflectivity.b == 0.7f &&
    mirror.roughness == 0.25 );

  zVec3DCreate( &point, 1, 2, 3 );
  zVec3DCreate( &norm, 0, 3, 4 );
  rkglMirrorSetPlane( &mirror, &point, &norm );
  zAssert( rkglMirrorSetPlane,
    zIsTiny( mirror.norm.c.x ) && zIsTol( mirror.norm.c.y - 0.6, 1.0e-12 ) && zIsTol( mirror.norm.c.z - 0.8, 1.0e-12 ) &&
    zIsTol( mirror.offset - 3.6, 1.0e-12 ) );
}

void assert_mirror_shape(void)
{
  rkglMirror mirror;
  zShape3D shape;
  zOpticalInfo oi;
  zFrame3D frame;
  zVec3D c;

  rkglMirrorInit( &mirror );
  zOpticalInfoCreateSimple( &oi, 0.5, 0.5, 0.5, NULL );
  zOpticalInfoSetRoughness( &oi, 0.2 );
  create_plate( &shape, &oi );
  zAssert( rkglMirrorSetShape (not reflective),
    !rkglMirrorSetShape( &mirror, NULL, &shape ) && mirror.shape == NULL && mirror.offset == 0 );

  zOpticalInfoSetReflectivity( &oi, 0.9, 0.8, 0.7 );
  zAssert( rkglMirrorSetShape (world frame),
    rkglMirrorSetShape( &mirror, NULL, &shape ) == &mirror &&
    mirror.frame == NULL && mirror.shape == &shape &&
    mirror.reflectivity.r == 0.9f && mirror.reflectivity.g == 0.8f && mirror.reflectivity.b == 0.7f &&
    mirror.roughness == 0.2 &&
    zVec3DEqual( &mirror.norm, ZVEC3DX ) && zIsTiny( mirror.offset - 1 ) );

  /* rotated about the z-axis by 90 degrees and lifted */
  zFrame3DFromPosZYX( &frame, 0, 0, 2, zDeg2Rad(90), 0, 0 );
  rkglMirrorSetShape( &mirror, &frame, &shape );
  zAssert( rkglMirrorSetShape (attached to a frame),
    mirror.frame == &frame && zVec3DEqual( &mirror.norm, ZVEC3DY ) && zIsTiny( mirror.offset - 1 ) );
  zVec3DCreate( zFrame3DPos(&frame), 0, 2, 2 );
  rkglMirrorUpdatePlane( &mirror );
  zAssert( rkglMirrorUpdatePlane,
    zVec3DEqual( &mirror.norm, ZVEC3DY ) && zIsTiny( mirror.offset - 3 ) );
  zShape3DDestroy( &shape );

  zVec3DZero( &c );
  zShape3DBoxCreateAlign( &shape, &c, 1, 1, 1 );
  zShape3DSetOptic( &shape, &oi );
  zAssert( rkglMirrorSetShape (box), !rkglMirrorSetShape( &mirror, NULL, &shape ) && mirror.frame == &frame );
  zShape3DDestroy( &shape );
}

void assert_mirror_array(void)
{
  zShape3D shape;

  zShape3DInit( &shape );
  zAssert( rkglMirrorArray (not created),
    rkglMirrorArrayCapacity() == 0 && rkglMirrorArraySize() == 0 &&
    rkglMirrorArrayElem( 0 ) == NULL && rkglMirrorArrayFindShape( &shape ) == NULL );
}

void assert_fresnel(void)
{
  rkglFresnel fresnel;
  zAABox3D proxy;
  zShape3D shape;
  zOpticalInfo oi;
  zFrame3D frame;
  zVec3D c;

  memset( &fresnel, 0xff, sizeof(rkglFresnel) );
  rkglFresnelInit( &fresnel );
  zAssert( rkglFresnelInit,
    zRGBIsZero( &fresnel.reflectivity ) && fresnel.transmission == 0 && fresnel.ior == 1 && fresnel.roughness == 0 &&
    zVec3DIsTiny( &fresnel.center ) && fresnel.frame == NULL && fresnel.shape == NULL &&
    !fresnel.proxy_enabled && fresnel._list == -1 && fresnel.cubemap.texid == 0 && fresnel.shader_program == 0 &&
    fresnel._back_program == 0 && fresnel._back_texid == 0 && fresnel._back_fb == 0 &&
    fresnel._back_width == 0 && fresnel._back_height == 0 );

  zOpticalInfoCreateSimple( &oi, 0.5, 0.5, 0.5, NULL );
  zOpticalInfoSetReflectivity( &oi, 0.1, 0.2, 0.3 );
  zOpticalInfoSetTransmission( &oi, 0.8 );
  zOpticalInfoSetIOR( &oi, 1.5 );
  zOpticalInfoSetRoughness( &oi, 0.25 );
  rkglFresnelSetOpticalInfo( &fresnel, &oi );
  zAssert( rkglFresnelSetOpticalInfo,
    fresnel.reflectivity.r == 0.1f && fresnel.reflectivity.g == 0.2f && fresnel.reflectivity.b == 0.3f &&
    fresnel.transmission == 0.8 && fresnel.ior == 1.5 && fresnel.roughness == 0.25 );
  rkglFresnelSetRoughness( &fresnel, 1.5 );
  zAssert( rkglFresnelSetRoughness (upper limit), fresnel.roughness == 1 );
  rkglFresnelSetRoughness( &fresnel, -0.5 );
  zAssert( rkglFresnelSetRoughness (lower limit), fresnel.roughness == 0 );

  rkglFresnelInit( &fresnel );
  zOpticalInfoSetTransmission( &oi, 0 );
  create_plate( &shape, &oi );
  zAssert( rkglFresnelSetShape (planar mirror), !rkglFresnelSetShape( &fresnel, NULL, &shape ) && fresnel.shape == NULL );
  zOpticalInfoSetTransmission( &oi, 0.8 );
  zAssert( rkglFresnelSetShape (transmissive plate in the world frame),
    rkglFresnelSetShape( &fresnel, NULL, &shape ) == &fresnel && fresnel.frame == NULL && fresnel.shape == &shape &&
    fresnel.transmission == 0.8 && fresnel.ior == 1.5 &&
    zIsTiny( fresnel.center.c.x - 1 ) && zIsTiny( fresnel.center.c.y ) && zIsTiny( fresnel.center.c.z ) );
  zShape3DDestroy( &shape );

  zVec3DCreate( &c, 1, 2, 3 );
  zShape3DSphereCreate( &shape, &c, 1, 8 );
  zShape3DSetOptic( &shape, &oi );
  /* rotated about the z-axis by 90 degrees and lifted */
  zFrame3DFromPosZYX( &frame, 0, 0, 2, zDeg2Rad(90), 0, 0 );
  zVec3DCreate( &c, -2, 1, 5 );
  zAssert( rkglFresnelSetShape (sphere attached to a frame),
    rkglFresnelSetShape( &fresnel, &frame, &shape ) == &fresnel && fresnel.frame == &frame &&
    zVec3DEqual( &fresnel.center, &c ) );
  zVec3DCreate( zFrame3DPos(&frame), 1, 0, 0 );
  rkglFresnelUpdateCenter( &fresnel );
  zVec3DCreate( &c, -1, 1, 3 );
  zAssert( rkglFresnelUpdateCenter, zVec3DEqual( &fresnel.center, &c ) );
  zShape3DDestroy( &shape );

  zAABox3DCreate( &proxy, -10, -10, 0, 10, 10, 3 );
  rkglFresnelSetProxy( &fresnel, &proxy );
  zAssert( rkglFresnelSetProxy, fresnel.proxy_enabled && zAABox3DEqual( &fresnel.proxy, &proxy ) );
  rkglFresnelSetProxy( &fresnel, NULL );
  zAssert( rkglFresnelSetProxy (disabled), !fresnel.proxy_enabled );
}

void assert_fresnel_array(void)
{
  zShape3D shape;

  zShape3DInit( &shape );
  zAssert( rkglFresnelArray (not created),
    rkglFresnelArrayCapacity() == 0 && rkglFresnelArraySize() == 0 &&
    rkglFresnelArrayElem( 0 ) == NULL && rkglFresnelArrayFindShape( &shape ) == NULL );
}

void assert_shadow_set(void)
{
  rkglShadow shadow;
  rkglLight light;

  zAssert( rkglShadowInit,
    check_shadow( rkglShadowInit( &shadow ), 1024, 1024, 1, 0, 0, 0, 0.2, 0, NULL ) &&
    shadow.antizfighting && shadow.texid == 0 && shadow.fb == 0 && shadow.shader_program == 0 );
  rkglLightInit( &light );
  rkglShadowSetSize( &shadow, 512, 256 );
  rkglShadowSetRadius( &shadow, 3 );
  rkglShadowSetCenter( &shadow, 1, 2, 3 );
  rkglShadowSetDarknessRatio( &shadow, 0.5 );
  rkglShadowSetBlur( &shadow, 0.01 );
  rkglShadowSetSource( &shadow, &light );
  zAssert( rkglShadowSet* (size, radius, center, darkness ratio, blur, source),
    check_shadow( &shadow, 512, 256, 3, 1, 2, 3, 0.5, 0.01, &light ) );
}

void assert_shadow_ztk(void)
{
  rkglShadow shadow, shadow2;
  rkglLightArray la, la1;

  zArrayInit( &la );
  rkglLightArrayAlloc( &la, 2 );
  zNameSet( zArrayElemNC(&la,0), "sun" );
  zNameSet( zArrayElemNC(&la,1), "lamp" );

  /* write and read */
  rkglShadowInit( &shadow );
  rkglShadowSetSize( &shadow, 512, 256 );
  rkglShadowSetRadius( &shadow, 3 );
  rkglShadowSetCenter( &shadow, 1, -2, 0.5 );
  rkglShadowSetDarknessRatio( &shadow, 0.5 );
  rkglShadowSetBlur( &shadow, 0.01 );
  rkglShadowSetSource( &shadow, zArrayElemNC(&la,1) );
  rkglShadowWriteZTK( &shadow, SHADOW_FILE );
  zAssert( rkglShadowWriteZTK + rkglShadowReadZTK,
    rkglShadowReadZTK( &shadow2, &la, SHADOW_FILE ) &&
    check_shadow( &shadow2, 512, 256, 3, 1, -2, 0.5, 0.5, 0.01, zArrayElemNC(&la,1) ) );

  /* default values */
  write_file( SHADOW_FILE, "[roki-gl::shadow]\nradius: 2\n" );
  zAssert( rkglShadowReadZTK (default values),
    rkglShadowReadZTK( &shadow, &la, SHADOW_FILE ) &&
    check_shadow( &shadow, 1024, 1024, 2, 0, 0, 0, 0.2, 0, NULL ) );

  /* unknown light */
  write_file( SHADOW_FILE, "[roki-gl::shadow]\nlight: moon\n" );
  eprintf( "(a warning is expected) " );
  zAssert( rkglShadowReadZTK (unknown light),
    rkglShadowReadZTK( &shadow, &la, SHADOW_FILE ) && shadow.source == NULL );
  eprintf( "(a warning is expected) " );
  zAssert( rkglShadowReadZTK (no light array),
    rkglShadowReadZTK( &shadow, NULL, SHADOW_FILE ) && shadow.source == NULL );

  /* unnamed light is not written */
  rkglShadowInit( &shadow );
  rkglShadowSetSource( &shadow, zArrayElemNC(&la,0) );
  zNameFree( zArrayElemNC(&la,0) );
  rkglShadowWriteZTK( &shadow, SHADOW_FILE );
  zAssert( rkglShadowWriteZTK (unnamed light),
    rkglShadowReadZTK( &shadow2, &la, SHADOW_FILE ) && shadow2.source == NULL );

  /* the only light is chosen if no light is specified */
  zArrayInit( &la1 );
  rkglLightArrayAlloc( &la1, 1 );
  write_file( SHADOW_FILE, "[roki-gl::shadow]\nradius: 2\n" );
  eprintf( "(a warning is expected) " );
  zAssert( rkglShadowReadZTK (the only light),
    rkglShadowReadZTK( &shadow, &la1, SHADOW_FILE ) && shadow.source == zArrayElemNC(&la1,0) );
  write_file( SHADOW_FILE, "[roki-gl::shadow]\nlight: moon\n" );
  eprintf( "(a warning is expected) " );
  zAssert( rkglShadowReadZTK (the only light not chosen for an unknown name),
    rkglShadowReadZTK( &shadow, &la1, SHADOW_FILE ) && shadow.source == NULL );
  write_file( SHADOW_FILE, "[roki-gl::shadow]\nradius: 2\n" );
  zAssert( rkglShadowReadZTK (no light chosen from multiple lights),
    rkglShadowReadZTK( &shadow, &la, SHADOW_FILE ) && shadow.source == NULL );
  rkglLightArrayFree( &la1 );

  /* multiple tags */
  write_file( SHADOW_FILE, "[roki-gl::shadow]\nradius: 2\n[roki-gl::shadow]\nradius: 3\n" );
  eprintf( "(a warning is expected) " );
  zAssert( rkglShadowReadZTK (multiple tags),
    rkglShadowReadZTK( &shadow, &la, SHADOW_FILE ) && shadow.radius == 2 );

  /* no shadow */
  write_file( SHADOW_FILE, "[roki-gl::fog]\nmode: exp 0.1\n" );
  zAssert( rkglShadowReadZTK (no shadow), !rkglShadowReadZTK( &shadow, &la, SHADOW_FILE ) );

  remove( SHADOW_FILE );
  rkglLightArrayFree( &la );
}

int main(void)
{
  assert_cubemap();
  assert_mirror();
  assert_mirror_shape();
  assert_mirror_array();
  assert_fresnel();
  assert_fresnel_array();
  assert_shadow_set();
  assert_shadow_ztk();
  return EXIT_SUCCESS;
}
