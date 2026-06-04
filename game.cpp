#include <SDL2/SDL.h>
#include <algorithm>
#include <SDL2/SDL_ttf.h>
#include <cmath>
#include <cstdlib>
#include <cstring>
#include <ctime>
#include <string>
#include <vector>

// ─── Constants ────────────────────────────────────────────────────────────────
static const int W  = 800;
static const int H  = 600;
static const int FPS = 60;

// ─── Colours ──────────────────────────────────────────────────────────────────
struct Color { Uint8 r,g,b,a; };
static const Color C_BG       = {  5,  1, 15,255};
static const Color C_PURPLE   = {176, 68,255,255};
static const Color C_CYAN     = {  0,212,255,255};
static const Color C_PINK     = {255, 45,155,255};
static const Color C_YELLOW   = {255,230,  0,255};
static const Color C_GREEN    = {  0,255,128,255};
static const Color C_RED      = {255, 60, 60,255};
static const Color C_WHITE    = {255,255,255,255};
static const Color C_GRAY     = {120,100,150,255};
static const Color C_DARKPURP = { 30, 10, 60,255};

// ─── Math helpers ─────────────────────────────────────────────────────────────
static inline float lerp(float a,float b,float t){return a+(b-a)*t;}
static inline float clampf(float v,float lo,float hi){return v<lo?lo:v>hi?hi:v;}

// ─── SDL helpers ──────────────────────────────────────────────────────────────
static void setColor(SDL_Renderer*r,Color c){
    SDL_SetRenderDrawColor(r,c.r,c.g,c.b,c.a);
}
static void fillRect(SDL_Renderer*r,int x,int y,int w,int h,Color c){
    setColor(r,c); SDL_Rect rc={x,y,w,h}; SDL_RenderFillRect(r,&rc);
}
static void drawRect(SDL_Renderer*r,int x,int y,int w,int h,Color c){
    setColor(r,c); SDL_Rect rc={x,y,w,h}; SDL_RenderDrawRect(r,&rc);
}
static void drawLine(SDL_Renderer*r,int x1,int y1,int x2,int y2,Color c){
    setColor(r,c); SDL_RenderDrawLine(r,x1,y1,x2,y2);
}
// Thick line via multiple parallel lines
static void drawThickLine(SDL_Renderer*r,int x1,int y1,int x2,int y2,int thickness,Color c){
    for(int i=-thickness/2;i<=thickness/2;i++)
        drawLine(r,x1,y1+i,x2,y2+i,c);
}
// Filled circle (pixel-by-pixel)
static void fillCircle(SDL_Renderer*r,int cx,int cy,int radius,Color c){
    setColor(r,c);
    for(int dy=-radius;dy<=radius;dy++){
        int dx=(int)sqrtf((float)(radius*radius-dy*dy));
        SDL_RenderDrawLine(r,cx-dx,cy+dy,cx+dx,cy+dy);
    }
}
// Ring
static void drawCircle(SDL_Renderer*r,int cx,int cy,int radius,Color c){
    setColor(r,c);
    for(int i=0;i<360;i++){
        float a=i*3.14159f/180.f;
        SDL_RenderDrawPoint(r,(int)(cx+radius*cosf(a)),(int)(cy+radius*sinf(a)));
    }
}
// Glow = several transparent rings
static void drawGlow(SDL_Renderer*r,int cx,int cy,int radius,Color c,int layers=4){
    SDL_SetRenderDrawBlendMode(r,SDL_BLENDMODE_BLEND);
    for(int i=layers;i>=1;i--){
        Color gc=c; gc.a=(Uint8)(40/i);
        for(int t=0;t<360;t++){
            float a=t*3.14159f/180.f;
            int R=radius+i*2;
            setColor(r,gc);
            SDL_RenderDrawPoint(r,(int)(cx+R*cosf(a)),(int)(cy+R*sinf(a)));
        }
    }
    SDL_SetRenderDrawBlendMode(r,SDL_BLENDMODE_NONE);
}

// ─── Draw text helper ─────────────────────────────────────────────────────────
static void drawText(SDL_Renderer*rend,TTF_Font*font,const std::string&txt,int x,int y,Color c,bool centered=false){
    SDL_Color sc={c.r,c.g,c.b,c.a};
    SDL_Surface*s=TTF_RenderText_Blended(font,txt.c_str(),sc);
    if(!s) return;
    SDL_Texture*t=SDL_CreateTextureFromSurface(rend,s);
    int tw=s->w,th=s->h;
    SDL_FreeSurface(s);
    if(!t) return;
    SDL_Rect dr={centered?x-tw/2:x,y,tw,th};
    SDL_RenderCopy(rend,t,nullptr,&dr);
    SDL_DestroyTexture(t);
}

