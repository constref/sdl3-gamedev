#include <SDL3/SDL.h>
#include <SDL3/SDL_main.h>
#include <SDL3_mixer/SDL_mixer.h>
#include <array>
#include <filesystem>
#include <format>
#include <iostream>
#include <string>
#include <vector>

#define STB_IMAGE_IMPLEMENTATION
#include <stb/stb_image.h>

#include "components/animationcomponent.h"
#include "components/spritecomponent.h"
#include "gameobject.h"
#include "tmx.h"

using namespace std;

struct SDLState
{
    SDL_Window *window = nullptr;
    SDL_Renderer *renderer = nullptr;
    MIX_Mixer *mixer = nullptr;
    MIX_Track *trackMusic = nullptr;
    uint64_t musicPosition = 0;
    std::array<MIX_Track *, 16> tracks{};
    uint16_t nextTrackIdx = 0;

    int width, height, logW, logH;
    const bool *keys;
    bool fullscreen;

    SDLState() : keys(SDL_GetKeyboardState(nullptr))
    {
        fullscreen = false;
    }
};

const int TILE_SIZE = 32;

struct GameState
{
    std::vector<std::vector<GameObject>> layers;
    std::vector<GameObject> bullets;
    int playerLayer, playerIndex;
    SDL_FRect mapViewport;
    float bg2Scroll, bg3Scroll, bg4Scroll;
    bool debugMode;

    GameState(const SDLState &state)
    {
        playerLayer = -1;
        playerIndex = -1;
        mapViewport =
            SDL_FRect{.x = 0, .y = 0, .w = static_cast<float>(state.logW), .h = static_cast<float>(state.logH)};
        bg2Scroll = bg3Scroll = bg4Scroll = 0;
        debugMode = false;
    }

    GameObject &player()
    {
        return layers[playerLayer][playerIndex];
    }
};

struct TileSetTextures
{
    int firstGid;
    std::vector<SDL_Texture *> textures;
};

struct Resources
{
    const int ANIM_PLAYER_IDLE = 0;
    const int ANIM_PLAYER_RUN = 1;
    const int ANIM_PLAYER_SLIDE = 2;
    const int ANIM_PLAYER_SHOOT = 3;
    const int ANIM_PLAYER_SLIDE_SHOOT = 4;
    std::vector<Animation> playerAnims;
    const int ANIM_BULLET_MOVING = 0;
    const int ANIM_BULLET_HIT = 1;
    std::vector<Animation> bulletAnims;
    const int ANIM_ENEMY = 0;
    const int ANIM_ENEMY_HIT = 1;
    const int ANIM_ENEMY_DIE = 2;
    std::vector<Animation> enemyAnims;

    std::vector<SDL_Texture *> textures;
    SDL_Texture *texIdle, *texRun, *texSlide, *texBg1, *texBg2, *texBg3, *texBg4, *texBullet, *texBulletHit, *texShoot,
        *texRunShoot, *texSlideShoot, *texEnemy, *texEnemyHit, *texEnemyDie, *texPackage;

    std::vector<MIX_Audio *> audio;
    MIX_Audio *audioMusic;
    MIX_Audio *audioShoot, *audioShootHit, *audioEnemyHit, *audioMonsterDie;

    std::vector<TileSetTextures> tilesetTextures;
    std::unique_ptr<tmx::Map> map;

    SDL_Texture *loadTexture(SDL_Renderer *renderer, const std::string &filepath)
    {
        // get pixel data and image info
        int width = 0;
        int height = 0;
        int channels = 0;
        stbi_uc *pixData = stbi_load(filepath.c_str(), &width, &height, &channels, 4);

        // create surface, copy copy into texture
        SDL_Surface *surface = SDL_CreateSurfaceFrom(width, height, SDL_PIXELFORMAT_RGBA32, pixData, width * 4);
        SDL_Texture *tex = SDL_CreateTextureFromSurface(renderer, surface);
        textures.push_back(tex);
        SDL_SetTextureScaleMode(tex, SDL_SCALEMODE_NEAREST);

        // free STB pixel data first, then destroy surface
        stbi_image_free(pixData);
        SDL_DestroySurface(surface);

        return tex;
    }

    MIX_Audio *loadAudio(MIX_Mixer *mixer, const std::string &filepath)
    {
        MIX_Audio *newAudio = MIX_LoadAudio(mixer, filepath.c_str(), false);
        if (newAudio)
        {
            audio.push_back(newAudio);
            return newAudio;
        }
        else
        {
            SDL_ShowSimpleMessageBox(SDL_MESSAGEBOX_ERROR, "Error", std::format("Error loading {}", filepath).c_str(),
                                     nullptr);
            return nullptr;
        }
    }

