#include <roki_gl/roki_gl.h>

/* NOTE: no GL context is created in this test, which also checks that
 * the tested functions do not require it. */

#define LIGHT_FILE "_optic_test_light.ztk"
#define FOG_FILE   "_optic_test_fog.ztk"

bool float_equal(const GLfloat a[], const GLfloat b[], int n)
{
  int i;

  for( i=0; i<n; i++ )
    if( !zIsTol( a[i] - b[i], 1.0e-6 ) ) return false;
  return true;
}

bool write_file(const char *filename, const char *str)
{
  FILE *fp;

  if( !( fp = fopen( filename, "w" ) ) ) return false;
  fputs( str, fp );
  fclose( fp );
  return true;
}

/* light */

bool check_light_default(const rkglLight *light)
{
  const GLfloat pos[] = { 0, 0, 1, 0 };
  const GLfloat ambient[] = { 0, 0, 0, 1 };
  const GLfloat white[] = { 1, 1, 1, 1 };
  const GLfloat direction[] = { 0, 0, -1 };
  const GLfloat attenuation[] = { 1, 0, 0 };

  return light->id == 0 &&
    float_equal( light->pos, pos, 4 ) &&
    float_equal( light->ambient, ambient, 4 ) &&
    float_equal( light->diffuse, white, 4 ) &&
    float_equal( light->specular, white, 4 ) &&
    !light->is_spotlight &&
    float_equal( light->direction, direction, 3 ) &&
    light->cutoffangle == 180 && light->exponent == 0 &&
    !light->is_attenuated &&
    float_equal( light->attenuation, attenuation, 3 );
}

bool check_light_equal(const rkglLight *l1, const rkglLight *l2)
{
  return float_equal( l1->pos, l2->pos, 4 ) &&
    float_equal( l1->ambient, l2->ambient, 4 ) &&
    float_equal( l1->diffuse, l2->diffuse, 4 ) &&
    float_equal( l1->specular, l2->specular, 4 ) &&
    l1->is_spotlight == l2->is_spotlight &&
    float_equal( l1->direction, l2->direction, 3 ) &&
    l1->cutoffangle == l2->cutoffangle && l1->exponent == l2->exponent &&
    l1->is_attenuated == l2->is_attenuated &&
    float_equal( l1->attenuation, l2->attenuation, 3 );
}

void assert_light_set(void)
{
  rkglLight light;
  const GLfloat pos[] = { 1, 2, 3, 1 };
  const GLfloat color[] = { 0.25, 0.5, 0.75, 1 };
  const GLfloat direction[] = { 0, -1, -2 };
  const GLfloat attenuation[] = { 0, 0, 2 };

  zAssert( rkglLightInit, check_light_default( rkglLightInit( &light ) ) );

  rkglLightSetPos( &light, 1, 2, 3 );
  rkglLightSetAmbient( &light, 0.25, 0.5, 0.75 );
  rkglLightSetDiffuse( &light, 0.25, 0.5, 0.75 );
  rkglLightSetSpecular( &light, 0.25, 0.5, 0.75 );
  zAssert( rkglLightSetPos + rkglLightSetAmbient/Diffuse/Specular,
    float_equal( light.pos, pos, 4 ) &&
    float_equal( light.ambient, color, 4 ) &&
    float_equal( light.diffuse, color, 4 ) &&
    float_equal( light.specular, color, 4 ) &&
    light.id == 0 && !light.is_spotlight && !light.is_attenuated );

  rkglLightInit( &light );
  rkglLightSetPos( &light, 1, 2, 3 );
  rkglLightSetPosParallel( &light, 1, 2, 3 );
  zAssert( rkglLightSetPosParallel,
    light.pos[0] == 1 && light.pos[1] == 2 && light.pos[2] == 3 && light.pos[3] == 0 );

  rkglLightInit( &light );
  rkglLightSetDirection( &light, 0, -1, -2 );
  zAssert( rkglLightSetDirection, light.is_spotlight && float_equal( light.direction, direction, 3 ) );
  rkglLightInit( &light );
  rkglLightSetCutoffAngle( &light, 30 );
  zAssert( rkglLightSetCutoffAngle, light.is_spotlight && light.cutoffangle == 30 );
  rkglLightInit( &light );
  rkglLightSetExponent( &light, 5 );
  zAssert( rkglLightSetExponent, light.is_spotlight && light.exponent == 5 );
  rkglLightInit( &light );
  rkglLightSetSpot( &light, 0, -1, -2, 30, 5 );
  zAssert( rkglLightSetSpot, light.is_spotlight &&
    float_equal( light.direction, direction, 3 ) && light.cutoffangle == 30 && light.exponent == 5 );

  rkglLightInit( &light );
  rkglLightSetAttenuation( &light, 1, 2, 3 );
  rkglLightSetAttenuationQuad( &light, 2 );
  zAssert( rkglLightSetAttenuationQuad, light.is_attenuated && float_equal( light.attenuation, attenuation, 3 ) );
  rkglLightSetAttenuationLinear( &light, 2 );
  zAssert( rkglLightSetAttenuationLinear, light.attenuation[0] == 0 && light.attenuation[1] == 2 && light.attenuation[2] == 0 );
  rkglLightSetAttenuationConst( &light, 2 );
  zAssert( rkglLightSetAttenuationConst, light.attenuation[0] == 2 && light.attenuation[1] == 0 && light.attenuation[2] == 0 );
}

