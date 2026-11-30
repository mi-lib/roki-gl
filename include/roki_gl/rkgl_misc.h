/* RoKi-GL - Robot Kinetics library: visualization using OpenGL
 * Copyright (C) 2000 Tomomichi Sugihara (Zhidao)
 *
 * rkgl_misc - miscellanies.
 */

#ifndef __RKGL_MISC_H__
#define __RKGL_MISC_H__

#include <zeo/zeo.h>
#include <roki_gl/roki_gl_export.h>

#ifdef __ROKI_GL_USE_GLEW
#include <GL/glew.h>
#else
#define GL_GLEXT_PROTOTYPES
#include <GL/gl.h>
#endif /* __ROKI_GL_USE_GLEW */

#include <GL/glu.h>

__BEGIN_DECLS

__ROKI_GL_EXPORT void rkglEnableDefault(void);

#define rkglClear() glClear( GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT )
#define rkglClearColor(r,g,b) do{\
  glClearColor( r, g, b, 1.0 );\
  rkglClear();\
} while(0)

__ROKI_GL_EXPORT void rkglReadBuffer(GLuint type, int x, int  y, int width, int height, ubyte *buf);

#define rkglFloat3(array,f1,f2,f3) do{ \
  (array)[0] = (f1); (array)[1] = (f2); (array)[2] = (f3); \
} while(0)
#define rkglFloat4(array,f1,f2,f3,f4) do{ \
  rkglFloat3( array, f1, f2, f3 ); (array)[3] = (f4); \
} while(0)
#define rkglFloat3To4(array,f1,f2,f3) rkglFloat4( array, f1, f2, f3, 1.0 )

/* matrix operation */

/* why does not OpenGL have glMultInvMatrixd() ? */
/* NOTE: m is supposed to be a rigid transformation matrix (no scaling nor perspective). */
__ROKI_GL_EXPORT void rkglInvTranslated(const double m[16], double *x, double *y, double *z);
__ROKI_GL_EXPORT void rkglMultInvMatrixd(const double m[16]);
__ROKI_GL_EXPORT void rkglXformInvd(const double m[16], const double p[3], double px[3]);

/*! \brief inverse of a projection matrix.
 *
 * rkglXformInvProjectiond() solves p x = v for a homogeneous vector x, namely, x = p^-1 v.
 * rkglInvProjectiond() computes the inverse matrix of p and puts it into inv.
 * p is supposed to be a projection matrix in column-major order made by glFrustum() or glOrtho(),
 * except that the third row can be arbitrary. Namely, p[1], p[3], p[4], and p[7] have to be zero.
 * \return
 * rkglXformInvProjectiond() and rkglInvProjectiond() return the false value if p is singular, or
 * the true value otherwise.
 */
__ROKI_GL_EXPORT bool rkglXformInvProjectiond(const double p[16], const double v[4], double x[4]);
__ROKI_GL_EXPORT bool rkglInvProjectiond(const double p[16], double inv[16]);

/*! \brief translate coordinates. */
__ROKI_GL_EXPORT void rkglTranslate(zVec3D *v);
/*! \brief transform coordinates. */
__ROKI_GL_EXPORT void rkglXform(zFrame3D *f);
/*! \brief inverse transform coordinates. */
__ROKI_GL_EXPORT void rkglXformInv(zFrame3D *f);

/* display list */

__ROKI_GL_EXPORT int rkglBeginList(void);
__ROKI_GL_EXPORT void rkglDeleteList(int id);

/* GLEW */

#ifdef __ROKI_GL_USE_GLEW
__ROKI_GL_EXPORT bool rkglInitGLEW(void);
#endif /* __ROKI_GL_USE_GLEW */

/* applications */
#define ROKI_GL_LIB_MANDATORY(lib,app) do{\
  eprintf( "library %s is mandatory for %s.\n", lib, app );\
} while(0)

__END_DECLS

#endif /* __RKGL_MISC_H__ */