// ─── Pixel art sprites ────────────────────────────────────────────────────────
// Draw alien (3 types) using pixel blocks
static void drawAlien(SDL_Renderer*r,int x,int y,int type,float blink){
    int B=4; // block size
    // type 0: classic UFO crab
    // type 1: squid
    // type 2: crab boss
    static const char* sprites[3][8]={
        // type 0 – crab (10x8 pixels)
        {"0010100010",
         "0111111110",
         "1111111111",
         "1011101101",
         "1111111111",
         "0010001000",
         "0101010101",
         "1010101010"},
        // type 1 – squid
        {"0001111000",
         "0111111110",
         "1111111111",
         "1101001011",
         "1111111111",
         "0011011100",
         "0110000110",
         "1100000011"},
        // type 2 – boss
        {"0001111000",
         "0111111110",
         "1111111111",
         "1111001111",
         "0111111110",
         "0011011100",
         "0101001010",
         "1010110101"},
    };
    Color clrs[3]={{0,212,255,255},{176,68,255,255},{255,45,155,255}};
    Color col=clrs[type];
    if(blink>0.5f){ col.r=(Uint8)(col.r*0.5f);col.g=(Uint8)(col.g*0.5f);col.b=(Uint8)(col.b*0.5f);}
    for(int row=0;row<8;row++){
        const char*line=sprites[type][row];
        for(int col2=0;col2<10;col2++){
            if(line[col2]=='1'){
                fillRect(r,x+col2*B,y+row*B,B,B,col);
            }
        }
    }
    // eyes glow
    fillRect(r,x+2*B,y+2*B,B,B,C_WHITE);
    fillRect(r,x+7*B,y+2*B,B,B,C_WHITE);
}

// Draw player ship (pixel art)
static void drawPlayer(SDL_Renderer*r,int x,int y,bool shielded){
    // Ship body pixel art 13 wide x 10 tall, each pixel = 4px
    static const char* ship[10]={
        "0000001000000",
        "0000011100000",
        "0000111110000",
        "0001111111000",
        "0011111111100",
        "0111111111110",
        "1111111111111",
        "1110001000111",
        "1100000000011",
        "1000000000001",
    };
    int B=4;
    Color body=C_CYAN;
    for(int row=0;row<10;row++){
        const char*line=ship[row];
        for(int col=0;col<13;col++){
            if(line[col]=='1'){
                Color c2=body;
                if(row>6){c2.r/=2;c2.g/=2;c2.b/=2;}
                fillRect(r,x+col*B,y+row*B,B,B,c2);
            }
        }
    }
    // Cannon barrel
    fillRect(r,x+6*B,y-2*B,B,2*B,C_CYAN);
    // Engine glow at bottom
    int ex=x+5*B, ey=y+10*B;
    fillCircle(r,ex+2,ey,5,{255,180,0,200});
    // Shield ring
    if(shielded){
        SDL_SetRenderDrawBlendMode(r,SDL_BLENDMODE_BLEND);
        for(int i=0;i<3;i++){
            Color sc={0,212,255,(Uint8)(80-i*20)};
            drawCircle(r,x+6*B,y+4*B,32+i*3,sc);
        }
        SDL_SetRenderDrawBlendMode(r,SDL_BLENDMODE_NONE);
    }
}

// Draw explosion particles
struct Particle {
    float x,y,vx,vy,life,maxLife;
    Color color;
    int size;
};

// Draw bunker block
static void drawBunker(SDL_Renderer*r,int x,int y,int hp,int maxHp){
    int B=6;
    float ratio=(float)hp/maxHp;
    Color c={(Uint8)(50+ratio*180),(Uint8)(200*ratio),(Uint8)(50),255};
    // 8x4 block bunker
    static const char* bunkPx[4]={
        "11111111",
        "11111111",
        "11100111",
        "11000011",
    };
    for(int row=0;row<4;row++){
        for(int col=0;col<8;col++){
            if(bunkPx[row][col]=='1'){
                fillRect(r,x+col*B,y+row*B,B,B,c);
                // crack lines if damaged
                if(ratio<0.5f && (row+col)%3==0)
                    fillRect(r,x+col*B,y+row*B,2,2,C_BG);
            }
        }
    }
}

// ─── Game objects ─────────────────────────────────────────────────────────────
struct Bullet {
    float x,y,vy;
    bool active,isEnemy;
};