    void load(SDLState &state)
    {
        playerAnims.resize(5);
        playerAnims[ANIM_PLAYER_IDLE] = Animation(8, 1.6f);
        playerAnims[ANIM_PLAYER_RUN] = Animation(4, 0.5f);
        playerAnims[ANIM_PLAYER_SLIDE] = Animation(1, 1.0f);
        playerAnims[ANIM_PLAYER_SHOOT] = Animation(4, 0.5f);
        playerAnims[ANIM_PLAYER_SLIDE_SHOOT] = Animation(4, 0.5f);
        bulletAnims.resize(2);
        bulletAnims[ANIM_BULLET_MOVING] = Animation(4, 0.05f);
        bulletAnims[ANIM_BULLET_HIT] = Animation(4, 0.15f);
        enemyAnims.resize(3);
        enemyAnims[ANIM_ENEMY] = Animation(8, 1.0f);
        enemyAnims[ANIM_ENEMY_HIT] = Animation(8, 1.0f);
        enemyAnims[ANIM_ENEMY_DIE] = Animation(18, 2.0f);

        texIdle = loadTexture(state.renderer, "data/idle.png");
        texRun = loadTexture(state.renderer, "data/run.png");
        texSlide = loadTexture(state.renderer, "data/slide.png");
        texBg1 = loadTexture(state.renderer, "data/bg/bg_layer1.png");
        texBg2 = loadTexture(state.renderer, "data/bg/bg_layer2.png");
        texBg3 = loadTexture(state.renderer, "data/bg/bg_layer3.png");
        texBg4 = loadTexture(state.renderer, "data/bg/bg_layer4.png");
        texBullet = loadTexture(state.renderer, "data/bullet.png");
        texBulletHit = loadTexture(state.renderer, "data/bullet_hit.png");
        texShoot = loadTexture(state.renderer, "data/shoot.png");
        texRunShoot = loadTexture(state.renderer, "data/shoot_run.png");
        texSlideShoot = loadTexture(state.renderer, "data/slide_shoot.png");
        texEnemy = loadTexture(state.renderer, "data/enemy.png");
        texEnemyHit = loadTexture(state.renderer, "data/enemy_hit.png");
        texEnemyDie = loadTexture(state.renderer, "data/enemy_die.png");
        texPackage = loadTexture(state.renderer, "data/tiles/package.png");

        audioMusic = loadAudio(state.mixer, "data/audio/Juhani Junkala [Retro Game Music Pack] Level 1.mp3");
        audioShoot = loadAudio(state.mixer, "data/audio/shoot.wav");
        audioShootHit = loadAudio(state.mixer, "data/audio/wall_hit.wav");
        audioEnemyHit = loadAudio(state.mixer, "data/audio/shoot_hit.wav");
        audioMonsterDie = loadAudio(state.mixer, "data/audio/monster_die.wav");

        // load the map XML and preload image(s)
        map = tmx::loadMap("data/maps/largemap.tmx");
        for (tmx::TileSet &tileSet : map->tileSets)
        {
            TileSetTextures tst;
            tst.firstGid = tileSet.firstgid;
            tst.textures.reserve(tileSet.tiles.size());

            for (tmx::Tile &tile : tileSet.tiles)
            {
                const std::string imagePath =
                    "data/tiles/" + std::filesystem::path(tile.image.source).filename().string();
                tst.textures.push_back(loadTexture(state.renderer, imagePath));
            }
            tilesetTextures.push_back(std::move(tst));
        }
    }

    void unload()
    {
        for (SDL_Texture *tex : textures)
        {
            SDL_DestroyTexture(tex);
        }

        for (MIX_Audio *loadedAudio : audio)
        {
            MIX_DestroyAudio(loadedAudio);
        }
    }
};

bool initialize(SDLState &state);
void cleanup(SDLState &state);
void drawObject(const SDLState &state, GameState &gs, GameObject &obj, const Resources &res, float width, float height,
                float deltaTime);
void update(SDLState &state, GameState &gs, Resources &res, GameObject &obj, float deltaTime);
void createTiles(const SDLState &state, GameState &gs, const Resources &res);
bool intersectAABB(const SDL_FRect &a, const SDL_FRect &b, glm::vec2 &overlap);
void collisionResponse(SDLState &state, GameState &gs, Resources &res, GameObject &objA, GameObject &objB,
                       glm::vec2 &tentativePos, glm::vec2 normal, glm::vec2 overlap, float deltaTime);
void handleKeyInput(const SDLState &state, GameState &gs, GameObject &obj, SDL_Scancode key, bool keyDown);
void drawParalaxBackground(const SDLState &state, const GameState &gs, SDL_Texture *texture, float xVelocity,
                           float &scrollPos, float scrollFactor, float deltaTime);
void playAudio(MIX_Audio *audio, SDLState &state);