void assert_light_ztk(void)
{
  rkglLightArray la1, la2;
  rkglLight *light;
  const GLfloat pos[] = { 0, 0, 3, 1 };
  const GLfloat attenuation[] = { 1, 0.5, 0.25 };
  int i;
  bool result;

  /* keys in arbitrary order; attenuation before pos */
  write_file( LIGHT_FILE,
    "[roki-gl::light]\n"
    "attenuation: 1, 0.5, 0.25\n"
    "pos: 0, 0, 3\n"
    "direction: 0, 0, -1\n"
    "[roki-gl::light]\n"
    "diffuse: 0.5, 0.5, 0.5\n" );
  zArrayInit( &la1 );
  zAssert( rkglLightArrayReadZTK,
    rkglLightArrayReadZTK( &la1, LIGHT_FILE ) && zArraySize(&la1) == 2 &&
    ( light = zArrayElemNC(&la1,0) )->id == 0 &&
    float_equal( light->pos, pos, 4 ) &&
    light->is_attenuated && float_equal( light->attenuation, attenuation, 3 ) &&
    light->is_spotlight && light->cutoffangle == 180 &&
    zArrayElemNC(&la1,1)->id == 0 && !zArrayElemNC(&la1,1)->is_spotlight && !zArrayElemNC(&la1,1)->is_attenuated );
  rkglLightArrayFree( &la1 );
  zAssert( rkglLightArrayFree, zArraySize(&la1) == 0 && zArrayBuf(&la1) == NULL );

  /* allocation */
  zArrayInit( &la1 );
  rkglLightArrayAlloc( &la1, 3 );
  for( result=true, i=0; i<zArraySize(&la1); i++ )
    if( !check_light_default( zArrayElemNC(&la1,i) ) ) result = false;
  zAssert( rkglLightArrayAlloc, zArraySize(&la1) == 3 && result );

  /* write and read */
  rkglLightSetPos( zArrayElemNC(&la1,0), 1, 2, 3 );
  rkglLightSetAmbient( zArrayElemNC(&la1,0), 0.25, 0.25, 0.25 );
  rkglLightSetDiffuse( zArrayElemNC(&la1,0), 0.5, 0.75, 1 );
  rkglLightSetSpecular( zArrayElemNC(&la1,0), 0, 0.5, 0 );
  rkglLightSetAttenuationQuad( zArrayElemNC(&la1,0), 2 );
  rkglLightSetPos( zArrayElemNC(&la1,1), 0, 5, 3 );
  rkglLightSetSpot( zArrayElemNC(&la1,1), 0, -5, -3, 20, 30 );
  rkglLightSetPos( zArrayElemNC(&la1,2), -1, -2, 4 );
  rkglLightArrayWriteZTK( &la1, LIGHT_FILE );
  zArrayInit( &la2 );
  rkglLightArrayReadZTK( &la2, LIGHT_FILE );
  for( result=true, i=0; i<zArraySize(&la1); i++ )
    if( !check_light_equal( zArrayElemNC(&la1,i), zArrayElemNC(&la2,i) ) ) result = false;
  zAssert( rkglLightArrayWriteZTK + rkglLightArrayReadZTK (point lights), zArraySize(&la2) == 3 && result );
  rkglLightArrayFree( &la1 );
  rkglLightArrayFree( &la2 );

  /* no light */
  write_file( LIGHT_FILE, "[roki-gl::fog]\nmode: exp 0.1\n" );
  zArrayInit( &la1 );
  zAssert( rkglLightArrayReadZTK (no light), rkglLightArrayReadZTK( &la1, LIGHT_FILE ) && zArraySize(&la1) == 0 );
  remove( LIGHT_FILE );
}