struct Alien {
    float x,y;
    bool alive;
    int type;       // 0,1,2
    float hitTimer; // blink on hit
};

struct Bunker {
    int x,y,hp;
    static const int MAX_HP=8;
};

struct Star {
    float x,y,speed,brightness;
    int size;
};

struct PowerUp {
    float x,y,vy;
    bool active;
    int kind; // 0=shield,1=rapidfire,2=trishot
};

// ─── Game states ──────────────────────────────────────────────────────────────
enum GameState { ST_TITLE, ST_PLAYING, ST_GAMEOVER, ST_WIN };

// ─── Main game class ──────────────────────────────────────────────────────────
struct Game {
    SDL_Window*   win   = nullptr;
    SDL_Renderer* rend  = nullptr;
    TTF_Font*     font  = nullptr;
    TTF_Font*     fontSm= nullptr;
    TTF_Font*     fontLg= nullptr;
    bool running = true;
    GameState state = ST_TITLE;

    // player
    float px=W/2-26, py=H-70;
    float pspeed=4.f;
    int   lives=3, score=0, hiScore=0;
    float shieldTimer=0, rapidTimer=0, triTimer=0;
    float invTimer=0; // invincibility after hit

    // aliens
    std::vector<Alien> aliens;
    float alienDir=1.f, alienSpeed=30.f, alienTimer=0;
    float alienDropY=0;
    int   alienShootTimer=0;
    int   waveNum=1;

    // bullets
    std::vector<Bullet> bullets;
    float shootCooldown=0;

    // bunkers
    std::vector<Bunker> bunkers;

    // powerups
    std::vector<PowerUp> powerups;
    float powerupTimer=200;

    // particles
    std::vector<Particle> particles;

    // stars
    std::vector<Star> stars;

    // UFO (bonus)
    float ufoX=-100, ufoTimer=600;
    bool  ufoActive=false;

    // screen flash
    float flashTimer=0;
    Color flashColor=C_WHITE;

    // grid scroll effect bg
    float gridOffset=0;

    // title anim
    float titlePulse=0;

    // timing
    Uint32 lastTick=0;

    void init(){
        srand((unsigned)time(nullptr));
        // Stars
        for(int i=0;i<120;i++){
            Star s;
            s.x=(float)(rand()%W);
            s.y=(float)(rand()%H);
            s.speed=0.2f+rand()%30*0.05f;
            s.brightness=0.3f+rand()%7*0.1f;
            s.size=1+(rand()%3==0?1:0);
            stars.push_back(s);
        }
        spawnWave();
        spawnBunkers();
    }

    void spawnBunkers(){
        bunkers.clear();
        int bx[4]={80,230,380,530+100};
        // space them evenly
        for(int i=0;i<4;i++){
            Bunker b;
            b.x=100+i*160;
            b.y=H-130;
            b.hp=Bunker::MAX_HP;
            bunkers.push_back(b);
        }
    }

    void spawnWave(){
        aliens.clear();
        int rows=3+waveNum/2; if(rows>6)rows=6;
        int cols=10;
        alienSpeed=20.f+waveNum*5.f;
        for(int r=0;r<rows;r++){
            for(int c=0;c<cols;c++){
                Alien a;
                a.x=60.f+c*60.f;
                a.y=60.f+r*52.f;
                a.alive=true;
                a.type=(r<rows/3)?2:(r<rows*2/3)?1:0;
                a.hitTimer=0;
                aliens.push_back(a);
            }
        }
        alienDir=1.f;
        alienDropY=0;
    }

    void addParticles(float x,float y,Color c,int n=20){
        for(int i=0;i<n;i++){
            Particle p;
            p.x=x; p.y=y;
            float angle=(float)(rand()%360)*3.14159f/180.f;
            float speed=0.5f+(rand()%30)*0.15f;
            p.vx=cosf(angle)*speed;
            p.vy=sinf(angle)*speed;
            p.life=p.maxLife=0.6f+(rand()%20)*0.02f;
            p.color=c;
            p.size=2+(rand()%3);
            particles.push_back(p);
        }
    }

    void playerShoot(){
        if(shootCooldown>0) return;
        float cd=rapidTimer>0?0.12f:0.3f;
        shootCooldown=cd;
        if(triTimer>0){
            for(int i=-1;i<=1;i++){
                Bullet b;
                b.x=px+26+i*8; b.y=py-8;
                b.vy=-10.f+(i!=0?1.5f:0); b.active=true; b.isEnemy=false;
                bullets.push_back(b);
            }
        } else {
            Bullet b;
            b.x=px+26; b.y=py-8; b.vy=-12.f; b.active=true; b.isEnemy=false;
            bullets.push_back(b);
        }
    }

