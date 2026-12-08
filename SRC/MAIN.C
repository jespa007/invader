#include "INVADER.H"

#define SPRITE_IMAGE_WIDTH         320
#define SPRITE_IMAGE_HEIGHT        200

#define TILESET_IMAGE_WIDTH         320
#define TILESET_IMAGE_HEIGHT        200


#define SFRAMES_8X8_MAX             17
#define SFRAMES_8X8_START_X         0
#define SFRAMES_8X8_START_Y         0

#define SFRAMES_16X16_MAX           67
#define SFRAMES_16X16_MAP_WIDTH     (SPRITE_IMAGE_WIDTH/16)
#define SFRAMES_16X16_MAP_HEIGHT    4  // 4 rows
#define SFRAMES_16X16_START_X       0
#define SFRAMES_16X16_START_Y       8

#define SFRAMES_32X32_MAX           5
#define SFRAMES_32X32_START_X       0
#define SFRAMES_32X32_START_Y       (8+16*SFRAMES_16X16_MAP_HEIGHT)

#define SFRAMES_64X64_MAX           1
#define SFRAMES_64X64_START_X       0
#define SFRAMES_64X64_START_Y       (8+16*SFRAMES_16X16_MAP_HEIGHT+32*1)

#define TILES_MAX                   47
#define TILE_WIDTH                  32
#define TILE_HEIGHT                 32
#define TILESET_WIDTH               (TILESET_IMAGE_WIDTH/TILE_WIDTH)

#define MAX_SFRAMES                 4

#define TILEMAP_WIDTH               7
#define TILEMAP_HEIGHT              7

typedef struct{
    Point position;
    Point delta;
    Rect *sframe[MAX_SFRAMES];
    uint8_t current_sframe;
}Sprite;

static Rect sframes[SFRAMES_8X8_MAX+SFRAMES_16X16_MAX+SFRAMES_32X32_MAX+SFRAMES_64X64_MAX] = {0};

