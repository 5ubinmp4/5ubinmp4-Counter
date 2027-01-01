#pragma once

#include <Geode/Geode.hpp>
#include <cstdint>
#include <string>
#include <vector>

enum class CounterMode {
    Live,
    Recording,
    AutoCounting,
    Replaying
};

struct InputEvent {
    int64_t frame = 0;
    bool down = true;
    int button = 1;
    bool isPlayer1 = true;

    // Counted frame window results (at 240 TPS)
    bool counted = false;
    int earliestDelta = 0; // <= 0
    int latestDelta = 0;   // >= 0
    int windowFrames = 0;  // latestDelta - earliestDelta + 1
};

struct TierCounts {
    int fp240 = 0; // 1f at 240 TPS
    int fp120 = 0; // 2f at 240 TPS
    int fp60 = 0;  // 3-4f at 240 TPS
    int totalCounted = 0;
    int totalClicks = 0;
};

struct LastWindowInfo {
    bool valid = false;
    int windowFrames = 0;
    double equivFps = 0.0;
    std::string label;
    int tier = 0; // 3 = 240fps, 2 = 120fps, 1 = 60fps, 0 = normal
    int64_t triggerFrame = 0;
};

class CounterEngine {
public:
    static CounterEngine& get();

    void onLevelInit(PlayLayer* pl);
    void onLevelReset(PlayLayer* pl);
    void onLevelQuit();
    void onLevelComplete(PlayLayer* pl);
    void onPlayerDeath(PlayLayer* pl);

    void onPhysicsStep(GJBaseGameLayer* layer);
    void onHandleButton(GJBaseGameLayer* layer, bool down, int button, bool isPlayer1);

    // Controls from Pause Menu
    void startRecording();
    void stopRecording();
    bool startAutoCount(PlayLayer* pl);
    void stopAutoCount();
    bool startReplay(PlayLayer* pl);
    void stopReplay();
    void clearRecordedData();

    CounterMode getMode() const { return m_mode; }
    int64_t getCurrentFrame() const { return m_currentFrame; }
    const TierCounts& getCounts() const { return m_counts; }
    const LastWindowInfo& getLastWindow() const { return m_lastWindow; }
    size_t getRecordedCount() const { return m_inputs.size(); }
    bool hasCountedWindows() const;
    bool isInjectingInput() const { return m_injectingInput; }

    std::string getStatusText() const;

    void saveCountsForLevel();
    bool loadCountsForLevel(int levelId);

private:
    CounterEngine() = default;

    void classifyAndRecordWindow(int windowFrames, int64_t atFrame);
    void advanceAutoCountTest(PlayLayer* pl, bool survived);
    void selectNextAutoCountTarget(PlayLayer* pl);
    void finishAutoCount(PlayLayer* pl);
    int64_t getShiftedFrameForIndex(size_t idx) const;
    void playWindowDing(int tier);

    CounterMode m_mode = CounterMode::Live;
    int m_levelId = 0;
    std::string m_levelName;

    int64_t m_currentFrame = 0;
    bool m_injectingInput = false;
    bool m_levelFinished = false;

    // Live mode hold tracking
    int64_t m_p1PressFrame = -1;
    int64_t m_p2PressFrame = -1;

    // Recorded macro + window data
    std::vector<InputEvent> m_inputs;
    size_t m_replayCursor = 0;

    // Auto-count state machine
    size_t m_acIndex = 0;
    int m_acDelta = 0;
    bool m_acTestingEarlier = true;
    int m_acEarliestSafe = 0;
    int m_acLatestSafe = 0;
    int64_t m_acTargetSurviveFrame = 0;
    bool m_acPendingReset = false;

    TierCounts m_counts;
    LastWindowInfo m_lastWindow;
};