    void alienShoot(){
        // find lowest alive alien in each column
        for(int c=0;c<10;c++){
            int lowestRow=-1; float lowestY=-1;
            for(auto&a:aliens){
                if(!a.alive) continue;
                // rough column check
                if(fabsf(a.x-(60.f+c*60.f))<30.f){
                    if(a.y>lowestY){lowestY=a.y;lowestRow=1;}
                }
            }
            if(lowestRow>=0 && rand()%300<2+waveNum){
                Bullet b;
                b.x=lowestY; // reuse as x hack, fix:
                // find actual alien
                float bx2=0,by2=0;
                for(auto&a:aliens){
                    if(!a.alive) continue;
                    if(fabsf(a.x-(60.f+c*60.f))<30.f && a.y>=lowestY-1){
                        bx2=a.x+20; by2=a.y+32; break;
                    }
                }
                b.x=bx2; b.y=by2; b.vy=5.f+waveNum*0.3f;
                b.active=true; b.isEnemy=true;
                bullets.push_back(b);
            }
        }
    }

    void reset(){
        lives=3; score=0;
        px=W/2-26; py=H-70;
        bullets.clear(); particles.clear(); powerups.clear();
        shieldTimer=0; rapidTimer=0; triTimer=0; invTimer=0;
        waveNum=1;
        spawnWave(); spawnBunkers();
        flashTimer=0; ufoActive=false; ufoTimer=600;
        powerupTimer=200;
        state=ST_PLAYING;
    }

