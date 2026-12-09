#include "BASE/@BASE.H"

#define ONE_OVER_RAND_MAX (1.0f / (float)RAND_MAX)

void Rand_Init(void){
#ifdef DEBUG
	srand(1234);
#else
	srand(System_GetTicks());
#endif
}

uint16_t Rand_Range(uint16_t _max){

    if(_max == 0){
        return 0;
    }

    return (uint16_t)((uint32_t)rand() * _max / ((uint32_t)RAND_MAX + 1UL));
}

/**
 * Generates a random number between 0 and 1
 * @return An uniform number in [0,1].
 */
float Rand_One(void){
	return ((float)rand())*ONE_OVER_RAND_MAX;
}