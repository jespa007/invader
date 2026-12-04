#include "INVADER.H"

#define SPRITE_SHEET_WIDTH         320
#define SPRITE_SHEET_HEIGHT        200

#define SFRAMES_8X8_MAX             17
#define SFRAMES_8X8_START_X         0
#define SFRAMES_8X8_START_Y         0

#define SFRAMES_16X16_MAX           67
#define SFRAMES_16X16_MAP_WIDTH     SPRITE_SHEET_WIDTH/16
#define SFRAMES_16X16_MAP_HEIGHT    SPRITE_SHEET_WIDTH/16
#define SFRAMES_16X16_START_X       0
#define SFRAMES_16X16_START_Y       8

#define SFRAMES_32X32_MAX           5
#define SFRAMES_32X32_START_X       0
#define SFRAMES_32X32_START_Y       8+16*3

#define SFRAMES_64X64_MAX           1
#define SFRAMES_64X64_START_X       0
#define SFRAMES_64X64_START_Y       8+16*3+32*1

#define TILES_MAX                   47
#define TILE_WIDTH                  32
#define TILE_HEIGHT                 32
#define TILEMAP_WIDTH               (SPRITE_SHEET_WIDTH/TILE_WIDTH)
#define TILEMAP_HEIGHT              (SPRITE_SHEET_WIDTH/TILE_HEIGHT)

#define MAX_SFRAMES                 4

typedef struct{
    Point position;
    Point delta;
    Rect *sframe[MAX_SFRAMES];
    uint8_t current_sframe;
}Sprite;


int main(void){
    Buffer *palette = NULL;
    Surface *surface_blocks = NULL;
    Surface *surface_sprites = NULL;
    Rect sframes[SFRAMES_8X8_MAX+SFRAMES_16X16_MAX+SFRAMES_32X32_MAX+SFRAMES_64X64_MAX] = {0};
    Rect tiles[TILES_MAX] = {0};
    Rect *rect_it = NULL;
    Sprite sprite = {0};
    
    Point dst_block = {10, 10};
    int i = 0;
   

    Graphics_Init(SCREEN_WIDTH, SCREEN_HEIGHT);
    Keyboard_Init();

    palette = File_Read("GFX\\PALETA1.PAL");
    surface_blocks = Surface_NewFromRaw("GFX\\BLOCS1.RAW", SPRITE_SHEET_WIDTH, SPRITE_SHEET_HEIGHT);
    surface_sprites = Surface_NewFromRaw("GFX\\SPRITES1.RAW", SPRITE_SHEET_WIDTH, SPRITE_SHEET_HEIGHT);

    // load sprites 
    rect_it = sframes;
    
    // 8x8  (1row)
    for(i=0; i < SFRAMES_8X8_MAX; i++){
        rect_it->x = i * 8;
        rect_it->y = 0;
        rect_it->width = 8;
        rect_it->height = 8;        
        rect_it++;
    }

    // 16x16 (3rows)
    for(i=0; i < SFRAMES_16X16_MAX; i++){
        int x = i%SFRAMES_16X16_MAP_WIDTH;
        int y = i/SFRAMES_16X16_MAP_WIDTH;
        rect_it->x = 0+x*16;
        rect_it->y = SFRAMES_16X16_START_Y+y*16;
        rect_it->width = 16;
        rect_it->height = 16;
        rect_it++;
    }

    // 32x32 (1row)
    for(i=0; i < SFRAMES_32X32_MAX; i++){
        rect_it->x = i*32;
        rect_it->y = SFRAMES_32X32_START_Y;
        rect_it->width = 32;
        rect_it->height = 32;
        rect_it++;        
     
    }

    // 64x64 (1row)
    for(i=0; i < SFRAMES_64X64_MAX; i++){
        rect_it->x = i*64;
        rect_it->y = SFRAMES_64X64_START_Y;
        rect_it->width = 64;
        rect_it->height = 64;
        rect_it++;              
    }
    
    // load tiles (5rows)
    rect_it = tiles;
    for(i=0; i < TILES_MAX; i++){
        int x = i%TILEMAP_WIDTH;
        int y = i/TILEMAP_WIDTH;
        rect_it->x = x*32;
        rect_it->y = y*32;
        rect_it->width = 32;
        rect_it->height = 32;
        rect_it++;

    }

    // configure ship
    sprite.sframe[0] = &sframes[SFRAMES_8X8_MAX+9];
    sprite.position.x = SCREEN_WIDTH >> 1;
    sprite.position.y = SCREEN_HEIGHT >> 1;


    Graphics_SetPalette(palette->ptr,0,255);

    if(Graphics_GetWidth() != SCREEN_WIDTH ||
       surface_blocks == NULL || surface_sprites == NULL){
        LOG_ERROR("Cannot initialize graphics or load sprite sheets");
    }else{
        do{
            Graphics_Begin();
            //Graphics_PutBlock(dst_block, src_rect, surface_blocks);
            Graphics_PutSprite(
                sprite.position
                , *sprite.sframe[0]
                , surface_sprites
                , SPRITE_COLOR_KEY
            );
            Graphics_Update();
            Graphics_End();

            Input_Update();
            /*if(Keyboard_IsKeyPressed(KEY_RIGHT)){
                if(i < 4){ ++i; src_rect.x = 32 * i; }
            }else if(Keyboard_IsKeyPressed(KEY_LEFT)){
                if(i > 0){ --i; src_rect.x = 32 * i; }
            }*/
        }while(!Keyboard_IsKeyPressed(KEY_ESC));
    }

    Buffer_Delete(palette);
    Surface_Delete(surface_blocks);
    Surface_Delete(surface_sprites);
    Keyboard_DeInit();
    Graphics_DeInit();
    Memory_DumpLeaks();
    return 0;
}