    void update(float dt){
        gridOffset+=20.f*dt;
        if(gridOffset>40) gridOffset-=40;
        titlePulse+=dt*2.f;
        if(flashTimer>0) flashTimer-=dt;

        // stars
        for(auto&s:stars){
            s.y+=s.speed;
            if(s.y>H) s.y=0;
        }

        if(state==ST_TITLE||state==ST_GAMEOVER||state==ST_WIN) return;

        // cooldowns
        if(shootCooldown>0) shootCooldown-=dt;
        if(shieldTimer>0)   shieldTimer-=dt;
        if(rapidTimer>0)    rapidTimer-=dt;
        if(triTimer>0)      triTimer-=dt;
        if(invTimer>0)      invTimer-=dt;
        if(powerupTimer>0)  powerupTimer-=dt;
        else {
            // spawn powerup
            int kind=rand()%3;
            PowerUp pu;
            pu.x=(float)(80+rand()%(W-160));
            pu.y=0; pu.vy=1.2f; pu.active=true; pu.kind=kind;
            powerups.push_back(pu);
            powerupTimer=15.f+rand()%20;
        }

        // UFO
        if(!ufoActive){
            ufoTimer-=dt;
            if(ufoTimer<=0){
                ufoActive=true;
                ufoX=-60;
                ufoTimer=15.f+rand()%10;
            }
        } else {
            ufoX+=1.8f;
            if(ufoX>W+60){ ufoActive=false; ufoTimer=15.f+rand()%10; }
        }

        // player input
        const Uint8* keys=SDL_GetKeyboardState(nullptr);
        if((keys[SDL_SCANCODE_LEFT]||keys[SDL_SCANCODE_A]) && px>0)
            px-=pspeed*(rapidTimer>0?1.3f:1.f);
        if((keys[SDL_SCANCODE_RIGHT]||keys[SDL_SCANCODE_D]) && px<W-52)
            px+=pspeed*(rapidTimer>0?1.3f:1.f);
        if(keys[SDL_SCANCODE_SPACE]||keys[SDL_SCANCODE_UP]||keys[SDL_SCANCODE_W])
            playerShoot();

        // bullets
        for(auto&b:bullets){
            if(!b.active) continue;
            b.y+=b.vy;
            if(b.y<-10||b.y>H+10) b.active=false;
        }

        // alien movement
        alienTimer+=dt;
        float stepTime=0.5f/(1.f+alienSpeed*0.015f);
        if(alienTimer>=stepTime){
            alienTimer=0;
            // count alive
            int alive=0; float minX=W,maxX=0;
            for(auto&a:aliens) if(a.alive){ alive++; if(a.x<minX)minX=a.x; if(a.x+40>maxX)maxX=a.x+40;}
            if(alive==0){ waveNum++; spawnWave(); spawnBunkers(); return; }
            // move
            bool drop=false;
            if(alienDir>0 && maxX+alienDir*8>W-20) drop=true;
            if(alienDir<0 && minX+alienDir*8<20)   drop=true;
            if(drop){
                alienDir*=-1;
                for(auto&a:aliens) if(a.alive) a.y+=20;
                // if aliens reach player level
                for(auto&a:aliens) if(a.alive && a.y>H-80){
                    state=ST_GAMEOVER; return;
                }
            } else {
                float dx=alienDir*(6.f+waveNum*0.5f);
                for(auto&a:aliens) if(a.alive) a.x+=dx;
            }
            alienShoot();
        }

        // hit timers
        for(auto&a:aliens) if(a.hitTimer>0) a.hitTimer-=dt;

        // bullet–alien collision
        for(auto&b:bullets){
            if(!b.active||b.isEnemy) continue;
            // UFO
            if(ufoActive && b.x>ufoX-30 && b.x<ufoX+60 && b.y<80 && b.y>40){
                b.active=false; ufoActive=false; ufoTimer=10+rand()%10;
                int pts=100*(1+rand()%3);
                score+=pts;
                addParticles(ufoX+30,60,C_YELLOW,30);
                flashTimer=0.1f; flashColor=C_YELLOW;
            }
            for(auto&a:aliens){
                if(!a.alive) continue;
                if(b.x>a.x && b.x<a.x+40 && b.y>a.y && b.y<a.y+32){
                    b.active=false; a.alive=false;
                    int pts=(a.type==2)?30:(a.type==1)?20:10;
                    pts*=waveNum;
                    score+=pts;
                    addParticles(a.x+20,a.y+16,a.type==0?C_CYAN:a.type==1?C_PURPLE:C_PINK,18);
                    if(score>hiScore) hiScore=score;
                }
            }
            // bunker
            for(auto&bk:bunkers){
                SDL_Rect br={bk.x,bk.y,48,24};
                if(b.x>bk.x && b.x<bk.x+48 && b.y>bk.y && b.y<bk.y+24){
                    b.active=false; bk.hp--;
                }
            }
        }

        // enemy bullets hit player
        if(invTimer<=0){
            for(auto&b:bullets){
                if(!b.active||!b.isEnemy) continue;
                if(b.x>px && b.x<px+52 && b.y>py && b.y<py+40){
                    if(shieldTimer>0){
                        b.active=false;
                        addParticles(b.x,b.y,C_CYAN,12);
                        shieldTimer=0;
                    } else {
                        b.active=false; lives--;
                        invTimer=2.f;
                        addParticles(px+26,py+20,C_RED,30);
                        flashTimer=0.2f; flashColor=C_RED;
                        if(lives<=0){ state=ST_GAMEOVER; }
                    }
                }
            }
        }

        // enemy bullets hit bunkers
        for(auto&b:bullets){
            if(!b.active||!b.isEnemy) continue;
            for(auto&bk:bunkers){
                if(b.x>bk.x && b.x<bk.x+48 && b.y>bk.y && b.y<bk.y+24){
                    b.active=false; bk.hp--;
                }
            }
        }

        // powerup logic
        for(auto&pu:powerups){
            if(!pu.active) continue;
            pu.y+=pu.vy;
            if(pu.y>H+20){ pu.active=false; continue; }
            // collect
            if(pu.x>px && pu.x<px+52 && pu.y>py && pu.y<py+40){
                pu.active=false;
                score+=50;
                Color pc=pu.kind==0?C_CYAN:pu.kind==1?C_YELLOW:C_PINK;
                addParticles(pu.x,pu.y,pc,20);
                if(pu.kind==0) shieldTimer=8.f;
                else if(pu.kind==1) rapidTimer=8.f;
                else triTimer=8.f;
                flashTimer=0.1f; flashColor=pc;
            }
        }

        // particles
        for(auto&p:particles){
            p.x+=p.vx; p.y+=p.vy;
            p.vy+=0.03f; // gravity
            p.life-=dt;
        }
        particles.erase(std::remove_if(particles.begin(),particles.end(),[](const Particle&p){return p.life<=0;}),particles.end());
        bullets.erase(std::remove_if(bullets.begin(),bullets.end(),[](const Bullet&b){return !b.active;}),bullets.end());
        powerups.erase(std::remove_if(powerups.begin(),powerups.end(),[](const PowerUp&p){return !p.active;}),powerups.end());

        // check win
        bool anyAlive=false;
        for(auto&a:aliens) if(a.alive){anyAlive=true;break;}
        if(!anyAlive){ waveNum++; spawnWave(); spawnBunkers(); }
    }

