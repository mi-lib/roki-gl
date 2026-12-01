#include <roki_gl/roki_gl.h>

#define FOGFILE "_cpp_optic_test_fog.ztk"

void assert_light()
{
  rkglLight light;

  zAssert( rkglLight::rkglLight, light.id == 0 && light.pos[3] == 0 && light.diffuse[0] == 1 && light.cutoffangle == 180 && light.attenuation[0] == 1 );
}

void assert_fog()
{
  rkglFog fog, fog2;

  zAssert( rkglFog::rkglFog, fog.mode == GL_EXP && fog.color[0] == 0 && fog.color[3] == 1 && fog.param.density == 1 );
  fog.setColor( 0.5, 0.25, 0.125 );
  fog.setLinear( 10, 30 );
  zAssert( rkglFog::setColor, fog.color[0] == 0.5 && fog.color[1] == 0.25 && fog.color[2] == 0.125 && fog.color[3] == 1 );
  zAssert( rkglFog::setLinear, fog.mode == GL_LINEAR && fog.param.range.start == 10 && fog.param.range.end == 30 );
  fog2.setExp2( 0.5 );
  zAssert( rkglFog::setExp2, fog2.mode == GL_EXP2 && fog2.param.density == 0.5 );
  fog2.setExp( 0.25 );
  zAssert( rkglFog::setExp, fog2.mode == GL_EXP && fog2.param.density == 0.25 );
  fog2.init();
  zAssert( rkglFog::init, fog2.mode == GL_EXP && fog2.color[0] == 0 && fog2.param.density == 1 );
  const rkglFog &cfog = fog;
  zAssert( rkglFog::writeZTK (const), cfog.writeZTK( FOGFILE ) );
  zAssert( rkglFog::readZTK, fog2.readZTK( FOGFILE ) &&
    fog2.mode == GL_LINEAR && fog2.param.range.start == 10 && fog2.param.range.end == 30 &&
    fog2.color[0] == 0.5 && fog2.color[1] == 0.25 && fog2.color[2] == 0.125 );
  remove( FOGFILE );
}

int main(void)
{
  assert_light();
  assert_fog();
  return EXIT_SUCCESS;
}
