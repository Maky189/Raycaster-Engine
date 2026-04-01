#ifndef GLAD_GLAD_H
#define GLAD_GLAD_H

#ifdef __cplusplus
extern "C" {
#endif

typedef void *(*GLADloadproc)(const char *name);

int gladLoadGLLoader(GLADloadproc loader);

#ifdef __cplusplus
}
#endif

#endif /* GLAD_GLAD_H */