    void drawGrid(){
        SDL_SetRenderDrawBlendMode(rend,SDL_BLENDMODE_BLEND);
        SDL_SetRenderDrawColor(rend,176,68,255,14);
        int spacing=40;
        for(int x=0;x<W;x+=spacing)
            SDL_RenderDrawLine(rend,x,0,x,H);
        for(float y=-spacing+(int)gridOffset;y<H;y+=spacing)
            SDL_RenderDrawLine(rend,0,(int)y,W,(int)y);
        SDL_SetRenderDrawBlendMode(rend,SDL_BLENDMODE_NONE);
    }

    void drawHUD(){
        // Score
        drawText(rend,font,"SCORE",10,10,C_GRAY);
        drawText(rend,font,std::to_string(score),10,28,C_YELLOW);
        // Hi score
        drawText(rend,font,"BEST",W/2-30,10,C_GRAY,true);
        drawText(rend,font,std::to_string(hiScore),W/2,28,C_WHITE,true);
        // Wave
        drawText(rend,font,"WAVE",W-80,10,C_GRAY);
        drawText(rend,font,std::to_string(waveNum),W-80,28,C_CYAN);
        // Lives (as mini ship icons)
        drawText(rend,font,"LIVES",10,H-22,C_GRAY);
        for(int i=0;i<lives;i++){
            int lx=60+i*22, ly=H-20;
            fillRect(rend,lx+4,ly-6,4,4,C_CYAN);
            fillRect(rend,lx,ly-2,12,4,C_CYAN);
            fillRect(rend,lx-2,ly+2,16,4,C_CYAN);
        }
        // Power-up indicators
        int px2=W-200;
        if(shieldTimer>0){
            Color sc=C_CYAN; sc.a=200;
            fillRect(rend,px2,H-22,14,14,{0,50,80,180});
            drawRect(rend,px2,H-22,14,14,sc);
            drawText(rend,fontSm,"SH",px2+1,H-21,sc);
            px2+=18;
        }
        if(rapidTimer>0){
            Color yc=C_YELLOW; yc.a=200;
            fillRect(rend,px2,H-22,14,14,{60,50,0,180});
            drawRect(rend,px2,H-22,14,14,yc);
            drawText(rend,fontSm,"RF",px2+1,H-21,yc);
            px2+=18;
        }
        if(triTimer>0){
            Color pk=C_PINK; pk.a=200;
            fillRect(rend,px2,H-22,14,14,{60,0,40,180});
            drawRect(rend,px2,H-22,14,14,pk);
            drawText(rend,fontSm,"3X",px2+1,H-21,pk);
        }
        // bottom border line
        drawLine(rend,0,H-32,W,H-32,C_PURPLE);
    }

    void drawTitle(){
        // Title
        float pulse=sinf(titlePulse)*0.5f+0.5f;
        Color tc={
            (Uint8)(176+pulse*79),
            (Uint8)(68),
            (Uint8)(200+pulse*55),
            255};
        drawText(rend,fontLg,"PIXEL DEFENDER",W/2,H/2-110,tc,true);
        Color sub={(Uint8)(0),(Uint8)(180+pulse*75),(Uint8)(200+pulse*55),255};
        drawText(rend,font,"NEON ARCADE EDITION",W/2,H/2-60,sub,true);
        // Controls
        drawText(rend,font,"A/D  or  ARROW KEYS  =  MOVE",W/2,H/2+10,C_GRAY,true);
        drawText(rend,font,"SPACE / W  =  SHOOT",W/2,H/2+34,C_GRAY,true);
        drawText(rend,font,"COLLECT POWER-UPS FOR BONUSES",W/2,H/2+58,C_GRAY,true);
        // Blink start
        if((int)(titlePulse*2)%2==0)
            drawText(rend,font,"PRESS  ENTER  TO  START",W/2,H/2+100,C_PINK,true);
        // powerup legend
        drawText(rend,fontSm,"[CYAN]=SHIELD  [YELLOW]=RAPID  [PINK]=TRISHOT",W/2,H/2+130,C_GRAY,true);
    }

    void drawGameOver(){
        drawText(rend,fontLg,"GAME OVER",W/2,H/2-80,C_RED,true);
        drawText(rend,font,("SCORE : "+std::to_string(score)).c_str(),W/2,H/2-20,C_YELLOW,true);
        drawText(rend,font,("BEST  : "+std::to_string(hiScore)).c_str(),W/2,H/2+10,C_WHITE,true);
        if((int)(titlePulse*2)%2==0)
            drawText(rend,font,"PRESS ENTER TO RETRY",W/2,H/2+60,C_CYAN,true);
    }

