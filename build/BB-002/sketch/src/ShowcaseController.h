#line 1 "/home/deepdevjose/Downloads/BeetleBot_IoT_Fleet/src/ShowcaseController.h"
#pragma once

#include "RoutineController.h"
#include "MatrixController.h"
#include "ShowcaseFrames.h"
#include "RadarServoController.h"

class ShowcaseController {
public:
    ShowcaseController(MotorController &motors, RoutineController &routines, MatrixController &matrix,
                       LightingController &lights, RadarServoController &head)
        : motors_(motors), routines_(routines), matrix_(matrix), lights_(lights), head_(head) {}

    void start(uint8_t scene, uint32_t now, bool group) {
        cancel(now);
        if (scene < 1 || scene > 6) return;
        scene_ = scene;
        group_ = group;
        active_ = true;
        startedMs_ = now;
        lastFrame_ = UINT32_MAX;
        lastNote_ = UINT32_MAX;
        if (scene <= 3) routines_.start(scene, now, false);
        Serial.printf("[SHOW] Scene %u started.\n", scene);
        update(now);
    }

    void cancel(uint32_t now) {
        if (!active_) return;
        active_ = false;
        routines_.cancel();
        setSoloTurn(RoutineMotion::STOP, now);
        lights_.silence();
        head_.center();
        matrix_.endShowcase(now);
    }

    bool isActive() const { return active_; }

    uint32_t durationMs() const {
        using namespace ShowcaseTuning;
        switch (scene_) {
            case 1: return 4000;
            case 2: return 4480;
            case 3: return 7680;
            case 4: return (SIGNATURE_SCROLL_TICKS + FLEET_WAVE_TICKS) * FRAME_MS;
            case 5: return RadarScan::SWEEP_MS + 4000;
            case 6: return (LAB_FINALE_TICK + FLEET_WAVE_TICKS) * FRAME_MS;
            default: return 0;
        }
    }

    void update(uint32_t now) {
        if (!active_) return;
        const uint32_t elapsed = now - startedMs_;
        if (elapsed >= durationMs()) {
            cancel(now);
            Serial.println("[SHOW] Complete; restored saved identity.");
            return;
        }

        const uint32_t frame = elapsed / ShowcaseTuning::FRAME_MS;
        if (scene_ == 5) head_.setRelativeDegrees(RadarScan::relativeDegrees(elapsed, head_.limitDegrees()));
        if (scene_ == 6) updateFactoryMotion(frame, now);

        if (frame != lastFrame_) {
            uint8_t pixels[8];
            ShowcaseFrames::render(scene_, matrix_.currentSymbol(), frame, pixels,
                group_, head_.commandedRelativeDegrees());
            matrix_.showTemporaryFrame(pixels);
            if (scene_ >= 4) {
                playSceneFrame(frame, now);
            } else {
                static const uint8_t palette[3][3] = {{0,160,190}, {100,40,190}, {180,30,100}};
                const uint8_t *color = palette[scene_ - 1];
                lights_.showChase(frame / 2, color[0], color[1], color[2]);
            }
            lastFrame_ = frame;
        }

        if (scene_ >= 4) return;
        const uint32_t note = elapsed / ShowcaseTuning::NOTE_MS;
        if (note != lastNote_) {
            static const uint16_t motifs[3][8] = {
                {523,659,784,0,784,659,1047,0},
                {523,0,784,0,1047,784,659,0},
                {523,784,659,880,784,1047,880,0}
            };
            const uint16_t hz = motifs[scene_ - 1][note % 8];
            if (hz) lights_.beep(hz, 130, now);
            else lights_.silence();
            lastNote_ = note;
        }
    }

private:
    MotorController &motors_;
    RoutineController &routines_;
    MatrixController &matrix_;
    LightingController &lights_;
    RadarServoController &head_;
    bool active_ = false;
    bool group_ = false;
    RoutineMotion soloTurn_ = RoutineMotion::STOP;
    uint8_t scene_ = 0;
    uint32_t startedMs_ = 0;
    uint32_t lastFrame_ = 0;
    uint32_t lastNote_ = 0;
    static constexpr uint16_t FLEET_NOTES[4] = {523, 659, 784, 1047};

    void setSoloTurn(RoutineMotion motion, uint32_t now) {
        if (motion == soloTurn_) return;
        soloTurn_ = motion;
        switch (motion) {
            case RoutineMotion::LEFT: motors_.turnLeftSmooth(now); break;
            case RoutineMotion::RIGHT: motors_.turnRightSmooth(now); break;
            default: motors_.stop(); break;
        }
    }