int main(int argc, char *argv[])
{
    SDLState state;
    state.width = 1600;
    state.height = 900;
    state.logW = 384;
    state.logH = 216;

    if (!initialize(state))
    {
        return 1;
    }

    // load game assets
    Resources res;
    res.load(state);

    // setup game data
    GameState gs(state);
    createTiles(state, gs, res);
    uint64_t prevTime = SDL_GetTicks();

    // start playing music automatically
    MIX_SetTrackAudio(state.trackMusic, res.audioMusic);

    SDL_PropertiesID props = SDL_CreateProperties();
    SDL_SetNumberProperty(props, MIX_PROP_PLAY_LOOPS_NUMBER, -1);
    SDL_SetNumberProperty(props, MIX_PROP_PLAY_FADE_IN_MILLISECONDS_NUMBER, 3000);
    MIX_PlayTrack(state.trackMusic, props);

    // start the game loop
    bool running = true;
    while (running)
    {
        uint64_t nowTime = SDL_GetTicks();
        float deltaTime = (nowTime - prevTime) / 1000.0f;

        SDL_Event event{0};
        while (SDL_PollEvent(&event))
        {
            switch (event.type)
            {
                case SDL_EVENT_QUIT:
                {
                    running = false;
                    break;
                }
                case SDL_EVENT_WINDOW_RESIZED:
                {
                    state.width = event.window.data1;
                    state.height = event.window.data2;
                    break;
                }
                case SDL_EVENT_KEY_DOWN:
                {
                    handleKeyInput(state, gs, gs.player(), event.key.scancode, true);
                    break;
                }
                case SDL_EVENT_KEY_UP:
                {
                    handleKeyInput(state, gs, gs.player(), event.key.scancode, false);
                    if (event.key.scancode == SDL_SCANCODE_F12)
                    {
                        gs.debugMode = !gs.debugMode;
                    }
                    else if (event.key.scancode == SDL_SCANCODE_F11)
                    {
                        state.fullscreen = !state.fullscreen;
                        SDL_SetWindowFullscreen(state.window, state.fullscreen);
                    }
                    else if (event.key.scancode == SDL_SCANCODE_M)
                    {
                        if (MIX_TrackPlaying(state.trackMusic))
                        {
                            state.musicPosition = MIX_GetTrackPlaybackPosition(state.trackMusic);
                            MIX_StopTrack(state.trackMusic, 0);
                        }
                        else
                        {
                            MIX_PlayTrack(state.trackMusic, 0);
                            MIX_SetTrackPlaybackPosition(state.trackMusic, state.musicPosition);
                        }
                    }
                    break;
                }
            }
        }

        // update all objects
        for (auto &layer : gs.layers)
        {
            for (GameObject &obj : layer)
            {
                update(state, gs, res, obj, deltaTime);
            }
        }

        // update bullets
        for (GameObject &bullet : gs.bullets)
        {
            if (bullet.data.bullet.state != BulletState::inactive)
            {
                update(state, gs, res, bullet, deltaTime);
            }
        }

        const int mapWPixels = res.map->mapWidth * res.map->tileWidth;
        const int mapHPixels = res.map->mapHeight * res.map->tileHeight;

        // calculate viewport position
        gs.mapViewport.x = (gs.player().position.x + TILE_SIZE / 2) - gs.mapViewport.w / 2;
        gs.mapViewport.y = res.map->mapHeight * res.map->tileHeight - gs.mapViewport.h;

        // perform drawing commands
        SDL_SetRenderDrawColor(state.renderer, 20, 10, 30, 255);
        SDL_RenderClear(state.renderer);

        // draw background images
        SDL_RenderTexture(state.renderer, res.texBg1, nullptr, nullptr);
        drawParalaxBackground(state, gs, res.texBg4, gs.player().velocity.x, gs.bg4Scroll, 0.075f, deltaTime);
        drawParalaxBackground(state, gs, res.texBg3, gs.player().velocity.x, gs.bg3Scroll, 0.150f, deltaTime);
        drawParalaxBackground(state, gs, res.texBg2, gs.player().velocity.x, gs.bg2Scroll, 0.3f, deltaTime);

        // draw all objects
        for (auto &layer : gs.layers)
        {
            for (GameObject &obj : layer)
            {
                drawObject(state, gs, obj, res, TILE_SIZE, TILE_SIZE, deltaTime);
            }
        }

        // draw bullets
        for (GameObject &bullet : gs.bullets)
        {
            if (bullet.data.bullet.state != BulletState::inactive)
            {
                drawObject(state, gs, bullet, res, bullet.collider.w, bullet.collider.h, deltaTime);
            }
        }

        if (gs.debugMode)
        {
            // display some debug info
            SDL_SetRenderDrawColor(state.renderer, 255, 255, 255, 255);
            SDL_RenderDebugText(state.renderer, 5, 5,
                                std::format("S: {}, B: {}, G: {}, VP({:.1f}, {:.1f}), DT: {} AT: {}/{}",
                                            static_cast<int>(gs.player().data.player.state), gs.bullets.size(),
                                            gs.player().grounded, gs.mapViewport.x, gs.mapViewport.y, deltaTime,
                                            state.nextTrackIdx + 1, state.tracks.size())
                                    .c_str());
        }

        // swap buffers and present
        SDL_RenderPresent(state.renderer);
        prevTime = nowTime;
    }

    res.unload();
    cleanup(state);
    return 0;
}

