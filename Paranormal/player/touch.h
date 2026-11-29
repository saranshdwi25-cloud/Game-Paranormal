#pragma once
#include <SDL2/SDL.h>
#include <cmath>
#include "controller.h"
#include "../graphics/responsive_layout.h"
#include "interaction.h"
#include "../Core/pause_system.h"
#include "../graphics/graphics_config.h"
#include "../hunting_gadgets/emf_metre/emf.h"
#include "../hunting_gadgets/ir_thermometer/ir_thermometer.h"
#include "../World/21st_street/21st_street.h"

struct TouchRect {
    float x0, y0, x1, y1;
    TouchRect() : x0(0.0f), y0(0.0f), x1(0.0f), y1(0.0f) {}
    TouchRect(float ax0, float ay0, float ax1, float ay1)
        : x0(ax0), y0(ay0), x1(ax1), y1(ay1) {}
    bool contains(float x, float y) const {
        return x >= x0 && x <= x1 && y >= y0 && y <= y1;
    }
};

class TouchInput {
public:
    float screenWidth = 1600.0f;
    float screenHeight = 720.0f;

    float joystickX = 210.0f;
    float joystickY = 515.0f;
    float joystickRadius = 135.0f;

    TouchRect pauseBtn;
    TouchRect favouriteRoomBtn; // Mobile debug toggle for the assigned Favourite Room
    TouchRect actionBtn;    // Bottom-right gadget cycle button: [ EMF ] <-> [ TEMP ]
    TouchRect measureBtn;   // Gadget contextual action: scan / place / power
    TouchRect dotsPickupBtn; // Secondary DOTS action: pick up deployed projector
    TouchRect flashlightBtn; // Main white flashlight power toggle
    TouchRect interactBtn;  // World interaction button: Doors / Switches / Breakers

    TouchRect pausePanel;
    TouchRect resumeBtn;
    TouchRect settingsBtn;

    TouchRect settingsPanel;
    TouchRect presetBtns[4];
    TouchRect settingsBackBtn;

    float knobX = 0.0f;
    float knobY = 0.0f;

    bool joystickActive = false;
    bool lookActive = false;
    bool actionPressed = false;
    bool favouriteRoomPressed = false;
    bool measurePressed = false;
    bool interactPressed = false;
    int pressedMenuButtonId = -1;

    SDL_FingerID joystickFinger = 0;
    SDL_FingerID lookFinger = 0;
    SDL_FingerID actionFinger = 0;
    SDL_FingerID measureFinger = 0;
    SDL_FingerID interactFinger = 0;

    float lastLookX = 0.0f;
    float lastLookY = 0.0f;

    void cancelGameplayTouches(FirstPersonController& player, IRThermometer& irTherm) {
        joystickActive = false;
        lookActive = false;
        actionPressed = false;
        measurePressed = false;
        interactPressed = false;
        knobX = 0.0f;
        knobY = 0.0f;
        player.setMovement(0.0f, 0.0f);
        irTherm.setTriggerHeld(false);
    }