    void updateFactoryMotion(uint32_t frame, uint32_t now) {
        using namespace ShowcaseTuning;
        if (group_) {
            const int lean = ROBOT_ID % 2 == 1 ? -20 : 20;
            head_.setRelativeDegrees(inWaveBeat(frame, true) ? lean : 0);
            return;
        }

        // Absolute windows prevent a slow loop from replaying missed moves.
        if (frame >= 6 && frame < 10) setSoloTurn(RoutineMotion::LEFT, now);
        else if (frame >= 16 && frame < 20) setSoloTurn(RoutineMotion::RIGHT, now);
        else setSoloTurn(RoutineMotion::STOP, now);
    }

    void showSymbolColor(Symbol symbol, uint32_t frame) {
        static const uint8_t colors[4][3] = {
            {0,170,210}, {30,200,95}, {230,135,0}, {230,20,80}
        };
        const uint8_t *color = colors[static_cast<uint8_t>(symbol)];
        lights_.showChase(frame / 2, color[0], color[1], color[2]);
    }

    void playFleetWave(uint32_t frame, uint32_t now) {
        using namespace ShowcaseTuning;
        if (!group_ || inWaveBeat(frame, group_)) {
            const Symbol symbol = group_ ? ROBOT_ROLE : matrix_.currentSymbol();
            showSymbolColor(symbol, frame);
        } else if (frame >= 4 * FLEET_BEAT_TICKS) {
            lights_.setColor(0, 145, 190);
        } else {
            lights_.setColor(0, 8, 20);
        }
        if (frame == waveOffset(group_)) lights_.beep(FLEET_NOTES[ROBOT_ID - 1], 200, now);
    }

    void playSceneFrame(uint32_t frame, uint32_t now) {
        using namespace ShowcaseTuning;
        // One lead buzzer for shared cues; the other buzzers answer in ID order.
        const bool lead = !group_ || ROBOT_ID == 1;
        switch (scene_) {
            case 4: {
                if (frame >= SIGNATURE_SCROLL_TICKS) {
                    playFleetWave(frame - SIGNATURE_SCROLL_TICKS, now);
                    break;
                }
                const uint8_t glyph = frame / SYMBOL_TICKS;
                const uint8_t phase = frame % SYMBOL_TICKS;
                showSymbolColor(static_cast<Symbol>(glyph), frame);
                static const uint16_t notes[4] = {659, 784, 988, 1175};
                if (lead && (phase == 8 || (glyph == 3 && phase == 14)))
                    lights_.beep(notes[glyph], 140, now);
                break;
            }
            case 5:
                if (frame < RADAR_SCAN_TICKS) {
                    const int angle = head_.commandedRelativeDegrees();
                    lights_.showChase((angle + 45) / 23, 0, 200, 45);
                    if (lead && frame % 10 == 0)
                        lights_.beep(1100 + (angle + 45) * 6, 65, now);
                } else if (frame < RADAR_SCAN_TICKS + RADAR_LOCK_TICKS) {
                    const uint32_t lockFrame = frame - RADAR_SCAN_TICKS;
                    lights_.setColor(lockFrame % 4 < 2 ? 190 : 35, 80, 0);
                    if (lead && lockFrame % 4 == 0)
                        lights_.beep(1319 + lockFrame * 40, 100, now);
                } else {
                    lights_.showChase(frame / 2, 40, 110, 210);
                    const uint32_t faceFrame = frame - RADAR_SCAN_TICKS - RADAR_LOCK_TICKS;
                    if (lead && (faceFrame == 0 || faceFrame == 4))
                        lights_.beep(faceFrame == 0 ? 784 : 1047, 130, now);
                }
                break;
            case 6:
                if (frame < LAB_INTRO_TICKS) {
                    const bool cue = group_ ? inWaveBeat(frame, true) : frame % 4 < 2;
                    lights_.showChase(frame, cue ? 230 : 70, cue ? 120 : 30, 0);
                    if (group_ && frame == waveOffset(true))
                        lights_.beep(FLEET_NOTES[ROBOT_ID - 1], 140, now);
                    if (lead && (frame == 10 || frame == 17 || frame == 27))
                        lights_.beep(frame == 27 ? 1047 : 659, 65, now);
                } else if (frame < LAB_FINALE_TICK) {
                    const uint32_t column = frame - LAB_INTRO_TICKS;
                    lights_.showChase(column / 2, 20, 120, 210);
                    static const uint16_t titleNotes[3] = {523, 659, 784};
                    if (lead && column % 48 < 9 && column % 3 == 0)
                        lights_.beep(titleNotes[(column % 48) / 3], 120, now);
                } else {
                    playFleetWave(frame - LAB_FINALE_TICK, now);
                }
                break;
        }
    }
};
