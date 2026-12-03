/* RoKi-GL - Robot Kinetics library: visualization using OpenGL
 * Copyright (C) 2000 Tomomichi Sugihara (Zhidao)
 *
 * rkgl_optic - optics.
 */

#include <roki_gl/rkgl_optic.h>

/* color material */

static GLfloat _rkglRGBIntensifyElem(GLfloat orgcolor, GLfloat d)
{
  return zLimit( orgcolor + d, 0.0, 1.0 );
}

void rkglRGBIntensify(GLfloat dr, GLfloat dg, GLfloat db)
{
  GLfloat color[4];
  zRGB rgb;

  glGetFloatv( GL_CURRENT_COLOR, color );
  rgb.r = _rkglRGBIntensifyElem( color[0], dr );
  rgb.g = _rkglRGBIntensifyElem( color[1], dg );
  rgb.b = _rkglRGBIntensifyElem( color[2], db );
  rkglRGB( &rgb );
}

void rkglRGBByStr(const char *str)
{
  zRGB rgb;

  rkglRGB( zRGBByStr( &rgb, str ) );
}

void rkglColor24(unsigned int color)
{
  glColor3ub( ( color & 0xff0000 ) >> 16, ( color & 0xff00 ) >> 8, ( color & 0xff ) );
}

void rkglMaterialRGBA(zRGB *rgb, float alpha)
{
  GLfloat color[4];

  color[3] = alpha;
  zRGB2fv( rgb, color );
  glMaterialfv( GL_FRONT, GL_AMBIENT_AND_DIFFUSE, color );
}

void rkglMaterialWhite(void)
{
  rkglMaterialRGBA( ZRGBWHITE, 1.0 );
}

void rkglMaterialOpticalInfo(zOpticalInfo *oi)
{
  GLfloat color[4];

  color[3] = oi->opacity; /* alpha value */
  /* ambient */
  zRGB2fv( &oi->ambient, color );
  glMaterialfv( GL_FRONT, GL_AMBIENT, color );
  /* diffuse */
  zRGB2fv( &oi->diffuse, color );
  glMaterialfv( GL_FRONT, GL_DIFFUSE, color );
  /* specular */
  zRGB2fv( &oi->specular, color );
  glMaterialfv( GL_FRONT, GL_SPECULAR, color );
  /* shininess converted from roughness, which has to be within [0,128] in OpenGL */
  color[0] = zMin( zOpticalInfoShininess( oi ), 128 );
  glMaterialfv( GL_FRONT, GL_SHININESS, color );
}

void rkglMaterial(zOpticalInfo *oi)
{
  oi ? rkglMaterialOpticalInfo( oi ) : rkglMaterialWhite();
}

/* lighting */

/* initialize a light. */
rkglLight *rkglLightInit(rkglLight *light)
{
  zNameSetPtr( light, NULL );
  light->id = 0; /* not assigned */
  rkglFloat4( light->pos, 0, 0, 1, 0 );
  rkglFloat3To4( light->ambient, 0, 0, 0 );
  rkglFloat3To4( light->diffuse, 1, 1, 1 );
  rkglFloat3To4( light->specular, 1, 1, 1 );
  light->is_spotlight = false;
  rkglFloat3To4( light->direction, 0, 0, -1 );
  light->cutoffangle = 180;
  light->exponent = 0;
  light->is_attenuated = false;
  rkglFloat3( light->attenuation, 1, 0, 0 );
  return light;
}

/* identifiers of light sources in use (the i-th bit for GL_LIGHT0+i) */
static unsigned long __rkgl_light_in_use = 0;

/* assign a new light. */
static GLenum _rkglLightNew(void)
{
  GLint num_max_light;
  int i;

  glGetIntegerv( GL_MAX_LIGHTS, &num_max_light );
  if( num_max_light > (int)( sizeof(__rkgl_light_in_use) * 8 ) )
    num_max_light = sizeof(__rkgl_light_in_use) * 8;
  for( i=0; i<num_max_light; i++ )
    if( !( __rkgl_light_in_use & ( 1UL << i ) ) ){
      __rkgl_light_in_use |= 1UL << i;
      glEnable( GL_LIGHT0 + i );
      return GL_LIGHT0 + i;
    }
  ZRUNERROR( "no more light source available" );
  return 0;
}

