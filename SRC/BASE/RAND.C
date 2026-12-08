#include "BASE/@BASE.H"

#define ONE_OVER_RAND_MAX (1.0f/(float)RAND_MAX);

void Rand_Init(void){
	srand(System_GetTicks());
}

/**
 * Generates a random number between 0 and 1
 * @return An uniform number in [0,1].
 */
float Rand_One(void){
	return ((float)rand())*ONE_OVER_RAND_MAX;
}