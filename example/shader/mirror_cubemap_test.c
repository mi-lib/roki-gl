/* the scene of mirror_test.c without the mirror on the wall, rendered with a cube map
 * instead of a planar mirror on the floor. the cube map captured at the mirrored eye with
 * respect to the floor gives the same reflected image with a planar mirror, while the one
 * captured at the center of the floor (the usual choice for curved surfaces) gives a quite
 * different image.
 */
#include <roki_gl/roki_glut.h>

rkglCamera cam;
rkglLight light;

/* polished floor */
rkglCubeMap cubemap;
zVec3D cubemap_center;
bool cubemap_at_mirrored_eye = true;
GLuint shader;
int floor_id;

#define MIRROR_MODE_NUM 3
struct{
  const char *name;
  double reflectivity;
  double roughness;
} mirror_mode[] = {
  { "perfect mirror", 1.0, 0.0 },
  { "polished tile", 0.05, 0.02 },
  { "glossy tile", 0.05, 0.15 },
};
int mode = 1;
double reflectivity, roughness;

double theta = 0;

/* a shader for a glossy surface reflecting the environment captured in a cube map.
 * roughness is defined in the same way with rkglMirror (spread of the reflected image per
 * distance from the surface), which is equivalent to the angular spread of the reflected
 * direction multiplied by the cosine between the reflected direction and the normal.
 */
#define SHADER_VERT_CUBEMAP_MIRROR "\
varying vec3 pos;\
varying vec3 norm;\
void main(void)\
{\
  pos = vec3( gl_ModelViewMatrix * gl_Vertex );\
  norm = normalize( gl_NormalMatrix * gl_Normal );\
  gl_Position = ftransform();\
}"

#define SHADER_FRAG_CUBEMAP_MIRROR "\
varying vec3 pos;\
varying vec3 norm;\
uniform samplerCube environment_sampler;\
uniform mat4 ViewTranspose;\
uniform float reflectivity;\
uniform float roughness;\
const int tap_num = 16;\
vec4 environment_color(vec3 r, float cos_ref)\
{\
  if( roughness <= 0.0 ) return textureCube( environment_sampler, r );\
  vec3 t = normalize( cross( r, abs( r.z ) < 0.99 ? vec3( 0.0, 0.0, 1.0 ) : vec3( 1.0, 0.0, 0.0 ) ) );\
  vec3 b = cross( r, t );\
  float spread = 0.5 * roughness * cos_ref;\
  vec4 c = vec4( 0.0 );\
  for( int i=0; i<tap_num; i++ ){\
    float a = 2.3999632 * float(i);\
    float s = spread * sqrt( ( float(i) + 0.5 ) / float(tap_num) );\
    c += textureCube( environment_sampler, r + s * ( cos( a ) * t + sin( a ) * b ) );\
  }\
  return c / float(tap_num);\
}\
void main(void)\
{\
  vec3 lv = gl_LightSource[0].position.xyz - pos * gl_LightSource[0].position.w;\
  float d = length( lv );\
  float attenuation = gl_LightSource[0].position.w == 0.0 ? 1.0 :\
    1.0 / ( gl_LightSource[0].constantAttenuation\
          + gl_LightSource[0].linearAttenuation * d\
          + gl_LightSource[0].quadraticAttenuation * d * d );\
  lv = normalize( lv );\
  vec3 n = normalize( norm );\
  vec4 ambient = gl_FrontLightProduct[0].ambient;\
  float cos_norm_lv = dot( n, lv );\
  vec4 diffuse = gl_FrontLightProduct[0].diffuse * max( 0.0, cos_norm_lv );\
  vec3 view = normalize( -pos );\
  vec3 hv = normalize( lv + view );\
  float ref_shininess = pow( max( dot( n, hv ), 0.0 ), gl_FrontMaterial.shininess );\
  if( cos_norm_lv <= 0.0 ) ref_shininess = 0.0;\
  vec4 specular = gl_FrontLightProduct[0].specular * ref_shininess;\
  float fresnel = reflectivity + ( 1.0 - reflectivity ) * pow( 1.0 - max( dot( n, view ), 0.0 ), 5.0 );\
  vec3 r = normalize( vec3( ViewTranspose * vec4( reflect( -view, n ), 0.0 ) ) );\
  vec4 color_reflect = environment_color( r, max( dot( n, view ), 0.0 ) );\
  gl_FragColor.rgb = mix( ( ambient.rgb + diffuse.rgb ) * attenuation, color_reflect.rgb, fresnel ) + specular.rgb * attenuation;\
  gl_FragColor.a = 1.0;\
}"

