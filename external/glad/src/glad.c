#include "../include/glad/glad.h"
#include <stdlib.h>
#include <string.h>


int gladLoadGLLoader(GLADloadproc loader) {
    if (!loader) return 0;
    (void)loader;
    return 1;
}

