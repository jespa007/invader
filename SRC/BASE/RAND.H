#ifndef __RAND_H__
#define __RAND_H__

void Rand_Init(void);


/**
 * Generates a random number between 0 and range
 * @return An uniform number in [0,range].
 */
uint16_t Rand_Range(uint16_t _max);

/**
 * Generates a random number between 0 and 1
 * @return An uniform number in [0,1].
 */
float Rand_One(void);


#endif