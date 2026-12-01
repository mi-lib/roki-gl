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
  assert_shadow_set();
  assert_shadow_ztk();
  return EXIT_SUCCESS;
}
