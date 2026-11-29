#pragma once

enum class GameMenuState {
    Gameplay = 0,
    Paused = 1,
    Settings = 2
};

class PauseSystem {
private:
    GameMenuState state = GameMenuState::Gameplay;
    bool justResumed = false;

public:
    GameMenuState getState() const { return state; }
    bool isGameplay() const { return state == GameMenuState::Gameplay; }
    bool isPaused() const { return state != GameMenuState::Gameplay; }
    bool isPauseMenuOpen() const { return state == GameMenuState::Paused; }
    bool isSettingsMenuOpen() const { return state == GameMenuState::Settings; }

    void pauseGame() {
        if (state == GameMenuState::Gameplay) {
            state = GameMenuState::Paused;
        }
    }

    void openSettings() {
        if (state == GameMenuState::Paused) {
            state = GameMenuState::Settings;
        }
    }

    void closeSettingsToPauseMenu() {
        if (state == GameMenuState::Settings) {
            state = GameMenuState::Paused;
        }
    }

    void resumeGame() {
        if (state != GameMenuState::Gameplay) {
            state = GameMenuState::Gameplay;
            justResumed = true;
        }
    }

    void togglePauseFromKey() {
        if (state == GameMenuState::Gameplay) {
            pauseGame();
        } else if (state == GameMenuState::Settings) {
            closeSettingsToPauseMenu();
        } else {
            resumeGame();
        }
    }

    // Consumes the resume flag so main loop resets delta time cleanly without movement/door skips
    bool consumeJustResumed() {
        if (justResumed) {
            justResumed = false;
            return true;
        }
        return false;
    }
};