    void render(){
        // Background
        fillRect(rend,0,0,W,H,C_BG);
        drawGrid();

        // Stars
        for(auto&s:stars){
            Uint8 br=(Uint8)(s.brightness*255);
            fillRect(rend,(int)s.x,(int)s.y,s.size,s.size,{br,br,br,255});
        }

        // Screen flash overlay
        if(flashTimer>0){
            SDL_SetRenderDrawBlendMode(rend,SDL_BLENDMODE_BLEND);
            Color fc=flashColor; fc.a=(Uint8)(flashTimer*200);
            SDL_SetRenderDrawColor(rend,fc.r,fc.g,fc.b,fc.a);
            SDL_Rect sr={0,0,W,H};
            SDL_RenderFillRect(rend,&sr);
            SDL_SetRenderDrawBlendMode(rend,SDL_BLENDMODE_NONE);
        }

        if(state==ST_TITLE){
            drawTitle(); return;
        }

        // UFO
        if(ufoActive){
            // body
            fillCircle(rend,(int)ufoX+30,60,28,{40,10,80,255});
            fillCircle(rend,(int)ufoX+30,60,24,C_PURPLE);
            // dome
            fillCircle(rend,(int)ufoX+30,50,14,C_CYAN);
            // lights
            for(int i=0;i<5;i++){
                float a=i*1.26f+titlePulse;
                int lx=(int)(ufoX+30+cosf(a)*18);
                int ly=62+(int)(sinf(a)*6);
                Color lc=(i%2==0)?C_YELLOW:C_PINK;
                fillCircle(rend,lx,ly,3,lc);
            }
            drawText(rend,fontSm,"BONUS!",  (int)ufoX+8,42,C_YELLOW);
        }

        // Aliens
        for(auto&a:aliens){
            if(!a.alive) continue;
            float blink=a.hitTimer;
            drawAlien(rend,(int)a.x,(int)a.y,a.type,blink);
            // glow under aliens
            SDL_SetRenderDrawBlendMode(rend,SDL_BLENDMODE_BLEND);
            Color gc=a.type==0?C_CYAN:a.type==1?C_PURPLE:C_PINK;
            gc.a=30;
            setColor(rend,gc);
            SDL_Rect gr={(int)a.x,(int)a.y+30,40,6};
            SDL_RenderFillRect(rend,&gr);
            SDL_SetRenderDrawBlendMode(rend,SDL_BLENDMODE_NONE);
        }

        // Bunkers
        for(auto&bk:bunkers){
            if(bk.hp>0) drawBunker(rend,bk.x,bk.y,bk.hp,Bunker::MAX_HP);
        }

        // Bullets
        for(auto&b:bullets){
            if(!b.active) continue;
            if(!b.isEnemy){
                // Player bullet: cyan laser
                fillRect(rend,(int)b.x-2,(int)b.y-8,4,12,C_CYAN);
                fillRect(rend,(int)b.x-1,(int)b.y-10,2,4,C_WHITE);
                // glow
                SDL_SetRenderDrawBlendMode(rend,SDL_BLENDMODE_BLEND);
                SDL_SetRenderDrawColor(rend,0,212,255,40);
                SDL_Rect gr={(int)b.x-4,(int)b.y-10,8,14};
                SDL_RenderFillRect(rend,&gr);
                SDL_SetRenderDrawBlendMode(rend,SDL_BLENDMODE_NONE);
            } else {
                // Enemy bullet: zigzag red/pink
                fillRect(rend,(int)b.x-2,(int)b.y,4,10,C_PINK);
                fillRect(rend,(int)b.x,(int)b.y+3,4,4,C_RED);
            }
        }

        // Powerups
        for(auto&pu:powerups){
            if(!pu.active) continue;
            Color pc=pu.kind==0?C_CYAN:pu.kind==1?C_YELLOW:C_PINK;
            // rotating diamond
            float angle=titlePulse*2;
            int cx=(int)pu.x,cy=(int)pu.y;
            float r2=10.f;
            int pts[4][2];
            for(int i=0;i<4;i++){
                float a=angle+i*1.5708f;
                pts[i][0]=(int)(cx+cosf(a)*r2);
                pts[i][1]=(int)(cy+sinf(a)*r2);
            }
            // draw diamond
            for(int i=0;i<4;i++){
                int j=(i+1)%4;
                drawLine(rend,pts[i][0],pts[i][1],pts[j][0],pts[j][1],pc);
            }
            fillCircle(rend,cx,cy,4,pc);
            // label
            const char* labels[3]={"SH","RF","3X"};
            drawText(rend,fontSm,labels[pu.kind],cx-6,cy+12,pc);
        }

        // Particles
        SDL_SetRenderDrawBlendMode(rend,SDL_BLENDMODE_BLEND);
        for(auto&p:particles){
            float t=p.life/p.maxLife;
            Color pc=p.color;
            pc.a=(Uint8)(t*220);
            setColor(rend,pc);
            SDL_Rect pr={(int)p.x-p.size/2,(int)p.y-p.size/2,p.size,p.size};
            SDL_RenderFillRect(rend,&pr);
        }
        SDL_SetRenderDrawBlendMode(rend,SDL_BLENDMODE_NONE);

        // Player (blink when invincible)
        if(invTimer<=0 || (int)(invTimer*10)%2==0)
            drawPlayer(rend,(int)px,(int)py,shieldTimer>0);

        // HUD (on top)
        drawHUD();

        if(state==ST_GAMEOVER) drawGameOver();
    }