bool initialize(SDLState &state)
{
    if (!SDL_Init(SDL_INIT_VIDEO))
    {
        SDL_ShowSimpleMessageBox(SDL_MESSAGEBOX_ERROR, "Error", "Error initializing SDL3", nullptr);
        return false;
    }

    // create the window
    state.window = SDL_CreateWindow("SDL3 Demo", state.width, state.height, SDL_WINDOW_RESIZABLE);
    if (!state.window)
    {
        SDL_ShowSimpleMessageBox(SDL_MESSAGEBOX_ERROR, "Error", "Error creating window", nullptr);
        cleanup(state);
        return false;
    }

    // create the renderer
    state.renderer = SDL_CreateRenderer(state.window, nullptr);
    if (!state.renderer)
    {
        SDL_ShowSimpleMessageBox(SDL_MESSAGEBOX_ERROR, "Error", "Error creating renderer", state.window);
        cleanup(state);
        return false;
    }
    SDL_SetRenderVSync(state.renderer, 1);

    // configure presentation
    SDL_SetRenderLogicalPresentation(state.renderer, state.logW, state.logH, SDL_LOGICAL_PRESENTATION_LETTERBOX);

    // initialize the SDL_mixer library
    if (!MIX_Init())
    {
        SDL_ShowSimpleMessageBox(SDL_MESSAGEBOX_ERROR, "Error", "Error initializing SDL3 Mixer", nullptr);
        cleanup(state);
        return false;
    }
    state.mixer = MIX_CreateMixerDevice(SDL_AUDIO_DEVICE_DEFAULT_PLAYBACK, nullptr);
    if (!state.mixer)
    {
        SDL_ShowSimpleMessageBox(SDL_MESSAGEBOX_ERROR, "Error", "Error creating SDL3 Mixer", nullptr);
        cleanup(state);
        return false;
    }
    // dedicated track for playing music
    state.trackMusic = MIX_CreateTrack(state.mixer);
    if (!state.trackMusic)
    {
        SDL_ShowSimpleMessageBox(SDL_MESSAGEBOX_ERROR, "Error", "Error creating music track", nullptr);
        cleanup(state);
        return false;
    }
    MIX_SetTrackGain(state.trackMusic, 0.7f);

    for (int i = 0; i < state.tracks.size(); ++i)
    {
        state.tracks[i] = MIX_CreateTrack(state.mixer);
        if (!state.tracks[i])
        {
            SDL_ShowSimpleMessageBox(SDL_MESSAGEBOX_ERROR, "Error", "Error creating track pool", nullptr);
            cleanup(state);
            return false;
        }
    }

    SDL_SetWindowFullscreen(state.window, state.fullscreen);

    return true;
}

void cleanup(SDLState &state)
{
    SDL_DestroyRenderer(state.renderer);
    SDL_DestroyWindow(state.window);
    MIX_DestroyMixer(state.mixer);
    SDL_Quit();
}

void drawObject(const SDLState &state, GameState &gs, GameObject &obj, const Resources &res, float width, float height,
                float deltaTime)
{
    SDL_FRect src{.x = 0, .y = 0, .w = width, .h = height};
    //AnimationComponent *animComp = obj.getComponent<AnimationComponent>();
    src.x = (obj.spriteFrame - 1) * width;
    //src.x = animComp->currentAnimation != -1 ? animComp->animations[animComp->currentAnimation].currentFrame() * width
    //                                         : (obj.spriteFrame - 1) * width;
    src.y = 0;

    SDL_FRect dst{
        .x = obj.position.x - gs.mapViewport.x, .y = obj.position.y - gs.mapViewport.y, .w = width, .h = height};

    SDL_FlipMode flipMode = obj.direction == -1 ? SDL_FLIP_HORIZONTAL : SDL_FLIP_NONE;
    if (!obj.shouldFlash)
    {
        SDL_RenderTextureRotated(state.renderer, obj.texture, &src, &dst, 0, nullptr, flipMode);
    }
    else
    {
        // flash object with a redish tint
        SDL_SetTextureColorModFloat(obj.texture, 2.5f, 1.0f, 1.0f);
        SDL_RenderTextureRotated(state.renderer, obj.texture, &src, &dst, 0, nullptr, flipMode);
        SDL_SetTextureColorModFloat(obj.texture, 1.0f, 1.0f, 1.0f);

        if (obj.flashTimer.step(deltaTime))
        {
            obj.shouldFlash = false;
        }
    }

    if (gs.debugMode)
    {
        SDL_FRect rectA{.x = obj.position.x + obj.collider.x - gs.mapViewport.x,
                        .y = obj.position.y + obj.collider.y - gs.mapViewport.y,
                        .w = obj.collider.w,
                        .h = obj.collider.h};
        SDL_SetRenderDrawBlendMode(state.renderer, SDL_BLENDMODE_BLEND);

        SDL_SetRenderDrawColor(state.renderer, 255, 0, 0, 150);
        SDL_RenderFillRect(state.renderer, &rectA);
        SDL_FRect sensor{.x = obj.position.x + obj.collider.x - gs.mapViewport.x,
                         .y = obj.position.y + obj.collider.y + obj.collider.h - gs.mapViewport.y,
                         .w = obj.collider.w,
                         .h = 1};
        SDL_SetRenderDrawColor(state.renderer, 0, 0, 255, 150);
        SDL_RenderFillRect(state.renderer, &sensor);

        SDL_SetRenderDrawBlendMode(state.renderer, SDL_BLENDMODE_NONE);
    }
}

