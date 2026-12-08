//
// Created by Nikolay Kanchevski on 08.12.26.
//

// Implement stb_image, which is built as part of its vendor library, so it gets none of the editor's compiler settings
#define STB_IMAGE_IMPLEMENTATION
#define STBI_NO_STDIO
#define STBI_NO_PIC
#define STBI_NO_PNM
#define STBI_NO_TGA
#include <stb_image.h>