/* release a light. */
static void _rkglLightRelease(GLenum id)
{
  GLfloat black[] = { 0, 0, 0, 1 };

  /* zero colors so that shaders iterating over lights ignore it */
  glLightfv( id, GL_AMBIENT,  black );
  glLightfv( id, GL_DIFFUSE,  black );
  glLightfv( id, GL_SPECULAR, black );
  glDisable( id );
  __rkgl_light_in_use &= ~( 1UL << ( id - GL_LIGHT0 ) );
}

/* count the number of light sources up to the last one in use. */
int rkglLightNum(void)
{
  int num;

  for( num=0; num<(int)( sizeof(__rkgl_light_in_use) * 8 ) && ( __rkgl_light_in_use >> num ); num++ );
  return num;
}

/* create a light source. */
bool rkglLightCreate(rkglLight *light, GLfloat ar, GLfloat ag, GLfloat ab, GLfloat dr, GLfloat dg, GLfloat db, GLfloat sr, GLfloat sg, GLfloat sb, const char *name)
{
  rkglLightInit( light );
  if( name && !zNameSet( light, name ) ) return false;
  if( ( light->id = _rkglLightNew() ) == 0 ){
    zNameFree( light );
    return false;
  }
  rkglLightSetAmbient( light, ar, ag, ab );
  rkglLightSetDiffuse( light, dr, dg, db );
  rkglLightSetSpecular( light, sr, sg, sb );
  rkglLightLoad( light );
  return true;
}

/* destroy a light source. */
void rkglLightDestroy(rkglLight *light)
{
  if( light->id != 0 ) _rkglLightRelease( light->id );
  zNameFree( light );
  rkglLightInit( light );
}

/* send attenuation coefficients of a light source to the GL server. */
static void _rkglLightPutAttenuation(rkglLight *light)
{
  GLfloat d1 = 0, d2 = 0;

  if( light->pos[3] != 0 ){ /* attenuation is ignored for a directional light */
    d1 = fabs(light->pos[0]) + fabs(light->pos[1]) + fabs(light->pos[2]);
    d2 = zSqr(light->pos[0]) + zSqr(light->pos[1]) + zSqr(light->pos[2]);
  }
  glLightf( light->id, GL_CONSTANT_ATTENUATION, light->attenuation[0] );
  glLightf( light->id, GL_LINEAR_ATTENUATION,    d1 > 0 ? light->attenuation[1] / d1 : light->attenuation[1] );
  glLightf( light->id, GL_QUADRATIC_ATTENUATION, d2 > 0 ? light->attenuation[2] / d2 : light->attenuation[2] );
}

/* put a light source. */
void rkglLightPut(rkglLight *light)
{
  if( light->id == 0 && ( light->id = _rkglLightNew() ) == 0 ) return;
  glEnable( light->id ); /* for another GL context */
  glLightfv( light->id, GL_POSITION, light->pos );
  rkglLightLoad( light );
  glLightfv( light->id, GL_SPOT_DIRECTION, light->direction );
  glLightf(  light->id, GL_SPOT_CUTOFF,    light->cutoffangle );
  glLightf(  light->id, GL_SPOT_EXPONENT,  light->exponent );
  _rkglLightPutAttenuation( light );
}

/* move a light source (TO BE REMOVED). */
void rkglLightMove(rkglLight *light, GLfloat x, GLfloat y, GLfloat z)
{
  rkglLightSetPos( light, x, y, z );
  rkglLightPut( light );
}

/* parse ZTK format */

#define RKGL_LIGHT_PARALLEL "parallel"