void assert_light_ztk_parallel(void)
{
  rkglLightArray la1, la2;
  const GLfloat pos_parallel[] = { 1, 2, 3, 0 };
  const GLfloat pos_point[] = { 4, 5, 6, 1 };
  int i;
  bool result;

  /* a directional light (the default) */
  zArrayInit( &la1 );
  rkglLightArrayAlloc( &la1, 1 );
  rkglLightArrayWriteZTK( &la1, LIGHT_FILE );
  zArrayInit( &la2 );
  rkglLightArrayReadZTK( &la2, LIGHT_FILE );
  zAssert( rkglLightArrayWriteZTK + rkglLightArrayReadZTK (default directional light),
    zArraySize(&la2) == 1 && check_light_equal( zArrayElemNC(&la1,0), zArrayElemNC(&la2,0) ) );
  rkglLightArrayFree( &la1 );
  rkglLightArrayFree( &la2 );

  /* directional and point lights */
  zArrayInit( &la1 );
  rkglLightArrayAlloc( &la1, 2 );
  rkglLightSetPosParallel( zArrayElemNC(&la1,0), -1, 2, 5 );
  rkglLightSetDiffuse( zArrayElemNC(&la1,0), 0.5, 0.5, 0.5 );
  rkglLightSetPos( zArrayElemNC(&la1,1), 3, -2, 1 );
  rkglLightArrayWriteZTK( &la1, LIGHT_FILE );
  zArrayInit( &la2 );
  rkglLightArrayReadZTK( &la2, LIGHT_FILE );
  for( result=true, i=0; i<zArraySize(&la1); i++ )
    if( !check_light_equal( zArrayElemNC(&la1,i), zArrayElemNC(&la2,i) ) ) result = false;
  zAssert( rkglLightArrayWriteZTK + rkglLightArrayReadZTK (directional and point lights),
    zArraySize(&la2) == 2 && result );
  rkglLightArrayFree( &la1 );
  rkglLightArrayFree( &la2 );

  /* light types */
  write_file( LIGHT_FILE,
    "[roki-gl::light]\n"
    "pos: 1, 2, 3, parallel\n"
    "[roki-gl::light]\n"
    "pos: 4, 5, 6\n" );
  zArrayInit( &la1 );
  zAssert( rkglLightArrayReadZTK (parallel),
    rkglLightArrayReadZTK( &la1, LIGHT_FILE ) && zArraySize(&la1) == 2 &&
    float_equal( zArrayElemNC(&la1,0)->pos, pos_parallel, 4 ) &&
    float_equal( zArrayElemNC(&la1,1)->pos, pos_point, 4 ) );
  rkglLightArrayFree( &la1 );
  write_file( LIGHT_FILE,
    "[roki-gl::light]\n"
    "pos: 4, 5, 6, spot\n" );
  zArrayInit( &la1 );
  eprintf( "(a warning is expected) " );
  zAssert( rkglLightArrayReadZTK (unknown light type),
    rkglLightArrayReadZTK( &la1, LIGHT_FILE ) && zArraySize(&la1) == 1 &&
    float_equal( zArrayElemNC(&la1,0)->pos, pos_point, 4 ) );
  rkglLightArrayFree( &la1 );
  remove( LIGHT_FILE );
}

