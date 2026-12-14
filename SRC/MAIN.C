#include "INVADER.H"

#define DEG2RAD(x) ((x) * M_PI / 180.0)

#define MAX_SPRITES                 100
#define VELOCITY		            5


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

#define MAX_SFRAMES                 5

#define TILEMAP_WIDTH               7
#define TILEMAP_HEIGHT              7

typedef struct{
    Rect    *sframe[MAX_SFRAMES];
    uint8_t max_sframes;
}SpriteClip;


typedef struct{
    Point position;
    Point delta;
    SpriteClip *sprite_clip;
    uint8_t current_sframe;
}Sprite;


typedef struct {
    uint32_t clear_queue_ticks;// clear + submit tiles/sprites
    uint32_t render_ticks;// four-pass modex renderings
    uint32_t present_ticks;// page flit and retrace wait
    uint32_t frame_ticks;
    uint32_t frames;
} GraphicsProfile;        


static Rect sframes[SFRAMES_8X8_MAX+SFRAMES_16X16_MAX+SFRAMES_32X32_MAX+SFRAMES_64X64_MAX] = {0};



int main(int _argc, char * _argv[] ){
    bool with_sprites = true;
    bool with_transparency = true;
    Buffer *palette = NULL;
    Surface *surface_tileset = NULL;
    Surface *surface_sprites = NULL;
    GraphicsProfile profile = {0};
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

    for(i = 0; i < _argc; i++){
        if(STRCMP(_argv[i],==,"--no-sprites")){
            with_sprites = false;
        }else if(STRCMP(_argv[i],==,"--no-transparency")){
            with_transparency = false;
        }
    }
   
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

        tick_t fps_start;
        tick_t fps_now;


        uint32_t fps_frames = 0;
        uint32_t fps_value = 0;

        SpriteClip sprite_clips []= {
            // enemy bullets
            {{&sframes[0],&sframes[1],NULL,NULL,NULL},2}
            // shoot
            ,{{&sframes[2],NULL,NULL,NULL,NULL},1}
            ,{{&sframes[3],NULL,NULL,NULL,NULL},1}
            ,{{&sframes[4],NULL,NULL,NULL,NULL},1}
            // boss hit point
            ,{{&sframes[5],NULL,NULL,NULL,NULL},1}
            // shoot
            ,{{&sframes[SFRAMES_8X8_MAX+0],NULL,NULL,NULL,NULL},1}
            ,{{&sframes[SFRAMES_8X8_MAX+1],&sframes[SFRAMES_8X8_MAX+2],NULL,NULL,NULL},2}
            ,{{&sframes[SFRAMES_8X8_MAX+3],NULL,NULL,NULL,NULL},1}
            // impact
            ,{{&sframes[SFRAMES_8X8_MAX+4],&sframes[SFRAMES_8X8_MAX+5],&sframes[SFRAMES_8X8_MAX+6],NULL,NULL},3}
            // explosion
            ,{{&sframes[SFRAMES_8X8_MAX+7],&sframes[SFRAMES_8X8_MAX+8],&sframes[SFRAMES_8X8_MAX+9],&sframes[SFRAMES_8X8_MAX+10],NULL},4}
            // hero
            ,{{&sframes[SFRAMES_8X8_MAX+11],&sframes[SFRAMES_8X8_MAX+12],&sframes[SFRAMES_8X8_MAX+13],NULL,NULL},3}
            // turbo
            ,{{&sframes[SFRAMES_8X8_MAX+14],&sframes[SFRAMES_8X8_MAX+15],NULL,NULL,NULL},2}
            // capsule
            ,{{&sframes[SFRAMES_8X8_MAX+16],NULL,NULL,NULL,NULL},1}
            // capsule destroy
            ,{{&sframes[SFRAMES_8X8_MAX+17],NULL,NULL,NULL,NULL},1}
            // metheorit
            ,{{&sframes[SFRAMES_8X8_MAX+18],NULL,NULL,NULL,NULL},1}
            // metheorit destroy
            ,{{&sframes[SFRAMES_8X8_MAX+19],NULL,NULL,NULL,NULL},1}
            // powerup item
            ,{{&sframes[SFRAMES_8X8_MAX+20],NULL,NULL,NULL,NULL},1}
            // speed item
            ,{{&sframes[SFRAMES_8X8_MAX+21],NULL,NULL,NULL,NULL},1}
            // bomb item
            ,{{&sframes[SFRAMES_8X8_MAX+22],NULL,NULL,NULL,NULL},1}
            // enemy 1
            ,{{&sframes[SFRAMES_8X8_MAX+23],&sframes[SFRAMES_8X8_MAX+24],&sframes[SFRAMES_8X8_MAX+25],NULL,NULL},3}
            // enemy 2
            ,{{&sframes[SFRAMES_8X8_MAX+26],&sframes[SFRAMES_8X8_MAX+27],&sframes[SFRAMES_8X8_MAX+28],NULL,NULL},3}
            // enemy 3
            ,{{&sframes[SFRAMES_8X8_MAX+29],&sframes[SFRAMES_8X8_MAX+30],&sframes[SFRAMES_8X8_MAX+31],NULL,NULL},3}
            // enemy 4
            ,{{&sframes[SFRAMES_8X8_MAX+32],&sframes[SFRAMES_8X8_MAX+33],&sframes[SFRAMES_8X8_MAX+34],NULL,NULL},3}
            // enemy 5
            ,{{&sframes[SFRAMES_8X8_MAX+35],&sframes[SFRAMES_8X8_MAX+36],&sframes[SFRAMES_8X8_MAX+37],&sframes[SFRAMES_8X8_MAX+38],&sframes[SFRAMES_8X8_MAX+39]},5}
            // enemy 6
            ,{{&sframes[SFRAMES_8X8_MAX+40],&sframes[SFRAMES_8X8_MAX+41],NULL,NULL,NULL},2}
            // enemy 7
            ,{{&sframes[SFRAMES_8X8_MAX+42],&sframes[SFRAMES_8X8_MAX+43],&sframes[SFRAMES_8X8_MAX+44],&sframes[SFRAMES_8X8_MAX+45],NULL},4}
            // enemy 8
            ,{{&sframes[SFRAMES_8X8_MAX+46],NULL,NULL,NULL,NULL},1}
            // enemy 9
            ,{{&sframes[SFRAMES_8X8_MAX+47],NULL,NULL,NULL,NULL},1}
            // enemy 10
            ,{{&sframes[SFRAMES_8X8_MAX+48],NULL,NULL,NULL,NULL},1}
            // enemy 11
            ,{{&sframes[SFRAMES_8X8_MAX+49],NULL,NULL,NULL,NULL},1}
            // enemy 12
            ,{{&sframes[SFRAMES_8X8_MAX+50],&sframes[SFRAMES_8X8_MAX+51],&sframes[SFRAMES_8X8_MAX+52],&sframes[SFRAMES_8X8_MAX+53],NULL},4}
            // enemy 13
            ,{{&sframes[SFRAMES_8X8_MAX+54],NULL,NULL,NULL,NULL},1}
            // enemy 14
            ,{{&sframes[SFRAMES_8X8_MAX+55],&sframes[SFRAMES_8X8_MAX+56],&sframes[SFRAMES_8X8_MAX+57],&sframes[SFRAMES_8X8_MAX+58],NULL},4}

            // big explosion
            ,{{&sframes[SFRAMES_8X8_MAX+SFRAMES_16X16_MAX],NULL,NULL,NULL},1}
        };

        int max_sprite_clips = sizeof(sprite_clips)/sizeof(sprite_clips[0]);

        Sprite sprites[MAX_SPRITES] = {0};

        for(i=0; i < MAX_SPRITES;i++){
            Sprite *sprite = sprites + i;

            sprite->position.x = Rand_One()*SCREEN_WIDTH;
            sprite->position.y = Rand_One()*SCREEN_HEIGHT;
            sprite->delta.x = cos(DEG2RAD(Rand_One()*360.0f))*VELOCITY;
            sprite->delta.y = sin(DEG2RAD(Rand_One()*360.0f))*VELOCITY;
            sprite->sprite_clip = &sprite_clips[Rand_Range(max_sprite_clips)];
            //sprite->time_next_frame = 0;
            //sprite->sprite_key_frame_id = i%SPRITE_TYPE_MAX;
            //sprite->idx_frame = 0;
        }

               

        fps_start = System_GetTicks();        

        do{
            tick_t t0, t1, t2, t3;

            int x,y;
            Rect src_rect;

            t0 = System_GetTicks();

            Graphics_Begin();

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

            if(with_sprites == true){
                for(i=0; i < MAX_SPRITES; i++){
                    SpriteClip *sprite_clip = sprites[i].sprite_clip;
                    Rect *    frame = sprite_clip->sframe[sprites[i].current_sframe];
                                                    
                    if(frame != NULL){
                        Point position = sprites[i].position;
                        position.x -= (frame->width>>1);
                        position.y -= (frame->height>>1);
                        if(with_transparency == true){
                            Graphics_PutSprite(
                                position,
                                *frame,
                                surface_sprites,
                                SPRITE_COLOR_KEY
                            );
                        }else{
                            Graphics_PutBlock(
                                position,
                                *frame,
                                surface_sprites
                            );
                        }
                    }
                }
            }

            

            /*FntMono_DrawText(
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

            );  */

            t1 = System_GetTicks();

            Graphics_Update();

            t2 = System_GetTicks();

            Graphics_End();

            t3 = System_GetTicks();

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

            /* Accumulate measurements */
            profile.clear_queue_ticks += (uint32_t)(t1 - t0);
            profile.render_ticks      += (uint32_t)(t2 - t1);
            profile.present_ticks     += (uint32_t)(t3 - t2);
            profile.frame_ticks       += (uint32_t)(t3 - t0);
            profile.frames++;
            
         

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

    if(profile.frames > 0){

        uint32_t avg_clear;
        uint32_t avg_render;
        uint32_t avg_present;
        uint32_t avg_frame;

        avg_clear = profile.clear_queue_ticks / profile.frames;
        avg_render = profile.render_ticks / profile.frames;
        avg_present = profile.present_ticks / profile.frames;
        avg_frame = profile.frame_ticks / profile.frames;

        printf("\nINVADER - MODE X PROFILE\n");
        printf("------------------------\n");
        printf("Frames: %lu\n", profile.frames);
        printf("Clear + Queue: %lu ms\n", System_TicksToMS(avg_clear));
        printf("Render:        %lu ms\n", System_TicksToMS(avg_render));
        printf("Present:       %lu ms\n", System_TicksToMS(avg_present));
        printf("Frame:         %lu ms\n", System_TicksToMS(avg_frame));
        printf("Estimated FPS: %lu\n",avg_frame ? PIT_FREQUENCY / avg_frame : 0UL);
    }    
    return 0;
}