/* objects other than the mirror */
int sphere_id, box_id, cyl_id;

void init_objects(void)
{
  zVec3D c1, c2;
  zOpticalInfo oi;
  zSphere3D sphere;
  zBox3D box;
  zCyl3D cyl;

  zVec3DCreate( &c1, 0, 0, 0 );
  zSphere3DCreate( &sphere, &c1, 1.0, 32 );
  zOpticalInfoCreateSimple( &oi, 0.8, 0.1, 0.1, NULL );
  sphere_id = rkglBeginList();
  rkglMaterial( &oi );
  rkglSphere( &sphere, RKGL_FACE );
  glEndList();

  zVec3DCreate( &c1, 0, 1, 1.0 );
  zBox3DCreateAlign( &box, &c1, 1.5, 1.5, 2.0 );
  zOpticalInfoCreateSimple( &oi, 0.1, 0.6, 0.9, NULL );
  box_id = rkglBeginList();
  rkglMaterial( &oi );
  rkglBox( &box, RKGL_FACE );
  glEndList();

  zVec3DCreate( &c1, 0, 0, 0 );
  zVec3DCreate( &c2, 0, 0, 3.0 );
  zCyl3DCreate( &cyl, &c1, &c2, 0.5, 32 );
  zOpticalInfoCreateSimple( &oi, 0.9, 0.8, 0.2, NULL );
  cyl_id = rkglBeginList();
  rkglMaterial( &oi );
  rkglCyl( &cyl, RKGL_FACE );
  glEndList();
}

void objects(void)
{
  glPushMatrix();
  glTranslated( 0, -2, 1.2 + 1.0 * sin(theta) );
  glCallList( sphere_id );
  glPopMatrix();

  glCallList( box_id );

  glPushMatrix();
  glTranslated( -3, 3 * cos(theta), 0 );
  glCallList( cyl_id );
  glPopMatrix();
}

/* viewpoint of the environment */
void set_cubemap_center(void)
{
  if( cubemap_at_mirrored_eye ){ /* exact for a planar mirror on the xy-plane */
    zVec3DCopy( zFrame3DPos(&cam.viewframe), &cubemap_center );
    cubemap_center.c.z = -cubemap_center.c.z;
  } else /* center of the floor */
    zVec3DZero( &cubemap_center );
}

void display(void)
{
  set_cubemap_center();
  /* the floor itself is not captured in the cube map */
  rkglCubeMapUpdate( &cubemap, &cam, &light, &cubemap_center, objects );
  rkglCameraPut( &cam );
  rkglLightPut( &light );
  glPushMatrix();
  rkglClear();
  glUseProgram( shader );
  rkglShaderSetUniform1f( shader, "reflectivity", reflectivity );
  rkglShaderSetUniform1f( shader, "roughness", roughness );
  rkglShaderSetViewMatTranspose( shader );
  glActiveTexture( GL_TEXTURE0 );
  rkglCubeMapBind( &cubemap );
  rkglShaderSetUniform1i( shader, "environment_sampler", 0 );
  glCallList( floor_id );
  rkglCubeMapUnbind();
  glUseProgram( 0 );
  objects();
  glPopMatrix();
  glutSwapBuffers();
  theta += zDeg2Rad(0.5);
}