    void updateLayout(int drawableWidth, int drawableHeight) {
        if (drawableWidth > 0 && drawableHeight > 0) {
            screenWidth = static_cast<float>(drawableWidth);
            screenHeight = static_cast<float>(drawableHeight);
        }

        ResponsiveLayout responsive;
        responsive.update(screenWidth, screenHeight);
        float scale = responsive.scale();
        joystickRadius = 135.0f * scale;
        joystickX = 210.0f * scale;
        joystickY = screenHeight - (205.0f * scale);

        // Top-right PAUSE button
        float pauseW = 168.0f * scale;
        float pauseH = 54.0f * scale;
        pauseBtn.x1 = screenWidth - 36.0f * scale;
        pauseBtn.x0 = pauseBtn.x1 - pauseW;
        pauseBtn.y0 = 28.0f * scale;
        pauseBtn.y1 = pauseBtn.y0 + pauseH;

        // Favourite Room debug toggle, directly below Pause (top-right).
        float favW = 210.0f * scale;
        float favH = 54.0f * scale;
        favouriteRoomBtn.x1 = pauseBtn.x1;
        favouriteRoomBtn.x0 = favouriteRoomBtn.x1 - favW;
        favouriteRoomBtn.y0 = pauseBtn.y1 + 10.0f * scale;
        favouriteRoomBtn.y1 = favouriteRoomBtn.y0 + favH;

        // Bottom-right Gadget Cycle Button ([ EMF ] / [ TEMP ])
        float btnWidth = 225.0f * scale;
        float btnHeight = 104.0f * scale;
        float marginRight = 48.0f * scale;
        float marginBottom = 52.0f * scale;

        actionBtn.x1 = screenWidth - marginRight;
        actionBtn.x0 = actionBtn.x1 - btnWidth;
        actionBtn.y1 = screenHeight - marginBottom;
        actionBtn.y0 = actionBtn.y1 - btnHeight;

        // IR Thermometer Measurement Trigger Button ([ SCAN ]) positioned directly above cycle button
        float measWidth = 225.0f * scale;
        float measHeight = 96.0f * scale;
        measureBtn.x1 = actionBtn.x1;
        measureBtn.x0 = measureBtn.x1 - measWidth;
        measureBtn.y1 = actionBtn.y0 - (16.0f * scale);
        measureBtn.y0 = measureBtn.y1 - measHeight;
        const float midMeasure=(measureBtn.x0+measureBtn.x1)*0.5f;
        dotsPickupBtn=TouchRect(measureBtn.x0,measureBtn.y0,midMeasure-5.0f*scale,measureBtn.y1);
        // Main flashlight toggle is a compact control above the contextual gadget action.
        flashlightBtn=TouchRect(measureBtn.x0,measureBtn.y0-68.0f*scale,measureBtn.x1,measureBtn.y0-8.0f*scale);

        // Contextual World Interaction Button positioned to the left of the right-hand gadget column
        float interactWidth = 275.0f * scale;
        float interactHeight = 104.0f * scale;
        interactBtn.x1 = actionBtn.x0 - (20.0f * scale);
        interactBtn.x0 = interactBtn.x1 - interactWidth;
        interactBtn.y1 = actionBtn.y1;
        interactBtn.y0 = interactBtn.y1 - interactHeight;

        // Pause Menu Panel
        float midX = screenWidth * 0.5f;
        float midY = screenHeight * 0.5f;
        float pHalfW = 240.0f * scale;
        float pHalfH = 185.0f * scale;
        pausePanel = TouchRect(midX - pHalfW, midY - pHalfH, midX + pHalfW, midY + pHalfH);

        float menuBtnHalfW = 185.0f * scale;
        float menuBtnH = 68.0f * scale;
        resumeBtn = TouchRect(midX - menuBtnHalfW, midY - 48.0f * scale, midX + menuBtnHalfW, midY - 48.0f * scale + menuBtnH);
        settingsBtn = TouchRect(midX - menuBtnHalfW, midY + 42.0f * scale, midX + menuBtnHalfW, midY + 42.0f * scale + menuBtnH);

        // Graphics Settings Panel
        float sHalfW = std::min(430.0f * scale, screenWidth * 0.45f);
        float sHalfH = 215.0f * scale;
        settingsPanel = TouchRect(midX - sHalfW, midY - sHalfH, midX + sHalfW, midY + sHalfH);

        float innerMargin = 32.0f * scale;
        float gap = 16.0f * scale;
        float totalRowW = (sHalfW - innerMargin) * 2.0f;
        float cardW = (totalRowW - gap * 3.0f) * 0.25f;
        float cardY0 = midY - 56.0f * scale;
        float cardY1 = midY + 44.0f * scale;
        float startX = midX - sHalfW + innerMargin;

        for (int i = 0; i < 4; ++i) {
            float x0 = startX + static_cast<float>(i) * (cardW + gap);
            presetBtns[i] = TouchRect(x0, cardY0, x0 + cardW, cardY1);
        }

        float backHalfW = 165.0f * scale;
        settingsBackBtn = TouchRect(midX - backHalfW, midY + 86.0f * scale, midX + backHalfW, midY + 152.0f * scale);
    }

    float toScreenX(float normalizedX) const { return normalizedX * screenWidth; }
    float toScreenY(float normalizedY) const { return normalizedY * screenHeight; }

    bool isInsideJoystickZone(float x, float y) const {
        float dx = x - joystickX;
        float dy = y - joystickY;
        float activationRadius = joystickRadius * 1.45f;
        return (dx * dx + dy * dy) <= (activationRadius * activationRadius);
    }

    void updateStick(float x, float y, FirstPersonController& player) {
        float dx = x - joystickX;
        float dy = y - joystickY;
        float length = std::sqrt(dx * dx + dy * dy);

        if (length > joystickRadius && length > 0.0001f) {
            dx *= joystickRadius / length;
            dy *= joystickRadius / length;
        }

        knobX = dx;
        knobY = dy;
        player.setMovement(dx / joystickRadius, -dy / joystickRadius);
    }

