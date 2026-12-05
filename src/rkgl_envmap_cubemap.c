/* RoKi-GL - Robot Kinetics library: visualization using OpenGL
 * Copyright (C) 2000 Tomomichi Sugihara (Zhidao)
 *
 * rkgl_envmap_cubemap - environment mapping: cube map for reflection and refraction.
 */

#include <roki_gl/rkgl_envmap.h>

/* cube map for reflection and refraction mapping */

/* near boundary of viewvolume to render the environment */
#define RKGL_CUBEMAP_NEAR 0.1

/* initialize a cube map. */
rkglCubeMap *rkglCubeMapInit(rkglCubeMap *cubemap)
{
  cubemap->size = RKGL_CUBEMAP_TEXTURE_SIZE;
  cubemap->texid = 0;
  cubemap->fb = 0;
  cubemap->rb = 0;
  return cubemap;
}

/* allocate six faces of the currently bound cube map texture. */
static void _rkglCubeMapGenTexture(int size)
{
  int i;

  for( i=0; i<6; i++ )
    glTexImage2D( rkgl_cubemap_id[i], 0, GL_RGBA, size, size, 0, GL_RGBA, GL_UNSIGNED_BYTE, 0 );
  glTexParameteri( GL_TEXTURE_CUBE_MAP, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE );
  glTexParameteri( GL_TEXTURE_CUBE_MAP, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE );
  glTexParameteri( GL_TEXTURE_CUBE_MAP, GL_TEXTURE_WRAP_R, GL_CLAMP_TO_EDGE );
  glTexParameteri( GL_TEXTURE_CUBE_MAP, GL_TEXTURE_MAG_FILTER, GL_LINEAR );
  /* mipmapped for blurring */
  glTexParameteri( GL_TEXTURE_CUBE_MAP, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR );
  glGenerateMipmapEXT( GL_TEXTURE_CUBE_MAP );
#ifdef __ROKI_GL_USE_GLEW
  /* filter across the edges of faces, which matters for coarse mipmap levels */
  if( GLEW_VERSION_3_2 || GLEW_ARB_seamless_cube_map ) glEnable( GL_TEXTURE_CUBE_MAP_SEAMLESS );
#endif /* __ROKI_GL_USE_GLEW */
}

/* create a cube map. */
bool rkglCubeMapCreate(rkglCubeMap *cubemap, int size)
{
  GLint fb_prev;
  bool ret = true;

  rkglCubeMapInit( cubemap );
  if( size > 0 ) cubemap->size = size;
  /* cube map texture */
  glGenTextures( 1, &cubemap->texid );
  glBindTexture( GL_TEXTURE_CUBE_MAP, cubemap->texid );
  _rkglCubeMapGenTexture( cubemap->size );
  glBindTexture( GL_TEXTURE_CUBE_MAP, 0 );
  /* renderbuffer for depth shared by all faces */
  glGenRenderbuffersEXT( 1, &cubemap->rb );
  glBindRenderbufferEXT( GL_RENDERBUFFER_EXT, cubemap->rb );
  glRenderbufferStorageEXT( GL_RENDERBUFFER_EXT, GL_DEPTH_COMPONENT, cubemap->size, cubemap->size );
  glBindRenderbufferEXT( GL_RENDERBUFFER_EXT, 0 );
  /* framebuffer */
  glGetIntegerv( GL_FRAMEBUFFER_BINDING_EXT, &fb_prev );
  glGenFramebuffersEXT( 1, &cubemap->fb );
  glBindFramebufferEXT( GL_FRAMEBUFFER_EXT, cubemap->fb );
  glFramebufferRenderbufferEXT( GL_FRAMEBUFFER_EXT, GL_DEPTH_ATTACHMENT_EXT, GL_RENDERBUFFER_EXT, cubemap->rb );
  glFramebufferTexture2DEXT( GL_FRAMEBUFFER_EXT, GL_COLOR_ATTACHMENT0_EXT, rkgl_cubemap_id[0], cubemap->texid, 0 );
  if( glCheckFramebufferStatusEXT( GL_FRAMEBUFFER_EXT ) != GL_FRAMEBUFFER_COMPLETE_EXT ){
    ZRUNWARN( "the current framebuffer status is unsupported" );
    ret = false;
  }
  glBindFramebufferEXT( GL_FRAMEBUFFER_EXT, fb_prev );
  return ret;
}