static void *_rkglLightNameFromZTK(void *obj, int i, void *arg, ZTK *ztk){
  zNameSet( (rkglLight*)obj, ZTKVal(ztk) );
  return zNamePtr((rkglLight*)obj) ? obj : NULL;
}
static void *_rkglLightPosFromZTK(void *obj, int i, void *arg, ZTK *ztk){
  double x, y, z;
  x = ZTKDouble(ztk);
  y = ZTKDouble(ztk);
  z = ZTKDouble(ztk);
  if( ZTKValPtr(ztk) ){
    if( ZTKValCmp( ztk, RKGL_LIGHT_PARALLEL ) ){
      rkglLightSetPosParallel( (rkglLight*)obj, x, y, z );
      return obj;
    }
    ZRUNWARN( "unknown light type %s, regarded as a point light", ZTKVal(ztk) );
  }
  rkglLightSetPos( (rkglLight*)obj, x, y, z );
  return obj;
}
static void *_rkglLightAmbientFromZTK(void *obj, int i, void *arg, ZTK *ztk){
  double r, g, b;
  r = ZTKDouble(ztk);
  g = ZTKDouble(ztk);
  b = ZTKDouble(ztk);
  rkglLightSetAmbient( (rkglLight*)obj, r, g, b );
  return obj;
}
static void *_rkglLightDiffuseFromZTK(void *obj, int i, void *arg, ZTK *ztk){
  double r, g, b;
  r = ZTKDouble(ztk);
  g = ZTKDouble(ztk);
  b = ZTKDouble(ztk);
  rkglLightSetDiffuse( (rkglLight*)obj, r, g, b );
  return obj;
}
static void *_rkglLightSpecularFromZTK(void *obj, int i, void *arg, ZTK *ztk){
  double r, g, b;
  r = ZTKDouble(ztk);
  g = ZTKDouble(ztk);
  b = ZTKDouble(ztk);
  rkglLightSetSpecular( (rkglLight*)obj, r, g, b );
  return obj;
}
static void *_rkglLightDirectionFromZTK(void *obj, int i, void *arg, ZTK *ztk){
  double x, y, z;
  x = ZTKDouble(ztk);
  y = ZTKDouble(ztk);
  z = ZTKDouble(ztk);
  rkglLightSetDirection( (rkglLight*)obj, x, y, z );
  return obj;
}
static void *_rkglLightCutoffAngleFromZTK(void *obj, int i, void *arg, ZTK *ztk){
  double val;
  val = ZTKDouble(ztk);
  rkglLightSetCutoffAngle( (rkglLight*)obj, val );
  return obj;
}
static void *_rkglLightExponentFromZTK(void *obj, int i, void *arg, ZTK *ztk){
  double val;
  val = ZTKDouble(ztk);
  rkglLightSetExponent( (rkglLight*)obj, val );
  return obj;
}
static void *_rkglLightAttenuationFromZTK(void *obj, int i, void *arg, ZTK *ztk){
  double ac, al, aq;
  ac = ZTKDouble(ztk);
  al = ZTKDouble(ztk);
  aq = ZTKDouble(ztk);
  rkglLightSetAttenuation( (rkglLight*)obj, ac, al, aq );
  return obj;
}

static bool _rkglLightNameFPrint(FILE *fp, int i, const void *obj){
  if( !zNamePtr((rkglLight*)obj) ) return false;
  fprintf( fp, "%s\n", zName((rkglLight*)obj) );
  return true;
}
static bool _rkglLightPosFPrint(FILE *fp, int i, const void *obj){
  fprintf( fp, "%g, %g, %g", ((rkglLight*)obj)->pos[0], ((rkglLight*)obj)->pos[1], ((rkglLight*)obj)->pos[2] );
  if( ((rkglLight*)obj)->pos[3] == 0 ) fprintf( fp, ", %s", RKGL_LIGHT_PARALLEL );
  fprintf( fp, "\n" );
  return true;
}
static bool _rkglLightAmbientFPrint(FILE *fp, int i, const void *obj){
  fprintf( fp, "%g, %g, %g\n", ((rkglLight*)obj)->ambient[0], ((rkglLight*)obj)->ambient[1], ((rkglLight*)obj)->ambient[2] );
  return true;
}
static bool _rkglLightDiffuseFPrint(FILE *fp, int i, const void *obj){
  fprintf( fp, "%g, %g, %g\n", ((rkglLight*)obj)->diffuse[0], ((rkglLight*)obj)->diffuse[1], ((rkglLight*)obj)->diffuse[2] );
  return true;
}
static bool _rkglLightSpecularFPrint(FILE *fp, int i, const void *obj){
  fprintf( fp, "%g, %g, %g\n", ((rkglLight*)obj)->specular[0], ((rkglLight*)obj)->specular[1], ((rkglLight*)obj)->specular[2] );
  return true;
}
static bool _rkglLightDirectionFPrint(FILE *fp, int i, const void *obj){
  if( !((rkglLight*)obj)->is_spotlight ) return false;
  fprintf( fp, "%g, %g, %g\n", ((rkglLight*)obj)->direction[0], ((rkglLight*)obj)->direction[1], ((rkglLight*)obj)->direction[2] );
  return true;
}
static bool _rkglLightCutoffAngleFPrint(FILE *fp, int i, const void *obj){
  if( !((rkglLight*)obj)->is_spotlight ) return false;
  fprintf( fp, "%g\n", ((rkglLight*)obj)->cutoffangle );
  return true;
}
static bool _rkglLightExponentFPrint(FILE *fp, int i, const void *obj){
  if( !((rkglLight*)obj)->is_spotlight ) return false;
  fprintf( fp, "%g\n", ((rkglLight*)obj)->exponent );
  return true;
}
static bool _rkglLightAttenuationFPrint(FILE *fp, int i, const void *obj){
  if( !((rkglLight*)obj)->is_attenuated ) return false;
  fprintf( fp, "%g, %g, %g\n", ((rkglLight*)obj)->attenuation[0], ((rkglLight*)obj)->attenuation[1], ((rkglLight*)obj)->attenuation[2] );
  return true;
}

