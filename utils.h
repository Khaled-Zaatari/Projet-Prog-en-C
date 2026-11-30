/*
 * étudiants : El Zaatari Khaled, Ben Said Zaineb
 */

#ifndef UTILS_H
#define UTILS_H

//TODO d'autres include éventuellement
#include <stddef.h>


/******************************************
 * nombres aléatoires
 ******************************************/
// float aléatoire entre min et max (max non inclus : [min,max[), arrondi à <precision> chiffre(s) après la virgule
float ut_getAleaFloat(float min, float max, int precision);

// tableau de float aléatoires utilisant la fonction ci-dessus
float * ut_generateTab(int size, float min, float max, int precision);

//TODO d'autres fonctions utilitaires éventuellement

void ut_write(int fd, const void *buf, size_t size); //ecrit exactement size octets
void ut_read(int fd, void *buf, size_t size); // lit exactement size octets

#endif