int main(void){
    Buffer *palette = NULL;
    Surface *surface_tileset = NULL;
    Surface *surface_sprites = NULL;

    Rect tiles[TILES_MAX] = {0};
    Rect *rect_it = NULL;

    uint8_t tilemap [TILEMAP_WIDTH*TILEMAP_HEIGHT] = {
        37,40,38,40,37,37,37,        
        37,39,37,38,37,37,37,
        37,38,39,40,37,37,37,
        37,37,37,38,37,40,37,
        39,38,37,40,39,38,40,
        0,1,2,3,4,5,6,        // Planeta Terra...
        7,8,9,10,11,12,13
    };      
    
    Point dst_block = {10, 10};
    int i = 0;
   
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

    // 16x16 (4rows)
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
        int x = i%TILESET_WIDTH;
        int y = i/TILESET_WIDTH;
        rect_it->x = x*32;
        rect_it->y = y*32;
        rect_it->width = 32;
        rect_it->height = 32;
        rect_it++;

    }


    palette = File_Read("GFX\\PALETA1.PAL");
    surface_tileset = Surface_NewFromRaw("GFX\\BLOCS1.RAW", TILESET_IMAGE_WIDTH, TILESET_IMAGE_HEIGHT);
    surface_sprites = Surface_NewFromRaw("GFX\\SPRITES1.RAW", SPRITE_IMAGE_WIDTH, SPRITE_IMAGE_HEIGHT);


    System_Init();
    Graphics_Init(SCREEN_WIDTH, SCREEN_HEIGHT);
    Keyboard_Init();

    Graphics_SetPalette(palette->ptr,0,255);

    if(Graphics_GetWidth() != SCREEN_WIDTH ||
       surface_tileset == NULL || surface_sprites == NULL){
        LOG_ERROR("Cannot initialize graphics or load sprite sheets");
    }else{

        Sprite sprites []= {
            // bullet
            {{0,100},{0,0},{&sframes[0],NULL,NULL,NULL},0}
            // ship
            ,{{30,100+30},{0,0},{&sframes[SFRAMES_8X8_MAX+12],NULL,NULL,NULL},0}
            // big explosion
            ,{{50,100+50},{0,0},{&sframes[SFRAMES_8X8_MAX+SFRAMES_16X16_MAX],NULL,NULL,NULL},0}
        };

        int max_sprites = sizeof(sprites)/sizeof(Sprite);

        tick_t fps_start;
        tick_t fps_now;

        uint32_t fps_frames = 0;
        uint32_t fps_value = 0;
        tick_t clear_and_queue_ticks = 0;
        tick_t render_ticks = 0;
        tick_t present_ticks = 0;
        tick_t font_ticks = 0;        

        fps_start = System_GetTicks();        


        do{
            tick_t t0, t1, t2, t3, t4;

            int x,y;
            tick_t start;
            tick_t end;
            Rect src_rect;

            t0 = System_GetTicks();

            Graphics_Begin();

            start = System_GetTicks();

            //  draw tilemap

            dst_block.y= 0;
            src_rect.width=32;
            src_rect.height=32;
            dst_block.y=0;
            for(y = 0; y < TILEMAP_HEIGHT; ++y){
                dst_block.x = 0;
                for(x = 0; x < TILEMAP_WIDTH; ++x){
                    uint8_t tile_id = tilemap[y * TILEMAP_WIDTH + x];
                    Graphics_PutBlock(
                        dst_block,
                        tiles[tile_id],
                        surface_tileset
                    );
                    dst_block.x += TILE_WIDTH;
                }
                dst_block.y += TILE_HEIGHT;
            }

            for(i=0; i < max_sprites; i++){
                Rect *frame = sprites[i].sframe[sprites[i].current_sframe];
                
                if(frame != NULL){
                    Graphics_PutSprite(
                        sprites[i].position,
                        *frame,
                        surface_sprites,
                        SPRITE_COLOR_KEY
                    );
                }
            }

            t1 = System_GetTicks();


            FntMono_DrawText(
                0
                ,0
                ,0
                ,0
                ,"FPS: %lu\n"
                 "CQT: %lu\n"
                 "RT : %lu\n"
                 "PRT:%lu\n"
                 "FNT:%lu\n"
                ,fps_value
                ,System_TicksToMS(clear_and_queue_ticks)
                ,System_TicksToMS(render_ticks)
                ,System_TicksToMS(present_ticks)
                ,System_TicksToMS(font_ticks)

            );  

            t2 = System_GetTicks();

            Graphics_Update();

            t3 = System_GetTicks();


            Graphics_End();

            t4 = System_GetTicks();

            /* One complete frame */
            fps_frames++;

            fps_now = System_GetTicks();

            if((uint32_t)(fps_now - fps_start) >= PIT_FREQUENCY){

                uint32_t elapsed;
         

                elapsed = fps_now - fps_start;
                fps_value = (fps_frames * PIT_FREQUENCY) / elapsed;
                fps_frames = 0;
                fps_start = fps_now;
       
            }

            clear_and_queue_ticks = t1 - t0;
            render_ticks = t2 - t1;
            present_ticks = t3 - t2;
            font_ticks = t4 - t3;
         

            Input_Update();
            /*if(Keyboard_IsKeyPressed(KEY_RIGHT)){
                if(i < 4){ ++i; src_rect.x = 32 * i; }
            }else if(Keyboard_IsKeyPressed(KEY_LEFT)){
                if(i > 0){ --i; src_rect.x = 32 * i; }
            }*/
        }while(!Keyboard_IsKeyPressed(KEY_ESC));
    }

    Buffer_Delete(palette);
    Surface_Delete(surface_tileset);
    Surface_Delete(surface_sprites);
    Keyboard_DeInit();
    Graphics_DeInit();
    System_DeInit();
    Memory_DumpLeaks();
    return 0;
}