static const ZTKPrp __ztk_prp_light[] = {
  { ZTK_KEY_ROKIGL_LIGHT_NAME,        1, _rkglLightNameFromZTK,        _rkglLightNameFPrint },
  { ZTK_KEY_ROKIGL_LIGHT_POS,         1, _rkglLightPosFromZTK,         _rkglLightPosFPrint },
  { ZTK_KEY_ROKIGL_LIGHT_AMBIENT,     1, _rkglLightAmbientFromZTK,     _rkglLightAmbientFPrint },
  { ZTK_KEY_ROKIGL_LIGHT_DIFFUSE,     1, _rkglLightDiffuseFromZTK,     _rkglLightDiffuseFPrint },
  { ZTK_KEY_ROKIGL_LIGHT_SPECULAR,    1, _rkglLightSpecularFromZTK,    _rkglLightSpecularFPrint },
  { ZTK_KEY_ROKIGL_LIGHT_DIRECTION,   1, _rkglLightDirectionFromZTK,   _rkglLightDirectionFPrint },
  { ZTK_KEY_ROKIGL_LIGHT_CUTOFFANGLE, 1, _rkglLightCutoffAngleFromZTK, _rkglLightCutoffAngleFPrint },
  { ZTK_KEY_ROKIGL_LIGHT_EXPONENT,    1, _rkglLightExponentFromZTK,    _rkglLightExponentFPrint },
  { ZTK_KEY_ROKIGL_LIGHT_ATTENUATION, 1, _rkglLightAttenuationFromZTK, _rkglLightAttenuationFPrint },
};

/* read a lighting information from a ZTK format processor. */
rkglLight *rkglLightFromZTK(rkglLight *light, ZTK *ztk)
{
  rkglLightInit( light );
  if( !_ZTKEvalKey( light, NULL, ztk, __ztk_prp_light ) ) return NULL;
  return light;
}

/* print out a lighting information to a file. */
void rkglLightFPrintZTK(FILE *fp, const rkglLight *light)
{
  if( !light ) return;
  _ZTKPrpKeyFPrint( fp, light, __ztk_prp_light );
  fprintf( fp, "\n" );
}

/* light array */

/* allocate an array of lights. */
bool rkglLightArrayAlloc(rkglLightArray *lightarray, int num)
{
  int i;

  zArrayAlloc( lightarray, rkglLight, num );
  for( i=0; i<zArraySize(lightarray); i++ )
    rkglLightInit( zArrayElemNC(lightarray,i) );
  return zArraySize(lightarray) != 0 ? true : false;
}

/* free an array of lights. */
void rkglLightArrayFree(rkglLightArray *lightarray)
{
  int i;

  for( i=0; i<zArraySize(lightarray); i++ )
    rkglLightDestroy( zArrayElemNC(lightarray,i) );
  zArrayFree( lightarray );
}

/* find a light from an array by name. */
rkglLight *rkglLightArrayFindByName(const rkglLightArray *lightarray, const char *name)
{
  rkglLight *light;

  zArrayFindName( lightarray, name, light );
  return light;
}