void update(SDLState &state, GameState &gs, Resources &res, GameObject &obj, float deltaTime)
{
    float currentDirection = 0;
    if (obj.type == ObjectType::player)
    {
        if (state.keys[SDL_SCANCODE_A])
        {
            currentDirection += -1;
        }
        if (state.keys[SDL_SCANCODE_D])
        {
            currentDirection += 1;
        }
        Timer &weaponTimer = obj.data.player.weaponTimer;
        weaponTimer.step(deltaTime);

        const auto handleShooting = [&state, &gs, &res, &obj, &weaponTimer](SDL_Texture *tex, SDL_Texture *shootTex,
                                                                            int animIndex, int shootAnimIndex)
        {
            if (state.keys[SDL_SCANCODE_J])
            {
                // set shooting tex/anim
                obj.texture = shootTex;

                AnimationComponent *animComp = obj.getComponent<AnimationComponent>();
                animComp->currentAnimation = shootAnimIndex;

                if (weaponTimer.isTimeout())
                {
                    weaponTimer.reset();
                    // spawn some bullets
                    GameObject bullet;
                    bullet.data.bullet = BulletData();
                    bullet.type = ObjectType::bullet;
                    bullet.direction = gs.player().direction;
                    bullet.texture = res.texBullet;

                    AnimationComponent *animComp = new AnimationComponent(obj);
                    animComp->currentAnimation = res.ANIM_BULLET_MOVING;
                    animComp->animations = res.bulletAnims;
                    bullet.addComponent(animComp);

                    bullet.collider = SDL_FRect{.x = 0,
                                                .y = 0,
                                                .w = static_cast<float>(res.texBullet->h),
                                                .h = static_cast<float>(res.texBullet->h)};
                    const int yVariation = 40;
                    const float yVelocity = SDL_rand(yVariation) - yVariation / 2.0f;
                    bullet.velocity = glm::vec2(obj.velocity.x + 600.0f * obj.direction, yVelocity);
                    bullet.maxSpeedX = 1000.0f;
                    bullet.dynamic = true;
                    bullet.gravityFactor = 0;

                    // adjust bullet start position
                    const float left = 4;
                    const float right = 24;
                    const float t = (obj.direction + 1) / 2.0f; // results in a value of 0..1
                    const float xOffset = left + right * t;     // LERP between left and right based on direction
                    bullet.position = glm::vec2(obj.position.x + xOffset, obj.position.y + TILE_SIZE / 2 + 1);

                    // look for an inactive slot and overwrite the bullet
                    bool foundInactive = false;
                    for (int i = 0; i < gs.bullets.size() && !foundInactive; i++)
                    {
                        if (gs.bullets[i].data.bullet.state == BulletState::inactive)
                        {
                            foundInactive = true;
                            gs.bullets[i] = bullet;
                        }
                    }
                    // if no inactive slot was found, push a new bullet
                    if (!foundInactive)
                    {
                        gs.bullets.push_back(bullet);
                    }

                    playAudio(res.audioShoot, state);
                }
            }
            else
            {
                obj.texture = tex;
                AnimationComponent *animComp = obj.getComponent<AnimationComponent>();
                animComp->currentAnimation = animIndex;
            }
        };

        switch (obj.data.player.state)
        {
            case PlayerState::idle:
            {
                // switching to running state
                if (currentDirection)
                {
                    obj.data.player.state = PlayerState::running;
                }
                else
                {
                    // decelerate
                    if (obj.velocity.x)
                    {
                        const float factor = obj.velocity.x > 0 ? -1.5f : 1.5f;
                        float amount = factor * obj.acceleration.x * deltaTime;
                        if (std::abs(obj.velocity.x) < std::abs(amount))
                        {
                            obj.velocity.x = 0;
                        }
                        else
                        {
                            obj.velocity.x += amount;
                        }
                    }
                }
                handleShooting(res.texIdle, res.texShoot, res.ANIM_PLAYER_IDLE, res.ANIM_PLAYER_SHOOT);
                break;
            }
            case PlayerState::running:
            {
                // switching to idle state
                if (!currentDirection)
                {
                    obj.data.player.state = PlayerState::idle;
                }

                // moving in opposite direction of velocity, sliding!
                if (obj.velocity.x * obj.direction < 0 && obj.grounded)
                {
                    handleShooting(res.texSlide, res.texSlideShoot, res.ANIM_PLAYER_SLIDE, res.ANIM_PLAYER_SLIDE_SHOOT);
                }
                else
                {
                    handleShooting(res.texRun, res.texRunShoot, res.ANIM_PLAYER_RUN, res.ANIM_PLAYER_RUN);
                }
                break;
            }
            case PlayerState::jumping:
            {
                handleShooting(res.texRun, res.texRunShoot, res.ANIM_PLAYER_RUN, res.ANIM_PLAYER_RUN);
                break;
            }
        }
    }
    else if (obj.type == ObjectType::bullet)
    {
        switch (obj.data.bullet.state)
        {
            case BulletState::moving:
            {
                if (obj.position.x - gs.mapViewport.x < 0 ||          // left edge
                    obj.position.x - gs.mapViewport.x > state.logW || // right edge
                    obj.position.y - gs.mapViewport.y < 0 ||          // top edge
                    obj.position.y - gs.mapViewport.y > state.logH)   // bottom edge
                {
                    obj.data.bullet.state = BulletState::inactive;
                }
                break;
            }
            case BulletState::colliding:
            {
                auto *animComp = obj.getComponent<AnimationComponent>();
                if (animComp->animations[animComp->currentAnimation].isDone())
                {
                    obj.data.bullet.state = BulletState::inactive;
                }
                break;
            }
        }
    }
    else if (obj.type == ObjectType::enemy)
    {
        EnemyData &d = obj.data.enemy;
        switch (d.state)
        {
            case EnemyState::shambling:
            {
                glm::vec2 playerDir = gs.player().position - obj.position;
                if (glm::length(playerDir) < 100)
                {
                    currentDirection = playerDir.x < 0 ? -1.0f : 1.0f;
                    obj.acceleration = glm::vec2(30, 0);
                }
                else
                {
                    obj.acceleration = glm::vec2(0);
                    obj.velocity.x = 0;
                }
                break;
            }
            case EnemyState::damaged:
            {
                if (d.damageTimer.step(deltaTime))
                {
                    d.state = EnemyState::shambling;
                    obj.texture = res.texEnemy;

                    auto *animComp = obj.getComponent<AnimationComponent>();
                    animComp->currentAnimation = res.ANIM_ENEMY;
                }
                break;
            }
            case EnemyState::dead:
            {
                obj.velocity.x = 0;
				auto *animComp = obj.getComponent<AnimationComponent>();
                if (animComp->currentAnimation != -1 &&
                    animComp->animations[animComp->currentAnimation].isDone())
                {
                    // remove animation and set to last frame
                    animComp->currentAnimation = -1;
                    obj.spriteFrame = 18;
                }
                break;
            }
        }
    }

    if (currentDirection)
    {
        obj.direction = currentDirection;
    }

    // physics and collision detection
    // add acceleration to velocity
    obj.velocity += currentDirection * obj.acceleration * deltaTime;
    if (std::abs(obj.velocity.x) > obj.maxSpeedX)
    {
        obj.velocity.x = currentDirection * obj.maxSpeedX;
    }

    // apply gravity
    if (obj.dynamic)
    {
        obj.velocity += glm::vec2(0, 500) * deltaTime * obj.gravityFactor;
    }

    // handle collisions
    glm::vec2 tentativePos = obj.position;
    bool contacts[4]{false}; // top, right, bottom, left

    for (int axis = 0; axis < obj.position.length() && obj.dynamic; ++axis)
    {
        // integrate velocity per axis
        tentativePos[axis] += obj.velocity[axis] * deltaTime;

        for (auto &layer : gs.layers)
        {
            for (GameObject &objB : layer)
            {
                if (&obj != &objB && objB.collider.w > 0 && objB.collider.h > 0)
                {
                    SDL_FRect rectA{.x = tentativePos.x + obj.collider.x,
                                    .y = tentativePos.y + obj.collider.y,
                                    .w = obj.collider.w,
                                    .h = obj.collider.h};
                    SDL_FRect rectB{.x = objB.position.x + objB.collider.x,
                                    .y = objB.position.y + objB.collider.y,
                                    .w = objB.collider.w,
                                    .h = objB.collider.h};

                    glm::vec2 overlap;
                    if (intersectAABB(rectA, rectB, overlap))
                    {
                        glm::vec2 normal{0};
                        if (axis == 0) // Horizontal collision
                        {
                            if (obj.position.x + obj.collider.x + obj.collider.w <=
                                objB.position.x + objB.collider.x) // right
                            {
                                normal = glm::vec2(-1, 0);
                                contacts[1] = true;
                            }
                            else if (obj.position.x + obj.collider.x >=
                                     objB.position.x + objB.collider.x + objB.collider.w) // left
                            {
                                normal = glm::vec2(1, 0);
                                contacts[3] = true;
                            }
                        }
                        else if (axis == 1) // Vertical collision
                        {
                            if (obj.position.y + obj.collider.y + obj.collider.h <=
                                objB.position.y + objB.collider.y) // down
                            {
                                normal = glm::vec2(0, -1);
                                contacts[2] = true;
                            }
                            else if (obj.position.y + obj.collider.y >=
                                     objB.position.y + objB.collider.y + objB.collider.h) // up
                            {
                                normal = glm::vec2(0, 1);
                                contacts[0] = true;
                            }
                        }
                        collisionResponse(state, gs, res, obj, objB, tentativePos, normal, overlap, deltaTime);
                    }
                }
            }
        }
    }

    obj.grounded = contacts[2];
    if (contacts[2] && !obj.contacts[2])
    {
        // landed event
        if (obj.type == ObjectType::player)
        {
            // reset jump state
            obj.data.player.state = currentDirection ? PlayerState::running : PlayerState::idle;
        }
    }
    else if (!contacts[2] && obj.contacts[2])
    {
        // leave ground event
    }
    // update object's contacts
    for (int i = 0; i < 4; i++)
    {
        obj.contacts[i] = contacts[i];
    }

    // update position after collision checks
    obj.position = tentativePos;

    // update the animation
    auto *animComp = obj.getComponent<AnimationComponent>();
    if (animComp)
		animComp->update(deltaTime);
}

