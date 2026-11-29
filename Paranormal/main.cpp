#include <SDL2/SDL.h>
#include <GLES3/gl3.h>

#include <cstdio>
#include <cmath>
#include <algorithm>

#include "Core/ResourceManager.h"
#include "Core/fps_logger.h"
#include "Core/pause_system.h"
#include "Core/profiler.h"
#include "Core/adaptive_quality.h"

#include "graphics/renderer.h"
#include "graphics/math3d.h"
#include "graphics/responsive_layout.h"

#include "player/controller.h"
#include "player/touch.h"
#include "player/interaction.h"

#include "World/21st_street/21st_street.h"
#include "hunting_gadgets/emf_metre/emf.h"
#include "hunting_gadgets/ir_thermometer/ir_thermometer.h"
#include "hunting_gadgets/uv_light/uv_light.h"
#include "hunting_gadgets/dots_projector/dots_projector.h"
#include "ghosts/ghost_manager.h"
#include "investigation/investigation_manager.h"
#include "investigation/journal_ui.h"

int main(int argc, char* argv[]) {
    (void)argc;
    (void)argv;

    // Avoid duplicate synthetic mouse events generated from Android touch input.
    SDL_SetHint(SDL_HINT_TOUCH_MOUSE_EVENTS, "0");
    SDL_SetHint(SDL_HINT_ANDROID_BLOCK_ON_PAUSE, "1");
    // 1. Initialize SDL2
    if (SDL_Init(SDL_INIT_VIDEO | SDL_INIT_EVENTS) != 0) {
        SDL_Log("SDL initialization failed: %s", SDL_GetError());
        return 1;
    }

    const QualityPreset defaultQuality = QualityPreset::Medium;
    GraphicsConfig initialConfig = GraphicsPresets::build(defaultQuality);

    // 2. Request OpenGL ES 3.0 + MSAA attributes BEFORE creating window/context
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_PROFILE_MASK, SDL_GL_CONTEXT_PROFILE_ES);
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION, 3);
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION, 0);
    SDL_GL_SetAttribute(SDL_GL_DOUBLEBUFFER, 1);
    SDL_GL_SetAttribute(SDL_GL_DEPTH_SIZE, 24);
    SDL_GL_SetAttribute(SDL_GL_STENCIL_SIZE, 0);
    SDL_GL_SetAttribute(SDL_GL_ALPHA_SIZE, 8);
    AntiAliasingSystem::configureSDLAttributes(initialConfig.aaMode);

    SDL_Window* window = SDL_CreateWindow(
        "Paranormal",
        SDL_WINDOWPOS_CENTERED,
        SDL_WINDOWPOS_CENTERED,
        1600,
        720,
        SDL_WINDOW_OPENGL | SDL_WINDOW_FULLSCREEN_DESKTOP | SDL_WINDOW_RESIZABLE
    );

    if (!window) {
        SDL_Log("Window creation failed: %s", SDL_GetError());
        SDL_Quit();
        return 1;
    }

    // 3. Create OpenGL ES 3.0 Context
    SDL_GLContext context = SDL_GL_CreateContext(window);
    if (!context && initialConfig.aaMode != AntiAliasingMode::None) {
        SDL_Log("Window MSAA context unavailable (%s); retrying with FBO MSAA / FXAA fallback.", SDL_GetError());
        AntiAliasingSystem::configureSDLAttributes(AntiAliasingMode::None);
        context = SDL_GL_CreateContext(window);
    }

    if (!context) {
        SDL_Log("OpenGL ES 3.0 context creation failed: %s", SDL_GetError());
        SDL_DestroyWindow(window);
        SDL_Quit();
        return 1;
    }

    int actualMajor = 0, actualMinor = 0, actualProfile = 0;
    SDL_GL_GetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION, &actualMajor);
    SDL_GL_GetAttribute(SDL_GL_CONTEXT_MINOR_VERSION, &actualMinor);
    SDL_GL_GetAttribute(SDL_GL_CONTEXT_PROFILE_MASK, &actualProfile);
    if (actualProfile != SDL_GL_CONTEXT_PROFILE_ES || actualMajor < 3) {
        SDL_Log("ERROR: Requested OpenGL ES 3.0, but SDL created profile=%d version=%d.%d",
                actualProfile, actualMajor, actualMinor);
        SDL_GL_DeleteContext(context);
        SDL_DestroyWindow(window);
        SDL_Quit();
        return 1;
    }

    SDL_GL_SetSwapInterval(1);

    int width = 1600;
    int height = 720;
    SDL_GL_GetDrawableSize(window, &width, &height);

    // 4. Initialize Renderer & Centralized ResourceManager
    Renderer renderer;
    if (!renderer.initialize(width, height, defaultQuality)) {
        SDL_Log("Renderer ES 3.0 initialization failed.");
        SDL_GL_DeleteContext(context);
        SDL_DestroyWindow(window);
        SDL_Quit();
        return 1;
    }

    // 5. Initialize 21st Street Haunted House World (with cached mesh prototypes & instancing)
    TwentyFirstStreet world;
    if (!world.create(renderer.getResourceManager())) {
        SDL_Log("21st Street world creation failed.");
        renderer.shutdown();
        SDL_GL_DeleteContext(context);
        SDL_DestroyWindow(window);
        SDL_Quit();
        return 1;
    }

    const size_t materialTextureBytes = 5 * 3 * (256 * 256 * 4 + (256 * 256 * 4) / 3);
    renderer.getProfiler().setMemoryFootprint(world.getGeometryGpuBytes(), materialTextureBytes);

    // 6. Initialize Player on 21st Street facing North (-Z) toward the house
    FirstPersonController player;
    player.position = world.getConfig().playerSpawnPos;
    player.yaw = world.getConfig().playerSpawnYaw;
    player.pitch = world.getConfig().playerSpawnPitch;
    player.moveSpeed = 4.6f;
    player.lookSensitivity = 0.0032f;

    // 7. Initialize Hunting Gadgets (EMF Reader + Industrial IR Thermometer)
    EMFReader emfReader;
    if (!emfReader.initialize()) {
        SDL_Log("EMF Reader initialization failed.");
        world.destroy();
        renderer.shutdown();
        SDL_GL_DeleteContext(context);
        SDL_DestroyWindow(window);
        SDL_Quit();
        return 1;
    }
    IRThermometer irThermometer;
    if (!irThermometer.initialize(world.getConfig(), false)) {
        SDL_Log("IR Thermometer initialization failed.");
        emfReader.shutdown();
        world.destroy();
        renderer.shutdown();
        SDL_GL_DeleteContext(context);
        SDL_DestroyWindow(window);
        SDL_Quit();
        return 1;
    }

    paranormal::GhostManager ghostManager;
    if (!ghostManager.startInvestigation(world, &emfReader, &irThermometer)) {
        SDL_Log("WARNING: GhostManager failed to assign initial room; falling back to default test source.");
        emfReader.setDebugTestEmitterEnabled(true);
    }

    irThermometer.getSensorMutable().setRoomRegistry(&ghostManager.getRoomRegistry());

    UVFlashlight uvFlashlight;
    DOTSProjector dotsProjector;
    if (!dotsProjector.initialize()) {
        uvFlashlight.shutdown();
        irThermometer.shutdown();
        emfReader.shutdown();
        world.destroy();
        renderer.shutdown();
        SDL_GL_DeleteContext(context);
        SDL_DestroyWindow(window);
        SDL_Quit();
        return 1;
    }
    const auto* favouriteRoomForUV = ghostManager.getRoomRegistry().findRoom(ghostManager.getActiveGhost().assignedRoomId);
    uvFlashlight.initialize(favouriteRoomForUV, ghostManager.getActiveGhost().investigationSeed, &world.getGeometry());

    Interaction interaction;
    interaction.syncGadgetState(emfReader, irThermometer);

    // 8. Initialize Landscape Touch Input, Pause System & Session FPS Logger
    TouchInput touch;
    touch.updateLayout(width, height);

    PauseSystem pauseSystem;
    FPSLogger fpsLogger;
    fpsLogger.beginSession();

    paranormal::InvestigationManager investigation;
    investigation.begin();
    paranormal::JournalUI journal;
    journal.updateLayout(static_cast<float>(width), static_cast<float>(height));
    auto resetInvestigationJournal = [&]() {
        investigation.begin();
        const auto* room = ghostManager.getRoomRegistry().findRoom(ghostManager.getActiveGhost().assignedRoomId);
        uvFlashlight.resetEvidence(room, ghostManager.getActiveGhost().investigationSeed, &world.getGeometry());
        dotsProjector.resetEvidence();
    };

    bool appInBackground = false;
    auto recoverGLContextIfNeeded = [&]() -> bool {
        if (SDL_GL_MakeCurrent(window, context) == 0 && glGetString(GL_VERSION) != nullptr && renderer.areContextResourcesValid()) return true;
        SDL_Log("OpenGL context was lost; rebuilding renderer and world resources.");
        SDL_GLContext oldContext = context;
        SDL_GLContext newContext = SDL_GL_CreateContext(window);
        if (!newContext) {
            SDL_Log("Unable to restore OpenGL context: %s", SDL_GetError());
            return false;
        }
        context = newContext;
        SDL_GL_MakeCurrent(window, context);
        if (oldContext) SDL_GL_DeleteContext(oldContext);

        // Resource names from the lost context are invalid. Recreate every GPU owner.
        world.destroy();
        uvFlashlight.shutdown();
        dotsProjector.shutdown();
        irThermometer.shutdown();
        emfReader.shutdown();
        renderer.shutdown();
        if (!renderer.initialize(width, height, defaultQuality)) return false;
        if (!world.create(renderer.getResourceManager())) return false;
        if (!emfReader.initialize()) return false;
        if (!irThermometer.initialize(world.getConfig(), false)) return false;
        irThermometer.getSensorMutable().setRoomRegistry(&ghostManager.getRoomRegistry());
        const auto* activeRoom = ghostManager.getRoomRegistry().findRoom(ghostManager.getActiveGhost().assignedRoomId);
        if (!uvFlashlight.initialize(activeRoom, ghostManager.getActiveGhost().investigationSeed, &world.getGeometry())) return false;
        if (!dotsProjector.initialize()) return false;
        interaction.syncGadgetState(emfReader, irThermometer);
        touch.updateLayout(width, height);
        journal.updateLayout(static_cast<float>(width), static_cast<float>(height));
        SDL_GL_SetSwapInterval(1);
        return true;
    };

    bool running = true;
    int frontEndScreen = 0; // 0 main menu, 1 map selection, 2 graphics settings, 3 gameplay
    auto handleFrontEndTap = [&](float x, float y) {
        ResponsiveLayout responsive;
        responsive.update(static_cast<float>(width), static_cast<float>(height));
        const float scale = responsive.scale();
        const float cx = width * 0.5f, cy = height * 0.5f;
        auto hit = [&](float x0,float y0,float x1,float y1) { return x>=x0 && x<=x1 && y>=y0 && y<=y1; };
        const float bw=300.0f*scale, bh=62.0f*scale, gap=17.0f*scale;
        if (frontEndScreen == 0) {
            const float y1=cy-42.0f*scale;
            if (hit(cx-bw/2,y1-bh/2,cx+bw/2,y1+bh/2)) frontEndScreen=1;
            else if (hit(cx-bw/2,y1+bh/2+gap,cx+bw/2,y1+bh*1.5f+gap)) frontEndScreen=2;
            else if (hit(cx-bw/2,y1+bh*1.5f+gap*2,cx+bw/2,y1+bh*2.5f+gap*2)) running=false;
        } else if (frontEndScreen == 1) {
            if (hit(cx-160*scale,cy+55*scale,cx+160*scale,cy+65*scale+bh)) {
                frontEndScreen=3;
                pauseSystem.resumeGame();
            } else if (hit(cx-160*scale,cy+135*scale,cx+160*scale,cy+155*scale+bh)) frontEndScreen=0;
        } else if (frontEndScreen == 2) {
            if (hit(cx-260*scale,cy-70*scale,cx+260*scale,cy+65*scale)) {
                int next=(static_cast<int>(renderer.getActiveQualityPreset())+1)%4;
                renderer.setQualityPreset(static_cast<QualityPreset>(next));
            } else if (hit(cx-160*scale,cy+65*scale,cx+160*scale,cy+150*scale)) frontEndScreen=0;
        }
    };
    bool uvTouchCaptured = false;
    SDL_FingerID uvTouchFinger = 0;
    bool dotsTouchCaptured = false;
    SDL_FingerID dotsTouchFinger = 0;
    bool dotsPickupTouchCaptured = false;
    SDL_FingerID dotsPickupTouchFinger = 0;
    bool flashlightTouchCaptured = false;
    SDL_FingerID flashlightTouchFinger = 0;
    bool mainFlashlightEnabled = true;
    Uint64 previous = SDL_GetPerformanceCounter();
    const double frequency = static_cast<double>(SDL_GetPerformanceFrequency());

    // 9. Main Loop
    while (running) {
        renderer.getProfiler().beginFrame();

        SDL_Event event;
        while (SDL_PollEvent(&event)) {
            if (event.type == SDL_QUIT || event.type == SDL_APP_TERMINATING) {
                running = false;
            }
            if (event.type == SDL_APP_WILLENTERBACKGROUND || event.type == SDL_APP_DIDENTERBACKGROUND) {
                appInBackground = true;
                pauseSystem.pauseGame();
                touch.cancelGameplayTouches(player, irThermometer);
                irThermometer.setTriggerHeld(false);
            }
            if ((event.type == SDL_APP_DIDENTERFOREGROUND || event.type == SDL_APP_WILLENTERFOREGROUND) && appInBackground) {
                appInBackground = false;
                if (!recoverGLContextIfNeeded()) running = false;
                previous = SDL_GetPerformanceCounter();
            }

            if (frontEndScreen != 3) {
                if (event.type == SDL_KEYDOWN) {
                    if (event.key.keysym.sym == SDLK_ESCAPE) {
                        if (frontEndScreen == 0) running = false;
                        else frontEndScreen = 0;
                    } else if (event.key.keysym.sym == SDLK_RETURN && frontEndScreen == 1) {
                        frontEndScreen = 3;
                        pauseSystem.resumeGame();
                    }
                    continue;
                }
                if (event.type == SDL_MOUSEBUTTONDOWN && event.button.button == SDL_BUTTON_LEFT) {
                    int ww=1,wh=1; SDL_GetWindowSize(window,&ww,&wh);
                    handleFrontEndTap(event.button.x * (static_cast<float>(width)/std::max(1,ww)),
                                      event.button.y * (static_cast<float>(height)/std::max(1,wh)));
                    continue;
                }
                if (event.type == SDL_FINGERDOWN) {
                    handleFrontEndTap(event.tfinger.x * width, event.tfinger.y * height);
                    continue;
                }
                if (event.type == SDL_FINGERUP || event.type == SDL_FINGERMOTION || event.type == SDL_MOUSEBUTTONUP) continue;
            }

            if (event.type == SDL_KEYDOWN) {
                const SDL_Keycode key = event.key.keysym.sym;
                if (key == SDLK_ESCAPE) {
                    if (journal.isOpen()) journal.close();
                    else {
                        pauseSystem.togglePauseFromKey();
                        if (pauseSystem.isPaused()) touch.cancelGameplayTouches(player, irThermometer);
                    }
                } else if (key == SDLK_j && !pauseSystem.isPaused()) {
                    journal.toggle();
                    if (journal.isOpen()) touch.cancelGameplayTouches(player, irThermometer);
                }
#ifdef DEBUG
                else if (key == SDLK_p) renderer.togglePerformanceOverlay();
                else if (key == SDLK_t) renderer.toggleTextDiagnosticOverlay();
                else if (key == SDLK_r) renderer.exportProfileReport("profile_report.txt");
                else if (key == SDLK_o) renderer.getAdaptiveResolution().setEnabled(!renderer.getAdaptiveResolution().isEnabled());
                else if (key == SDLK_F3 && !journal.isOpen()) ghostManager.toggleDebugOverlay();
                else if (key == SDLK_F4 && !journal.isOpen()) { ghostManager.cycleForcedGhostType(world, &emfReader, &irThermometer); resetInvestigationJournal(); }
                else if (key == SDLK_F5 && !journal.isOpen()) { ghostManager.cycleForcedRoom(world, &emfReader, &irThermometer); resetInvestigationJournal(); }
                else if (key == SDLK_F6 && !journal.isOpen()) ghostManager.triggerDebugSurge();
                else if (key == SDLK_F7 && !journal.isOpen()) { ghostManager.clearDeveloperOverrides(world, &emfReader, &irThermometer); resetInvestigationJournal(); }
#endif
                else if (!pauseSystem.isPaused() && !journal.isOpen()) {
                    if (key == SDLK_g) interaction.cycleGadget(emfReader, irThermometer);
                    else if (key == SDLK_1) interaction.selectGadget(GadgetType::EMFReader, emfReader, irThermometer);
                    else if (key == SDLK_2) interaction.selectGadget(GadgetType::IRThermometer, emfReader, irThermometer);
                    else if (key == SDLK_3) interaction.selectGadget(GadgetType::UVFlashlight, emfReader, irThermometer);
                    else if (key == SDLK_4) interaction.selectGadget(GadgetType::DOTSProjector, emfReader, irThermometer);
                    else if (key == SDLK_u && interaction.isUVFlashlightEquipped()) uvFlashlight.togglePower();
                    else if (key == SDLK_l) mainFlashlightEnabled = !mainFlashlightEnabled;
                    else if (key == SDLK_b && interaction.isDOTSProjectorEquipped()) dotsProjector.placeOrPack(player, ghostManager.getActiveGhost().investigationSeed, &world.getGeometry(), &world.getDynamicTransforms());
                    else if (key == SDLK_n && interaction.isDOTSProjectorEquipped()) dotsProjector.togglePower();
                    else if (key == SDLK_e) world.interactWithTarget();
                    else if (key == SDLK_SPACE || key == SDLK_f) {
                        if (interaction.isIRThermometerEquipped()) irThermometer.triggerMeasurement(player, world.getGeometry(), world.getConfig(), &world.getSpatialGrid());
                    }
                }
            }

            if (event.type == SDL_MOUSEBUTTONDOWN && event.button.button == SDL_BUTTON_LEFT && journal.isOpen()) {
                int ww=1,wh=1; SDL_GetWindowSize(window,&ww,&wh);
                const float sx=static_cast<float>(width)/static_cast<float>(std::max(1,ww));
                const float sy=static_cast<float>(height)/static_cast<float>(std::max(1,wh));
                journal.handleTap(event.button.x*sx,event.button.y*sy,investigation,ghostManager.getActiveGhost().profile.type);
            } else if (event.type == SDL_MOUSEBUTTONDOWN && !pauseSystem.isPaused() && !journal.isOpen()) {
                if(event.button.button==SDL_BUTTON_LEFT){
                    int ww=1,wh=1; SDL_GetWindowSize(window,&ww,&wh);
                    const float sx=static_cast<float>(width)/static_cast<float>(std::max(1,ww));
                    const float sy=static_cast<float>(height)/static_cast<float>(std::max(1,wh));
                    const float mx=event.button.x*sx,my=event.button.y*sy,scale=static_cast<float>(height)/720.0f;
                    TouchRect journalButton(520.0f*scale,24.0f*scale,690.0f*scale,78.0f*scale);
                    if(journalButton.contains(mx,my)){journal.toggle();touch.cancelGameplayTouches(player,irThermometer);}
                    else if(interaction.isIRThermometerEquipped()){
                        irThermometer.triggerMeasurement(player,world.getGeometry(),world.getConfig(),&world.getSpatialGrid());
                        irThermometer.setTriggerHeld(true);
                    }
                }
            } else if (event.type == SDL_MOUSEBUTTONUP) {
                if (event.button.button == SDL_BUTTON_LEFT) {
                    irThermometer.setTriggerHeld(false);
                }
            }

            if (event.type == SDL_FINGERDOWN ||
                event.type == SDL_FINGERMOTION ||
                event.type == SDL_FINGERUP) {
                if (journal.isOpen()) {
                    if (event.type == SDL_FINGERDOWN) {
                        journal.handleTap(touch.toScreenX(event.tfinger.x), touch.toScreenY(event.tfinger.y),
                            investigation, ghostManager.getActiveGhost().profile.type);
                    }
                    continue;
                }
                bool consumedByFavouriteRoomButton = false;
                bool consumedByUVPowerButton = false;
                bool consumedByDOTSButton = false;
                if (event.type == SDL_FINGERDOWN && pauseSystem.isGameplay()) {
                    const float jx=touch.toScreenX(event.tfinger.x), jy=touch.toScreenY(event.tfinger.y);
                    TouchRect journalButton(520.0f*(touch.screenHeight/720.0f), 24.0f*(touch.screenHeight/720.0f),
                                            690.0f*(touch.screenHeight/720.0f), 78.0f*(touch.screenHeight/720.0f));
                    if (journalButton.contains(jx,jy)) {
                        journal.toggle(); touch.cancelGameplayTouches(player,irThermometer); continue;
                    }
                }
                if (pauseSystem.isGameplay()) {
                    if (event.type == SDL_FINGERDOWN) {
                        const float fx=touch.toScreenX(event.tfinger.x), fy=touch.toScreenY(event.tfinger.y);
                        if (touch.flashlightBtn.contains(fx,fy)) {
                            mainFlashlightEnabled=!mainFlashlightEnabled;
                            flashlightTouchCaptured=true;flashlightTouchFinger=event.tfinger.fingerId;
                        }
                    } else if (flashlightTouchCaptured && event.tfinger.fingerId==flashlightTouchFinger) {
                        if(event.type==SDL_FINGERUP)flashlightTouchCaptured=false;
                    }
                }
                if (interaction.isDOTSProjectorEquipped() && pauseSystem.isGameplay()) {
                    if (event.type == SDL_FINGERDOWN) {
                        const float px=touch.toScreenX(event.tfinger.x), py=touch.toScreenY(event.tfinger.y);
                        if (dotsProjector.isDeployed() && touch.dotsPickupBtn.contains(px,py)) {
                            dotsProjector.pickUp();dotsPickupTouchCaptured=true;dotsPickupTouchFinger=event.tfinger.fingerId;
                            consumedByDOTSButton=true;
                        } else if (touch.measureBtn.contains(px,py)) {
                            if (!dotsProjector.isDeployed()) dotsProjector.placeOrPack(player, ghostManager.getActiveGhost().investigationSeed, &world.getGeometry(), &world.getDynamicTransforms());
                            else dotsProjector.togglePower();
                            dotsTouchCaptured=true;dotsTouchFinger=event.tfinger.fingerId;consumedByDOTSButton=true;
                        }
                    } else if (dotsPickupTouchCaptured && event.tfinger.fingerId==dotsPickupTouchFinger) {
                        consumedByDOTSButton=true;if(event.type==SDL_FINGERUP)dotsPickupTouchCaptured=false;
                    } else if (dotsTouchCaptured && event.tfinger.fingerId == dotsTouchFinger) {
                        consumedByDOTSButton=true;
                        if(event.type==SDL_FINGERUP)dotsTouchCaptured=false;
                    }
                }
                if (interaction.isUVFlashlightEquipped() && pauseSystem.isGameplay()) {
                    if (event.type == SDL_FINGERDOWN) {
                        const float ux = touch.toScreenX(event.tfinger.x);
                        const float uy = touch.toScreenY(event.tfinger.y);
                        if (touch.measureBtn.contains(ux, uy)) {
                            uvFlashlight.togglePower();
                            uvTouchCaptured = true;
                            uvTouchFinger = event.tfinger.fingerId;
                            consumedByUVPowerButton = true;
                        }
                    } else if (uvTouchCaptured && event.tfinger.fingerId == uvTouchFinger) {
                        consumedByUVPowerButton = true;
                        if (event.type == SDL_FINGERUP) uvTouchCaptured = false;
                    }
                }
#ifdef DEBUG
                if (event.type == SDL_FINGERDOWN && pauseSystem.isGameplay()) {
                    const float touchX = touch.toScreenX(event.tfinger.x);
                    const float touchY = touch.toScreenY(event.tfinger.y);
                    if (touch.favouriteRoomBtn.contains(touchX, touchY)) {
                        ghostManager.toggleDebugOverlay();
                        consumedByFavouriteRoomButton = true;
                    }
                }
#endif
                if (flashlightTouchCaptured) consumedByDOTSButton = true;
                if (!consumedByFavouriteRoomButton && !consumedByUVPowerButton && !consumedByDOTSButton) {
                    touch.handle(event, player, interaction, emfReader, irThermometer, world, pauseSystem, renderer);
                }
            }

            if (event.type == SDL_WINDOWEVENT &&
                event.window.event == SDL_WINDOWEVENT_SIZE_CHANGED) {
                SDL_GL_GetDrawableSize(window, &width, &height);
                touch.updateLayout(width, height);
                journal.updateLayout(static_cast<float>(width), static_cast<float>(height));
            }
        }

        Uint64 current = SDL_GetPerformanceCounter();
        float dt = static_cast<float>((current - previous) / frequency);
        previous = current;

        if (pauseSystem.consumeJustResumed()) {
            dt = 0.0f;
        }
        if (dt > 0.05f) dt = 0.05f;
        if (dt < 0.0f) dt = 0.0f;

        bool isPaused = pauseSystem.isPaused();

        if (frontEndScreen == 3 && !isPaused && !journal.isOpen()) {
            uint64_t tPhys = renderer.getProfiler().nowTicks();
            player.update(dt);
            renderer.getProfiler().timings().physicsMs = renderer.getProfiler().ticksToMs(tPhys, renderer.getProfiler().nowTicks());

            uint64_t tCol = renderer.getProfiler().nowTicks();
            world.resolvePlayerCollision(player.position, world.getConfig().playerRadius);
            renderer.getProfiler().counters().collisionQueries = world.getLastCollisionQueryCount();
            renderer.getProfiler().timings().collisionMs = renderer.getProfiler().ticksToMs(tCol, renderer.getProfiler().nowTicks());

            uint64_t tLogic = renderer.getProfiler().nowTicks();
            ghostManager.update(dt, player, &irThermometer);
            uvFlashlight.update(dt, player, interaction.isUVFlashlightEquipped(), &world.getGeometry());
            dotsProjector.update(dt, player, ghostManager, interaction.isDOTSProjectorEquipped());
            world.update(dt, player);
            if (interaction.isEMFEquipped()) {
                emfReader.update(dt, player);
            } else {
                irThermometer.update(dt, player, world.getGeometry(), world.getConfig(), &world.getSpatialGrid());
            }
            investigation.update(dt, emfReader, irThermometer, uvFlashlight, dotsProjector, interaction.isEMFEquipped(), &ghostManager, player.position);
            renderer.getProfiler().timings().gameLogicMs = renderer.getProfiler().ticksToMs(tLogic, renderer.getProfiler().nowTicks());
        }

        renderer.update(dt, (isPaused || journal.isOpen()), player, world.getElectricitySystem(),
                        interaction.isUVFlashlightEquipped(), uvFlashlight.isOn(), mainFlashlightEnabled);

        renderer.beginFrame(width, height, dt, (frontEndScreen != 3 || isPaused || journal.isOpen()));
        if (frontEndScreen != 3) {
            renderer.renderFrontEnd(frontEndScreen, width, height);
        } else {
            WorldRenderData sceneData = world.getRenderData();
            renderer.renderWorldPass(sceneData, player, &uvFlashlight, &dotsProjector);
            renderer.renderPlayerGadgets(player, interaction, emfReader, irThermometer, uvFlashlight, dotsProjector);
            renderer.renderUI(touch, interaction, emfReader, irThermometer, uvFlashlight, world.getInteractionSystem().getTarget(), pauseSystem, &ghostManager, &journal, &investigation, &dotsProjector, mainFlashlightEnabled);
        }
        renderer.endFrame();

        SDL_GL_SwapWindow(window);
        fpsLogger.recordFrame();
    }

    // 10. Clean up all resources & write final average FPS log
    fpsLogger.endSessionAndWrite();
    uvFlashlight.shutdown();
    dotsProjector.shutdown();
    irThermometer.shutdown();
    emfReader.shutdown();
    world.destroy();
    renderer.shutdown();
    SDL_GL_DeleteContext(context);
    SDL_DestroyWindow(window);
    SDL_Quit();

    return 0;
}
