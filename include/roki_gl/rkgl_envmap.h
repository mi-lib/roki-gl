/* RoKi-GL - Robot Kinetics library: visualization using OpenGL
 * Copyright (C) 2000 Tomomichi Sugihara (Zhidao)
 *
 * rkgl_envmap - environment mapping (cube mapping/shadow mapping/mirroring/Fresnel shapes).
 */

#ifndef __RKGL_ENVMAP_H__
#define __RKGL_ENVMAP_H__

#include <roki_gl/rkgl_optic.h>
#include <roki_gl/rkgl_camera.h>
#include <roki_gl/rkgl_texture.h>
#include <roki_gl/rkgl_shape.h>

#ifdef __ROKI_GL_USE_GLEW
#include <roki_gl/rkgl_glsl.h>
#endif /* __ROKI_GL_USE_GLEW */

#include <roki_gl/rkgl_envmap_cubemap.h>
#include <roki_gl/rkgl_envmap_shadowmap.h>
#include <roki_gl/rkgl_envmap_mirror.h>
#include <roki_gl/rkgl_envmap_fresnel.h>

#endif /* __RKGL_ENVMAP_H__ */