void collisionResponse(SDLState &state, GameState &gs, Resources &res, GameObject &objA, GameObject &objB,
                       glm::vec2 &tentativePos, glm::vec2 normal, glm::vec2 overlap, float deltaTime)
{
    auto resolveCollision = [&objA, &tentativePos, &normal, &overlap]() { tentativePos += normal * overlap; };
    auto clearVelocity = [&objA, &tentativePos, &normal, &overlap]()
    {
        if (normal.x != 0)
        {
            objA.velocity.x = 0;
        }
        else if (normal.y != 0)
        {
            objA.velocity.y = 0;
        }
    };

    if (objA.type == ObjectType::player)
    {
        if (objB.type == ObjectType::level)
        {
            clearVelocity();
            resolveCollision();
        }
        else if (objB.type == ObjectType::package)
        {
        }
    }
    else if (objA.type == ObjectType::bullet)
    {
        auto destroyBullet = [&objA, &res, resolveCollision, clearVelocity]()
        {
            objA.dynamic = false;
            objA.data.bullet.state = BulletState::colliding;
            objA.texture = res.texBulletHit;

            auto *animComp = objA.getComponent<AnimationComponent>();
            animComp->currentAnimation = res.ANIM_BULLET_HIT;
            resolveCollision();
            clearVelocity();
        };
        switch (objA.data.bullet.state)
        {
            case BulletState::moving:
            {
                switch (objB.type)
                {
                    case ObjectType::level:
                    {
                        destroyBullet();
                        playAudio(res.audioShootHit, state);
                        break;
                    }
                    case ObjectType::enemy:
                    {
                        EnemyData &d = objB.data.enemy;
                        if (d.state != EnemyState::dead)
                        {
                            destroyBullet();

                            objB.direction = -objA.direction;
                            objB.shouldFlash = true;
                            objB.flashTimer.reset();
                            objB.texture = res.texEnemyHit;

                            auto *animComp = objB.getComponent<AnimationComponent>();
                            animComp->currentAnimation = res.ANIM_ENEMY_HIT;
                            d.state = EnemyState::damaged;
                            // damage the enemy and flag dead if needed
                            d.healthPoints -= 10;
                            if (d.healthPoints <= 0)
                            {
                                d.state = EnemyState::dead;
                                objB.dynamic = false;
                                objB.collider.w = 0;
                                objB.collider.h = 0;
                                objB.texture = res.texEnemyDie;

                                auto *animComp = objB.getComponent<AnimationComponent>();
                                animComp->currentAnimation = res.ANIM_ENEMY_DIE;
                                playAudio(res.audioMonsterDie, state);
                            }
                            playAudio(res.audioEnemyHit, state);
                        }
                    }
                }
                break;
            }
        }
    }
    else if (objA.type == ObjectType::enemy)
    {
        if (objB.type == ObjectType::level)
        {
            clearVelocity();
            resolveCollision();
        }
    }
}