    void run(){
        lastTick=SDL_GetTicks();
        SDL_Event e;
        while(running){
            while(SDL_PollEvent(&e)){
                if(e.type==SDL_QUIT) running=false;
                if(e.type==SDL_KEYDOWN){
                    if(e.key.keysym.sym==SDLK_ESCAPE) running=false;
                    if(e.key.keysym.sym==SDLK_RETURN||e.key.keysym.sym==SDLK_KP_ENTER){
                        if(state==ST_TITLE||state==ST_GAMEOVER||state==ST_WIN)
                            reset();
                    }
                }
            }
            Uint32 now=SDL_GetTicks();
            float dt=(now-lastTick)/1000.f;
            if(dt>0.05f) dt=0.05f;
            lastTick=now;

            update(dt);
            render();
            SDL_RenderPresent(rend);

            Uint32 frame=SDL_GetTicks()-now;
            if(frame<1000/FPS) SDL_Delay(1000/FPS-frame);
        }
    }
};

int main(int, char**){
    if(SDL_Init(SDL_INIT_VIDEO)<0){ return 1; }
    if(TTF_Init()<0){ SDL_Quit(); return 1; }

    SDL_Window* win=SDL_CreateWindow(
        "PixelVerse Defender — Neon Arcade",
        SDL_WINDOWPOS_CENTERED,SDL_WINDOWPOS_CENTERED,
        W,H,SDL_WINDOW_SHOWN);
    if(!win){ TTF_Quit(); SDL_Quit(); return 1; }

    SDL_Renderer* rend=SDL_CreateRenderer(win,-1,SDL_RENDERER_ACCELERATED|SDL_RENDERER_PRESENTVSYNC);
    if(!rend){ SDL_DestroyWindow(win); TTF_Quit(); SDL_Quit(); return 1; }

    SDL_SetRenderDrawBlendMode(rend,SDL_BLENDMODE_BLEND);

    // Load a monospace/retro font from system
    const char* fontPaths[]={
        "/usr/share/fonts/truetype/dejavu/DejaVuSansMono-Bold.ttf",
        "/usr/share/fonts/truetype/liberation/LiberationMono-Bold.ttf",
        "/usr/share/fonts/truetype/freefont/FreeMono.ttf",
        "/usr/share/fonts/truetype/ubuntu/UbuntuMono-B.ttf",
        nullptr
    };
    TTF_Font* font=nullptr;
    TTF_Font* fontSm=nullptr;
    TTF_Font* fontLg=nullptr;
    for(int i=0;fontPaths[i];i++){
        font=TTF_OpenFont(fontPaths[i],14);
        if(font){ 
            fontSm=TTF_OpenFont(fontPaths[i],11);
            fontLg=TTF_OpenFont(fontPaths[i],36);
            break;
        }
    }
    if(!font){
        SDL_ShowSimpleMessageBox(SDL_MESSAGEBOX_ERROR,"Font Error","No font found",win);
        SDL_DestroyRenderer(rend);SDL_DestroyWindow(win);TTF_Quit();SDL_Quit();
        return 1;
    }

    Game g;
    g.win=win; g.rend=rend;
    g.font=font; g.fontSm=fontSm; g.fontLg=fontLg;
    g.init();
    g.run();

    TTF_CloseFont(font);
    TTF_CloseFont(fontSm);
    TTF_CloseFont(fontLg);
    SDL_DestroyRenderer(rend);
    SDL_DestroyWindow(win);
    TTF_Quit();
    SDL_Quit();
    return 0;
}