static void *_rkglLightArrayLightFromZTK(void *obj, int i, void *arg, ZTK *ztk)
{
  rkglLight *light;
  int j;

  if( !( light = rkglLightFromZTK( zArrayElemNC((rkglLightArray*)obj,i), ztk ) ) ) return NULL;
  if( zNamePtr(light) )
    for( j=0; j<i; j++ )
      if( zNamePtr(zArrayElemNC((rkglLightArray*)obj,j)) &&
          strcmp( zName(light), zName(zArrayElemNC((rkglLightArray*)obj,j)) ) == 0 ){
        ZRUNWARN( "light %s duplicated", zName(light) );
        break;
      }
  return light;
}

static bool _rkglLightArrayLightFPrintZTK(FILE *fp, int i, const void *obj)
{
  rkglLightFPrintZTK( fp, zArrayElemNC((rkglLightArray*)obj,i) );
  return true;
}

static const ZTKPrp __ztk_prp_lightarray[] = {
  { ZTK_TAG_ROKIGL_LIGHT, -1, _rkglLightArrayLightFromZTK, _rkglLightArrayLightFPrintZTK },
};

/* read properties of lights from a ZTK format processor. */
bool rkglLightArrayFromZTK(rkglLightArray *lightarray, ZTK *ztk)
{
  int num;

  if( ( num = ZTKCountTag( ztk, ZTK_TAG_ROKIGL_LIGHT ) ) == 0 ) return true;
  if( !rkglLightArrayAlloc( lightarray, num ) ) return false;
  _ZTKEvalTag( lightarray, NULL, ztk, __ztk_prp_lightarray );
  return true;
}

/* print properties of lights out to a file. */
void rkglLightArrayFPrintZTK(FILE *fp, const rkglLightArray *lightarray)
{
  ZTKPrp *prp;
  size_t prpnum;

  prpnum = _ZTKPrpNum( __ztk_prp_lightarray );
  if( !( prp = ZTKPrpDup( __ztk_prp_lightarray, prpnum ) ) ){
    ZALLOCERROR();
    return;
  }
  ZTKPrpSetNum( prp, prpnum, ZTK_TAG_ROKIGL_LIGHT, zArraySize(lightarray) );
  ZTKPrpTagFPrint( fp, lightarray, prp, prpnum );
  free( prp );
}

/* read multiple lights from a ZTK format file. */
rkglLightArray *rkglLightArrayReadZTK(rkglLightArray *lightarray, const char filename[])
{
  ZTK ztk;

  ZTKInit( &ztk );
  ZTKParse( &ztk, filename );
  if( !rkglLightArrayFromZTK( lightarray, &ztk ) ) lightarray = NULL;
  ZTKDestroy( &ztk );
  return lightarray;
}

/* write multiple lights to a ZTK format file. */
bool rkglLightArrayWriteZTK(const rkglLightArray *lightarray, const char filename[])
{
  FILE *fp;

  if( !( fp = zOpenZTKFile( filename, "w" ) ) ){
    ZOPENERROR( filename );
    return false;
  }
  rkglLightArrayFPrintZTK( fp, lightarray );
  fclose( fp );
  return true;
}

/* fog effect */

/* initialize a fog. */
rkglFog *rkglFogInit(rkglFog *fog)
{
  rkglFogSetColor( fog, 0, 0, 0 );
  rkglFogSetExp( fog, 1 );
  return fog;
}

/* enable a fog. */
void rkglFogEnable(const rkglFog *fog)
{
  glFogi( GL_FOG_MODE, fog->mode );
  glFogfv( GL_FOG_COLOR, fog->color );
  if( fog->mode == GL_LINEAR ){
    glFogf( GL_FOG_START, fog->param.range.start );
    glFogf( GL_FOG_END,   fog->param.range.end );
  } else
    glFogf( GL_FOG_DENSITY, fog->param.density );
  glEnable( GL_FOG );
}

/* parse ZTK format */

static const struct{
  const char *str;
  GLint mode;
} __rkgl_fog_mode[] = {
  { "exp",    GL_EXP },
  { "exp2",   GL_EXP2 },
  { "linear", GL_LINEAR },
  { NULL, 0 },
};

