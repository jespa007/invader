#include "INPUT\KEYBOARD.C"
#include "INPUT\MOUSE.C"

void Keyboard_Update(void);

bool Input_Init(void){
    return true;
}

void Input_Update(){
    Keyboard_Update();
}

void Input_DeInit(void){
    
}