/* destroy a cube map. */
void rkglCubeMapDestroy(rkglCubeMap *cubemap)
{
  if( cubemap->fb != 0 ) glDeleteFramebuffersEXT( 1, &cubemap->fb );
  if( cubemap->rb != 0 ) glDeleteRenderbuffersEXT( 1, &cubemap->rb );
  if( cubemap->texid != 0 ) glDeleteTextures( 1, &cubemap->texid );
  cubemap->texid = 0;
  cubemap->fb = 0;
  cubemap->rb = 0;
}

#ifdef __cplusplus
#define _vec3D_(x,y,z) { x, y, z }
#else
#define _vec3D_(x,y,z) { { x, y, z } }
#endif /* __cplusplus */

/* update a cube map. */
void rkglCubeMapUpdate(rkglCubeMap *cubemap, rkglCamera *cam, rkglLight *light, const zVec3D *center, void (* draw)(void))
{
  rkglCamera view;
  static const zVec3D viewvec[] = {
    _vec3D_( 1.0, 0.0, 0.0 ),
    _vec3D_(-1.0, 0.0, 0.0 ),
    _vec3D_( 0.0, 1.0, 0.0 ),
    _vec3D_( 0.0,-1.0, 0.0 ),
    _vec3D_( 0.0, 0.0, 1.0 ),
    _vec3D_( 0.0, 0.0,-1.0 ),
  };
  static const zVec3D upvec[] = {
    _vec3D_( 0.0,-1.0, 0.0 ),
    _vec3D_( 0.0,-1.0, 0.0 ),
    _vec3D_( 0.0, 0.0, 1.0 ),
    _vec3D_( 0.0, 0.0,-1.0 ),
    _vec3D_( 0.0,-1.0, 0.0 ),
    _vec3D_( 0.0,-1.0, 0.0 ),
  };
  GLint fb_prev;
  int i;

  glGetIntegerv( GL_FRAMEBUFFER_BINDING_EXT, &fb_prev );
  glBindFramebufferEXT( GL_FRAMEBUFFER_EXT, cubemap->fb );
  rkglCameraInit( &view );
  rkglCameraCopyBackground( cam, &view );
  rkglCameraAdjustViewport( &view, 0, 0, cubemap->size, cubemap->size );
  rkglCameraSetViewvolumeZFovy( &view, RKGL_CUBEMAP_NEAR, cam->zfar, 90.0 );
  rkglCameraSetViewvolumeXYPerspective( &view, 1.0 );
  rkglCameraPutViewvolume( &view );
  for( i=0; i<6; i++ ){
    glFramebufferTexture2DEXT( GL_FRAMEBUFFER_EXT, GL_COLOR_ATTACHMENT0_EXT, rkgl_cubemap_id[i], cubemap->texid, 0 );
    rkglClear();
    rkglCameraLookAt( &view,
      center->c.x, center->c.y, center->c.z,
      center->c.x+viewvec[i].c.x, center->c.y+viewvec[i].c.y, center->c.z+viewvec[i].c.z,
      upvec[i].c.x, upvec[i].c.y, upvec[i].c.z );
    rkglCameraPut( &view );
    rkglLightPut( light );
    glPushMatrix();
    draw();
    glPopMatrix();
  }
  glBindFramebufferEXT( GL_FRAMEBUFFER_EXT, fb_prev );
  glBindTexture( GL_TEXTURE_CUBE_MAP, cubemap->texid );
  glGenerateMipmapEXT( GL_TEXTURE_CUBE_MAP );
  glBindTexture( GL_TEXTURE_CUBE_MAP, 0 );
  rkglCameraLoadViewport( cam );
  rkglCameraLoadViewvolume( cam );
}

#undef _vec3D_