bool intersectAABB(const SDL_FRect &a, const SDL_FRect &b, glm::vec2 &overlap)
{
    const float minXA = a.x;
    const float maxXA = a.x + a.w;
    const float minYA = a.y;
    const float maxYA = a.y + a.h;
    const float minXB = b.x;
    const float maxXB = b.x + b.w;
    const float minYB = b.y;
    const float maxYB = b.y + b.h;

    if ((minXA < maxXB && maxXA > minXB) && (minYA < maxYB && maxYA > minYB))
    {
        overlap.x = std::min(maxXA - minXB, maxXB - minXA);
        overlap.y = std::min(maxYA - minYB, maxYB - minYA);
        return true;
    }
    return false;
}

void createTiles(const SDLState &state, GameState &gs, const Resources &res)
{
    struct LayerVisitor
    {
        const SDLState &state;
        GameState &gs;
        const Resources &res;

        LayerVisitor(const SDLState &state, GameState &gs, const Resources &res) : state(state), gs(gs), res(res) {}

        auto createObject(int r, int c, SDL_Texture *tex, ObjectType type)
        {
            GameObject o;
            o.type = type;
            o.position = glm::vec2(c * res.map->tileWidth, r * res.map->tileHeight);
            // c * res.map->tileWidth,
            // state.logH - (res.map->mapHeight - r) * res.map->tileHeight);
            o.texture = tex;
            o.collider = {.x = 0, .y = 0, .w = TILE_SIZE, .h = TILE_SIZE};
            return o;
        }

        void operator()(tmx::Layer &layer) // Tile layers
        {
            std::vector<GameObject> newLayer;
            int i = 0;
            for (int tGid : layer.data)
            {
                if (tGid) // if not an empty slot
                {
                    const auto itr = std::find_if(res.tilesetTextures.begin(), res.tilesetTextures.end(),
                                                  [tGid](const TileSetTextures &tst)
                    { return tGid >= tst.firstGid && tGid <= tst.firstGid + tst.textures.size() - 1; });

                    const TileSetTextures &tst = *itr;
                    SDL_Texture *tex = tst.textures[tGid - tst.firstGid];

                    int r = i / res.map->mapWidth;
                    int c = i % res.map->mapWidth;

                    auto tile = createObject(r, c, tex, ObjectType::level);
                    tile.spriteFrame = 1;
                    if (layer.name != "Level")
                    {
                        tile.collider.w = 0;
                        tile.collider.h = 0;
                    }
                    newLayer.push_back(tile);
                }
                i++;
            }
            gs.layers.push_back(newLayer);
        }
        void operator()(tmx::ObjectGroup &objectGroup) // Object layers
        {
            std::vector<GameObject> newLayer;
            for (tmx::LayerObject &obj : objectGroup.objects)
            {
                glm::vec2 objPos(static_cast<int>(obj.x / res.map->tileWidth) * res.map->tileWidth,
                                 static_cast<int>(obj.y / res.map->tileHeight) * res.map->tileHeight);
                if (obj.type == "Player")
                {
                    GameObject player = createObject(1, 1, res.texIdle, ObjectType::player);

                    player.position = objPos;
                    player.data.player = PlayerData();

                    SpriteComponent *spriteComp = new SpriteComponent(player);
                    spriteComp->texture = res.texIdle;
                    player.addComponent(spriteComp);

                    AnimationComponent *animComp = new AnimationComponent(player);
                    animComp->animations = res.playerAnims;
                    animComp->currentAnimation = res.ANIM_PLAYER_IDLE;
                    player.addComponent(animComp);

                    player.acceleration = glm::vec2(300, 0);
                    player.maxSpeedX = 100;
                    player.dynamic = true;
                    player.collider = {.x = 11, .y = 6, .w = 10, .h = 26};
                    newLayer.push_back(player);
                    gs.playerIndex = 0;
                    gs.playerLayer = static_cast<int>(gs.layers.size());
                }
                else if (obj.type == "Enemy")
                {
                    GameObject enemy = createObject(1, 1, res.texEnemy, ObjectType::enemy);
                    enemy.position = objPos;
                    enemy.data.enemy = EnemyData();

                    SpriteComponent *spriteComp = new SpriteComponent(enemy);
                    spriteComp->texture = res.texEnemy;
                    enemy.addComponent(spriteComp);

                    AnimationComponent *animComp = new AnimationComponent(enemy);
                    animComp->currentAnimation = res.ANIM_ENEMY;
                    animComp->animations = res.enemyAnims;
                    enemy.addComponent(animComp);

                    enemy.collider = SDL_FRect{.x = 10, .y = 4, .w = 12, .h = 28};
                    enemy.maxSpeedX = 15;
                    enemy.dynamic = true;
                    newLayer.push_back(enemy);
                }
                else if (obj.type == "Package")
                {
                    GameObject package = createObject(1, 1, res.texPackage, ObjectType::package);
                    package.position = objPos;
                    newLayer.push_back(package);
                }
            }
            gs.layers.push_back(std::move(newLayer));
        }
    };

    for (auto &layer : res.map->layers)
    {
        std::visit(LayerVisitor(state, gs, res), layer);
    }
}

