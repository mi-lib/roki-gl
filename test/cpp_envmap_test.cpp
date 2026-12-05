#include <roki_gl/roki_gl.h>

#define SHADOWFILE "_cpp_envmap_test_shadow.ztk"

/* only methods that do not call GL are tested. */

void assert_cubemap()
{
  rkglCubeMap cubemap;

  zAssert( rkglCubeMap::rkglCubeMap,
    cubemap.size == RKGL_CUBEMAP_TEXTURE_SIZE && cubemap.texid == 0 && cubemap.fb == 0 && cubemap.rb == 0 );
  cubemap.size = 512;
  zAssert( rkglCubeMap::init, cubemap.init() == &cubemap && cubemap.size == RKGL_CUBEMAP_TEXTURE_SIZE );
}

void assert_shadow()
{
  rkglShadow shadow, shadow2;
  rkglLightArray la;

  zAssert( rkglShadow::rkglShadow,
    shadow.width == 1024 && shadow.height == 1024 && shadow.radius == 1 && zVec3DIsTiny( &shadow.center ) &&
    shadow.darkness_ratio == 0.2 && shadow.blur == 0 && shadow.source == NULL && shadow.antizfighting &&
    shadow.texid == 0 && shadow.fb == 0 && shadow.shader_program == 0 );
  zArrayInit( &la );
  rkglLightArrayAlloc( &la, 2 );
  zNameSet( zArrayElemNC(&la,1), "lamp" );
  shadow.setSize( 512, 256 );
  shadow.setRadius( 3 );
  shadow.setCenter( 1, -2, 0.5 );
  shadow.setDarknessRatio( 0.5 );
  shadow.setBlur( 0.01 );
  shadow.setSource( zArrayElemNC(&la,1) );
  shadow.disableAntiZFighting();
  zAssert( rkglShadow::set*,
    shadow.width == 512 && shadow.height == 256 && shadow.radius == 3 &&
    shadow.center.c.x == 1 && shadow.center.c.y == -2 && shadow.center.c.z == 0.5 &&
    shadow.darkness_ratio == 0.5 && shadow.blur == 0.01 && shadow.source == zArrayElemNC(&la,1) && !shadow.antizfighting );
  shadow.enableAntiZFighting();
  zAssert( rkglShadow::enableAntiZFighting, shadow.antizfighting );
  const rkglShadow &cshadow = shadow;
  zAssert( rkglShadow::writeZTK (const), cshadow.writeZTK( SHADOWFILE ) );
  zAssert( rkglShadow::readZTK, shadow2.readZTK( &la, SHADOWFILE ) == &shadow2 &&
    shadow2.width == 512 && shadow2.height == 256 && shadow2.radius == 3 &&
    shadow2.center.c.x == 1 && shadow2.center.c.y == -2 && shadow2.center.c.z == 0.5 &&
    shadow2.darkness_ratio == 0.5 && shadow2.blur == 0.01 && shadow2.source == zArrayElemNC(&la,1) );
  shadow2.init();
  zAssert( rkglShadow::init, shadow2.width == 1024 && shadow2.radius == 1 && shadow2.source == NULL );
  remove( SHADOWFILE );
  rkglLightArrayFree( &la );
}