void assert_light_name(void)
{
  rkglLight light;
  rkglLightArray la1, la2;
  int i;
  bool result;

  rkglLightInit( &light );
  zAssert( rkglLightInit (no name), zNamePtr(&light) == NULL );
  zNameSet( &light, "sun" );
  rkglLightDestroy( &light );
  zAssert( rkglLightDestroy (name freed), zNamePtr(&light) == NULL );

  /* write and read */
  zArrayInit( &la1 );
  rkglLightArrayAlloc( &la1, 3 );
  zNameSet( zArrayElemNC(&la1,0), "sun" );
  rkglLightSetPosParallel( zArrayElemNC(&la1,0), 1, 2, 3 );
  rkglLightSetPos( zArrayElemNC(&la1,1), 4, 5, 6 ); /* no name */
  zNameSet( zArrayElemNC(&la1,2), "lamp" );
  rkglLightSetPos( zArrayElemNC(&la1,2), 7, 8, 9 );
  rkglLightArrayWriteZTK( &la1, LIGHT_FILE );
  zArrayInit( &la2 );
  rkglLightArrayReadZTK( &la2, LIGHT_FILE );
  for( result=true, i=0; i<zArraySize(&la1); i++ )
    if( !check_light_equal( zArrayElemNC(&la1,i), zArrayElemNC(&la2,i) ) ) result = false;
  zAssert( rkglLightArrayWriteZTK + rkglLightArrayReadZTK (named lights),
    zArraySize(&la2) == 3 && result &&
    strcmp( zName(zArrayElemNC(&la2,0)), "sun" ) == 0 &&
    zNamePtr(zArrayElemNC(&la2,1)) == NULL &&
    strcmp( zName(zArrayElemNC(&la2,2)), "lamp" ) == 0 );
  zAssert( rkglLightArrayFindByName,
    rkglLightArrayFindByName( &la2, "sun" ) == zArrayElemNC(&la2,0) &&
    rkglLightArrayFindByName( &la2, "lamp" ) == zArrayElemNC(&la2,2) &&
    rkglLightArrayFindByName( &la2, "moon" ) == NULL &&
    rkglLightArrayFindByName( &la2, NULL ) == NULL );
  rkglLightArrayFree( &la1 );
  rkglLightArrayFree( &la2 );

  /* duplicate names */
  write_file( LIGHT_FILE,
    "[roki-gl::light]\n"
    "name: sun\n"
    "pos: 1, 2, 3\n"
    "[roki-gl::light]\n"
    "name: sun\n"
    "pos: 4, 5, 6\n" );
  zArrayInit( &la1 );
  eprintf( "(a warning is expected) " );
  zAssert( rkglLightArrayReadZTK (duplicate names),
    rkglLightArrayReadZTK( &la1, LIGHT_FILE ) && zArraySize(&la1) == 2 &&
    rkglLightArrayFindByName( &la1, "sun" ) == zArrayElemNC(&la1,0) );
  rkglLightArrayFree( &la1 );
  remove( LIGHT_FILE );
}

/* fog */

void assert_fog_set(void)
{
  rkglFog fog;
  const GLfloat black[] = { 0, 0, 0, 1 };
  const GLfloat color[] = { 0.25, 0.5, 0.75, 1 };

  rkglFogInit( &fog );
  zAssert( rkglFogInit, fog.mode == GL_EXP && fog.param.density == 1 && float_equal( fog.color, black, 4 ) );
  rkglFogSetColor( &fog, 0.25, 0.5, 0.75 );
  zAssert( rkglFogSetColor, float_equal( fog.color, color, 4 ) );
  rkglFogSetExp2( &fog, 0.5 );
  zAssert( rkglFogSetExp2, fog.mode == GL_EXP2 && fog.param.density == 0.5 );
  rkglFogSetLinear( &fog, 10, 30 );
  zAssert( rkglFogSetLinear, fog.mode == GL_LINEAR && fog.param.range.start == 10 && fog.param.range.end == 30 );
  rkglFogSetExp( &fog, 0.25 );
  zAssert( rkglFogSetExp, fog.mode == GL_EXP && fog.param.density == 0.25 );
}