static void *_rkglFogModeFromZTK(void *obj, int i, void *arg, ZTK *ztk){
  rkglFog *fog;
  int j;
  GLfloat val[2];

  fog = (rkglFog *)obj;
  for( j=0; __rkgl_fog_mode[j].str; j++ )
    if( ZTKValCmp( ztk, __rkgl_fog_mode[j].str ) ) break;
  if( !__rkgl_fog_mode[j].str ){
    ZRUNERROR( "unknown fog mode: %s", ZTKVal(ztk) );
    return NULL;
  }
  ZTKValNext( ztk );
  if( __rkgl_fog_mode[j].mode == GL_LINEAR ){
    val[0] = ZTKValPtr(ztk) ? ZTKDouble(ztk) : 0; /* default values of OpenGL */
    val[1] = ZTKValPtr(ztk) ? ZTKDouble(ztk) : 1;
    rkglFogSetLinear( fog, val[0], val[1] );
  } else{
    fog->mode = __rkgl_fog_mode[j].mode;
    fog->param.density = ZTKValPtr(ztk) ? ZTKDouble(ztk) : 1;
  }
  return fog;
}
static void *_rkglFogColorFromZTK(void *obj, int i, void *arg, ZTK *ztk){
  double r, g, b;
  r = ZTKDouble(ztk);
  g = ZTKDouble(ztk);
  b = ZTKDouble(ztk);
  rkglFogSetColor( (rkglFog*)obj, r, g, b );
  return obj;
}

static bool _rkglFogModeFPrint(FILE *fp, int i, const void *obj){
  const rkglFog *fog;
  int j;

  fog = (const rkglFog *)obj;
  for( j=0; __rkgl_fog_mode[j].str; j++ )
    if( fog->mode == __rkgl_fog_mode[j].mode ) break;
  if( !__rkgl_fog_mode[j].str ) return false;
  if( fog->mode == GL_LINEAR )
    fprintf( fp, "%s %g, %g\n", __rkgl_fog_mode[j].str, fog->param.range.start, fog->param.range.end );
  else
    fprintf( fp, "%s %g\n", __rkgl_fog_mode[j].str, fog->param.density );
  return true;
}
static bool _rkglFogColorFPrint(FILE *fp, int i, const void *obj){
  fprintf( fp, "%g, %g, %g\n", ((rkglFog*)obj)->color[0], ((rkglFog*)obj)->color[1], ((rkglFog*)obj)->color[2] );
  return true;
}

static const ZTKPrp __ztk_prp_fog[] = {
  { ZTK_KEY_ROKIGL_FOG_MODE,  1, _rkglFogModeFromZTK,  _rkglFogModeFPrint },
  { ZTK_KEY_ROKIGL_FOG_COLOR, 1, _rkglFogColorFromZTK, _rkglFogColorFPrint },
};

static void *_rkglFogFromZTK(void *obj, int i, void *arg, ZTK *ztk){
  return _ZTKEvalKey( obj, arg, ztk, __ztk_prp_fog );
}
static bool _rkglFogFPrintZTK(FILE *fp, int i, const void *obj){
  rkglFogFPrintZTK( fp, (const rkglFog *)obj );
  return true;
}

static const ZTKPrp __ztk_prp_tag_fog[] = {
  { ZTK_TAG_ROKIGL_FOG, 1, _rkglFogFromZTK, _rkglFogFPrintZTK },
};

/* read a fog from a ZTK format processor. */
rkglFog *rkglFogFromZTK(rkglFog *fog, ZTK *ztk)
{
  rkglFogInit( fog );
  if( ZTKCountTag( ztk, ZTK_TAG_ROKIGL_FOG ) == 0 ) return NULL;
  return (rkglFog *)_ZTKEvalTag( fog, NULL, ztk, __ztk_prp_tag_fog );
}

/* print out a fog to a file. */
void rkglFogFPrintZTK(FILE *fp, const rkglFog *fog)
{
  if( !fog ) return;
  _ZTKPrpKeyFPrint( fp, fog, __ztk_prp_fog );
  fprintf( fp, "\n" );
}

/* read a fog from a ZTK format file. */
rkglFog *rkglFogReadZTK(rkglFog *fog, const char filename[])
{
  ZTK ztk;

  ZTKInit( &ztk );
  ZTKParse( &ztk, filename );
  fog = rkglFogFromZTK( fog, &ztk );
  ZTKDestroy( &ztk );
  return fog;
}

/* write a fog to a ZTK format file. */
bool rkglFogWriteZTK(const rkglFog *fog, const char filename[])
{
  FILE *fp;

  if( !( fp = zOpenZTKFile( filename, "w" ) ) ){
    ZOPENERROR( filename );
    return false;
  }
  _ZTKPrpTagFPrint( fp, fog, __ztk_prp_tag_fog );
  fclose( fp );
  return true;
}