void assert_mirror()
{
  rkglMirror mirror;
  zOpticalInfo oi;

  zAssert( rkglMirror::rkglMirror,
    mirror.width == RKGL_MIRROR_TEXTURE_SIZE && mirror.height == RKGL_MIRROR_TEXTURE_SIZE &&
    mirror.roughness == 0 && mirror.texid == 0 && mirror.fb == 0 && mirror.shader_program == 0 );
  mirror.setReflectivity( 0.5, 0.25, 0.125 );
  mirror.setRoughness( 0.1 );
  zAssert( rkglMirror::setReflectivity,
    mirror.reflectivity.r == 0.5 && mirror.reflectivity.g == 0.25 && mirror.reflectivity.b == 0.125 );
  zAssert( rkglMirror::setRoughness, mirror.roughness == 0.1 );
  oi.setReflectivity( 0.9, 0.9, 0.9 );
  oi.setRoughness( 0.3 );
  mirror.setOpticalInfo( &oi );
  zAssert( rkglMirror::setOpticalInfo, mirror.reflectivity.r == 0.9f && mirror.roughness == 0.3 );
  mirror.init();
  zAssert( rkglMirror::init, mirror.roughness == 0 && mirror.reflectivity.r == 0 );

  /* a plate on the yz-plane facing toward the x-axis */
  zShape3D shape;
  zPH3D *ph;
  zFrame3D frame;
  zShape3DQueryAssign( &shape, "polyhedron" );
  ph = zShape3DPH(&shape);
  zPH3DAlloc( ph, 3, 1 );
  zVec3DCreate( zPH3DVert(ph,0), 0, 0, 0 );
  zVec3DCreate( zPH3DVert(ph,1), 0, 1, 0 );
  zVec3DCreate( zPH3DVert(ph,2), 0, 0, 1 );
  zTri3DCreate( zPH3DFace(ph,0), zPH3DVert(ph,0), zPH3DVert(ph,1), zPH3DVert(ph,2) );
  zShape3DSetOptic( &shape, &oi );
  zFrame3DFromPosZYX( &frame, 1, 0, 0, 0, 0, 0 );
  zAssert( rkglMirror::setShape,
    mirror.setShape( &frame, &shape ) == &mirror && mirror.shape == &shape &&
    zVec3DEqual( &mirror.norm, ZVEC3DX ) && zIsTiny( mirror.offset - 1 ) );
  zVec3DCreate( zFrame3DPos(&frame), 2, 0, 0 );
  mirror.updatePlane();
  zAssert( rkglMirror::updatePlane, zIsTiny( mirror.offset - 2 ) );
}

void assert_fresnel()
{
  rkglFresnel fresnel;
  zOpticalInfo oi;
  zShape3D shape;
  zFrame3D frame;
  zVec3D c;

  zAssert( rkglFresnel::rkglFresnel,
    zRGBIsZero( &fresnel.reflectivity ) && fresnel.transmission == 0 && fresnel.ior == 1 &&
    fresnel.frame == NULL && fresnel.shape == NULL && fresnel.cubemap.texid == 0 && fresnel.shader_program == 0 );
  zOpticalInfoCreateSimple( &oi, 0.5, 0.5, 0.5, NULL );
  oi.setTransmission( 0.8 );
  oi.setIOR( 1.5 );
  zAssert( rkglFresnel::setOpticalInfo,
    fresnel.setOpticalInfo( &oi ) == &fresnel && fresnel.transmission == 0.8 && fresnel.ior == 1.5 );
  zAssert( rkglFresnel::setRoughness, fresnel.setRoughness( 0.3 ) == 0.3 && fresnel.roughness == 0.3 );
  fresnel.init();
  zAssert( rkglFresnel::init, fresnel.transmission == 0 && fresnel.ior == 1 && fresnel.roughness == 0 );
  zVec3DZero( &c );
  zShape3DSphereCreate( &shape, &c, 1, 8 );
  zShape3DSetOptic( &shape, &oi );
  zFrame3DFromPosZYX( &frame, 1, 0, 0, 0, 0, 0 );
  zAssert( rkglFresnel::setShape,
    fresnel.setShape( &frame, &shape ) == &fresnel && fresnel.shape == &shape && zIsTiny( fresnel.center.c.x - 1 ) );
  zVec3DCreate( zFrame3DPos(&frame), 2, 0, 0 );
  fresnel.updateCenter();
  zAssert( rkglFresnel::updateCenter, zIsTiny( fresnel.center.c.x - 2 ) );
  zAABox3D proxy;
  zAABox3DCreate( &proxy, -1, -1, 0, 1, 1, 2 );
  fresnel.setProxy( &proxy );
  zAssert( rkglFresnel::setProxy, fresnel.proxy_enabled && zAABox3DEqual( &fresnel.proxy, &proxy ) );
  zShape3DDestroy( &shape );
}

int main(void)
{
  assert_cubemap();
  assert_shadow();
  assert_mirror();
  assert_fresnel();
  return EXIT_SUCCESS;
}