void set_mode(void)
{
  reflectivity = mirror_mode[mode].reflectivity;
  roughness = mirror_mode[mode].roughness;
  eprintf( "%s (reflectivity=%g, roughness=%g)\n", mirror_mode[mode].name, reflectivity, roughness );
}

void keyboard(unsigned char key, int x, int y)
{
  switch( key ){
  case 'm':
    if( ++mode >= MIRROR_MODE_NUM ) mode = 0;
    set_mode();
    break;
  case '+':
    roughness += 0.01;
    eprintf( "roughness=%g\n", roughness );
    break;
  case '-':
    roughness = zMax( roughness - 0.01, 0 );
    eprintf( "roughness=%g\n", roughness );
    break;
  case 'c': /* switch the center of the cube map */
    cubemap_at_mirrored_eye = !cubemap_at_mirrored_eye;
    eprintf( "center of cube map: %s\n", cubemap_at_mirrored_eye ? "mirrored eye" : "center of floor" );
    break;
  case 'p': /* switch the light source between point and parallel ones */
    if( light.pos[3] == 0 )
      rkglLightSetPos( &light, light.pos[0], light.pos[1], light.pos[2] );
    else
      rkglLightSetPosParallel( &light, light.pos[0], light.pos[1], light.pos[2] );
    eprintf( "%s light\n", light.pos[3] == 0 ? "parallel" : "point" );
    break;
  case 'q': case 'Q': case '\033':
    glDeleteProgram( shader );
    rkglCubeMapDestroy( &cubemap );
    exit( EXIT_SUCCESS );
  default: ;
  }
}

/* floor: checkerboard on the xy-plane */
#define FLOOR_SIZE 10.0
void init_floor(void)
{
  zVec3D pc0, pc1, pc2;
  zOpticalInfo oi, oi2;

  zOpticalInfoCreate( &oi,  0.3, 0.3, 0.3, 0.6, 0.6, 0.6, 1.0, 1.0, 1.0, 0.3, 1.0, NULL );
  zOpticalInfoCreate( &oi2, 0.1, 0.1, 0.1, 0.1, 0.1, 0.1, 1.0, 1.0, 1.0, 0.3, 1.0, NULL );
  zVec3DCreate( &pc0, -FLOOR_SIZE, -FLOOR_SIZE, 0 );
  zVec3DCreate( &pc1,  FLOOR_SIZE, -FLOOR_SIZE, 0 );
  zVec3DCreate( &pc2, -FLOOR_SIZE,  FLOOR_SIZE, 0 );
  floor_id = rkglBeginList();
  rkglCheckerBoard( &pc0, &pc1, &pc2, 10, 10, &oi, &oi2 );
  glEndList();

  if( !rkglCubeMapCreate( &cubemap, 0 ) ) exit( EXIT_FAILURE );
  shader = rkglShaderCreate( SHADER_VERT_CUBEMAP_MIRROR, SHADER_FRAG_CUBEMAP_MIRROR );
  set_mode();
}

void init(void)
{
  rkglCameraInit( &cam );
  rkglCameraSetBackground( &cam, 0.6, 0.8, 1.0 );
  rkglCameraLookAt( &cam, 12, 4, 5, 0, 0, 1, 0, 0, 1 );
  rkglCameraSetViewvolumeZFovy( &cam, 1, 100, 40.0 );
  rkglSetDefaultCamera( &cam );

  glEnable( GL_LIGHTING );
  rkglLightCreate( &light, 0.4, 0.4, 0.4, 0.8, 0.8, 0.8, 1.0, 1.0, 1.0, NULL );
  rkglLightMove( &light, 5, 3, 10 );
  rkglLightSetAttenuationConst( &light, 1.0 );

  init_objects();
  init_floor();
}

int main(int argc, char *argv[])
{
  rkglInitGLUT( &argc, argv );
  rkglWindowCreateGLUT( 0, 0, 640, 480, argv[0] );
  glutDisplayFunc( display );
  glutKeyboardFunc( keyboard );
  init();
  glutMainLoop();
  return 0;
}