bool check_fog_equal(const rkglFog *f1, const rkglFog *f2)
{
  if( f1->mode != f2->mode || !float_equal( f1->color, f2->color, 4 ) ) return false;
  return f1->mode == GL_LINEAR ?
    f1->param.range.start == f2->param.range.start && f1->param.range.end == f2->param.range.end :
    f1->param.density == f2->param.density;
}

void assert_fog_ztk(void)
{
  rkglFog fog1, fog2;
  int i;
  bool result = true;

  /* write and read */
  for( i=0; i<3; i++ ){
    rkglFogInit( &fog1 );
    rkglFogSetColor( &fog1, 0.25, 0.5, 0.75 );
    switch( i ){
    case 0: rkglFogSetExp( &fog1, 0.125 ); break;
    case 1: rkglFogSetExp2( &fog1, 0.0625 ); break;
    default: rkglFogSetLinear( &fog1, 10, 30 );
    }
    rkglFogWriteZTK( &fog1, FOG_FILE );
    if( !rkglFogReadZTK( &fog2, FOG_FILE ) || !check_fog_equal( &fog1, &fog2 ) ) result = false;
  }
  zAssert( rkglFogWriteZTK + rkglFogReadZTK, result );

  /* default values */
  write_file( FOG_FILE, "[roki-gl::fog]\nmode: linear\n" );
  zAssert( rkglFogReadZTK (default linear range),
    rkglFogReadZTK( &fog1, FOG_FILE ) && fog1.mode == GL_LINEAR && fog1.param.range.start == 0 && fog1.param.range.end == 1 );
  write_file( FOG_FILE, "[roki-gl::fog]\ncolor: 0.5, 0.5, 0.5\nmode: exp2\n" );
  zAssert( rkglFogReadZTK (default density),
    rkglFogReadZTK( &fog1, FOG_FILE ) && fog1.mode == GL_EXP2 && fog1.param.density == 1 && fog1.color[0] == 0.5 );
  write_file( FOG_FILE, "[roki-gl::fog]\ncolor: 0.5, 0.5, 0.5\n" );
  zAssert( rkglFogReadZTK (default mode),
    rkglFogReadZTK( &fog1, FOG_FILE ) && fog1.mode == GL_EXP && fog1.param.density == 1 );

  /* only the first tag is read */
  write_file( FOG_FILE, "[roki-gl::fog]\nmode: exp 0.5\n[roki-gl::fog]\nmode: linear 1, 2\n" );
  eprintf( "(a warning is expected) " );
  zAssert( rkglFogReadZTK (multiple tags),
    rkglFogReadZTK( &fog1, FOG_FILE ) && fog1.mode == GL_EXP && fog1.param.density == 0.5 );

  /* errors */
  write_file( FOG_FILE, "[roki-gl::fog]\nmode: fuzzy 1\n" );
  eprintf( "(an error is expected) " );
  zAssert( rkglFogReadZTK (unknown mode), !rkglFogReadZTK( &fog1, FOG_FILE ) );
  write_file( FOG_FILE, "[roki-gl::light]\npos: 1, 2, 3\n" );
  zAssert( rkglFogReadZTK (no fog), !rkglFogReadZTK( &fog1, FOG_FILE ) );
  remove( FOG_FILE );
}

int main(void)
{
  assert_light_set();
  assert_light_ztk();
  assert_light_ztk_parallel();
  assert_light_name();
  assert_fog_set();
  assert_fog_ztk();
  return EXIT_SUCCESS;
}