    template <typename RendererT>
    void handle(
        const SDL_Event& e,
        FirstPersonController& player,
        Interaction& interaction,
        EMFReader& emf,
        IRThermometer& irTherm,
        TwentyFirstStreet& world,
        PauseSystem& pauseSystem,
        RendererT& renderer
    ) {
        if (e.type == SDL_FINGERUP) {
            pressedMenuButtonId = -1;
            if (joystickActive && e.tfinger.fingerId == joystickFinger) {
                joystickActive = false;
                knobX = 0.0f;
                knobY = 0.0f;
                player.setMovement(0.0f, 0.0f);
            }
            if (lookActive && e.tfinger.fingerId == lookFinger) {
                lookActive = false;
            }
            if (actionPressed && e.tfinger.fingerId == actionFinger) {
                actionPressed = false;
            }
            if (measurePressed && e.tfinger.fingerId == measureFinger) {
                measurePressed = false;
                irTherm.setTriggerHeld(false);
            }
            if (interactPressed && e.tfinger.fingerId == interactFinger) {
                interactPressed = false;
            }
            return;
        }

        float x = toScreenX(e.tfinger.x);
        float y = toScreenY(e.tfinger.y);

        // 1. Pause Menu touch routing
        if (pauseSystem.isPauseMenuOpen()) {
            if (e.type == SDL_FINGERDOWN) {
                if (resumeBtn.contains(x, y)) {
                    pressedMenuButtonId = 10;
                    pauseSystem.resumeGame();
                } else if (settingsBtn.contains(x, y)) {
                    pressedMenuButtonId = 11;
                    pauseSystem.openSettings();
                }
            }
            return;
        }

        // 2. Settings Menu touch routing
        if (pauseSystem.isSettingsMenuOpen()) {
            if (e.type == SDL_FINGERDOWN) {
                for (int i = 0; i < 4; ++i) {
                    if (presetBtns[i].contains(x, y)) {
                        pressedMenuButtonId = 20 + i;
                        renderer.setQualityPreset(static_cast<QualityPreset>(i));
                        return;
                    }
                }
                if (settingsBackBtn.contains(x, y)) {
                    pressedMenuButtonId = 29;
                    pauseSystem.closeSettingsToPauseMenu();
                }
            }
            return;
        }

        // 3. Active Gameplay Input Routing
        if (e.type == SDL_FINGERDOWN) {
            if (pauseBtn.contains(x, y)) {
                cancelGameplayTouches(player, irTherm);
                pauseSystem.pauseGame();
            } else if (interaction.isIRThermometerEquipped() && !measurePressed && measureBtn.contains(x, y)) {
                measurePressed = true;
                measureFinger = e.tfinger.fingerId;
                irTherm.triggerMeasurement(player, world.getGeometry(), world.getConfig(), &world.getSpatialGrid());
                irTherm.setTriggerHeld(true);
            } else if (!actionPressed && actionBtn.contains(x, y)) {
                actionPressed = true;
                actionFinger = e.tfinger.fingerId;
                measurePressed = false;
                irTherm.setTriggerHeld(false);
                interaction.cycleGadget(emf, irTherm);
            } else if (world.getInteractionSystem().getTarget().isValid() && !interactPressed && interactBtn.contains(x, y)) {
                interactPressed = true;
                interactFinger = e.tfinger.fingerId;
                world.interactWithTarget();
            } else if (!joystickActive && isInsideJoystickZone(x, y)) {
                joystickActive = true;
                joystickFinger = e.tfinger.fingerId;
                updateStick(x, y, player);
            } else if (!lookActive) {
                lookActive = true;
                lookFinger = e.tfinger.fingerId;
                lastLookX = x;
                lastLookY = y;
            }
        } else if (e.type == SDL_FINGERMOTION) {
            if (joystickActive && e.tfinger.fingerId == joystickFinger) {
                updateStick(x, y, player);
            } else if (lookActive && e.tfinger.fingerId == lookFinger) {
                float scale = 720.0f / (screenHeight > 1.0f ? screenHeight : 720.0f);
                float deltaX = (x - lastLookX) * scale;
                float deltaY = (y - lastLookY) * scale;
                lastLookX = x;
                lastLookY = y;

                if (std::fabs(deltaX) < 260.0f && std::fabs(deltaY) < 260.0f) {
                    player.rotateByPixels(deltaX, deltaY);
                }
            }
        }
    }
};
