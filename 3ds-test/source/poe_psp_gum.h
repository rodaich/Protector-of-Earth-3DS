#ifndef POE_PSP_GUM_H
#define POE_PSP_GUM_H
/* PSP sceGum-style matrix operations for the native ARM11/PICA200 port.
 * Matrices are column-major and multiply column vectors, matching GU/GUM.
 * Operations post-multiply the current matrix: M <- M * T.
 */
typedef struct { float m[16]; } PoeGumMatrix;
void poe_gum_identity(PoeGumMatrix *out);
void poe_gum_multiply(PoeGumMatrix *out,const PoeGumMatrix *a,const PoeGumMatrix *b);
void poe_gum_translate(PoeGumMatrix *io,float x,float y,float z);
void poe_gum_scale(PoeGumMatrix *io,float x,float y,float z);
int poe_gum_rotate(PoeGumMatrix *io,float radians,float x,float y,float z);
int poe_gum_perspective(PoeGumMatrix *out,float fovy_radians,float aspect,float near_z,float far_z);
void poe_gum_transform_point(const PoeGumMatrix *m,const float in[3],float out[4]);
#endif