void handleKeyInput(const SDLState &state, GameState &gs, GameObject &obj, SDL_Scancode key, bool keyDown)
{
    const float JUMP_FORCE = -200.0f;
    const auto jump = [&]()
    {
        if (key == SDL_SCANCODE_K && keyDown && obj.grounded)
        {
            obj.velocity.y += JUMP_FORCE;
            obj.data.player.state = PlayerState::jumping;
        }
    };

    if (obj.type == ObjectType::player)
    {
        switch (obj.data.player.state)
        {
            case PlayerState::idle:
            case PlayerState::running:
            {
                jump();
                break;
            }
        }
    }
}

void drawParalaxBackground(const SDLState &state, const GameState &gs, SDL_Texture *texture, float xVelocity,
                           float &scrollPos, float scrollFactor, float deltaTime)
{
    scrollPos -= xVelocity * scrollFactor * deltaTime;
    if (scrollPos <= -texture->w)
    {
        scrollPos = 0;
    }

    SDL_FRect dst{.x = scrollPos,
                  .y = static_cast<float>(state.logH - texture->h),
                  .w = texture->w * 2.0f,
                  .h = static_cast<float>(texture->h)};

    SDL_RenderTextureTiled(state.renderer, texture, nullptr, 1, &dst);
}

void playAudio(MIX_Audio *audio, SDLState &state)
{
    MIX_SetTrackAudio(state.tracks[state.nextTrackIdx], audio);
    MIX_PlayTrack(state.tracks[state.nextTrackIdx], 0);
    state.nextTrackIdx = (state.nextTrackIdx + 1) % state.tracks.size();
}
