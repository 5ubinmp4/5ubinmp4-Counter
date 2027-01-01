#pragma once

#include <Geode/Geode.hpp>
#include <array>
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
    int64_t frame = 0; // Stored in 240Hz physics ticks
    bool down = true;
    int button = 1;
    bool isPlayer1 = true;

    bool counted = false;
    int earliestDelta = 0; // In active TPS steps (60 or 240)
    int latestDelta = 0;
    int windowFrames = 0;  // Window in active TPS steps
};

struct FrameFixPoint {
    int64_t frame = 0;
    float p1x = 0.0f;
    float p1y = 0.0f;
    float p1rot = 0.0f;
    double p1yVel = 0.0;
    bool hasP2 = false;
    float p2x = 0.0f;
    float p2y = 0.0f;
    float p2rot = 0.0f;
    double p2yVel = 0.0;
};

struct WindowSample {
    double timeSec = 0.0;
    int windowFrames = 1;
    double rateHz = 60.0;
};

struct TierCounts {
    std::array<int, 10> buckets{};
    int totalCounted = 0;
    int totalClicks = 0;
};

struct LastWindowInfo {
    bool valid = false;
    int windowFrames = 0;
    std::string label;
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

    void onPhysicsStep(GJBaseGameLayer* layer, bool isHalfTick, bool isLastTick);
    void onHandleButton(GJBaseGameLayer* layer, bool down, int button, bool isPlayer1);

    void startRecording();
    void stopRecording();
    bool startAutoCount(PlayLayer* pl);
    void stopAutoCount();
    bool startReplay(PlayLayer* pl);
    void stopReplay();
    void clearRecordedData();

    CounterMode getMode() const { return m_mode; }
    int64_t getCurrentFrame() const;
    const TierCounts& getCounts() const { return m_counts; }
    const LastWindowInfo& getLastWindow() const { return m_lastWindow; }
    double getRawPrecision() const { return m_rawPrecision; }
    size_t getRecordedCount() const { return m_inputs.size(); }
    bool hasCountedWindows() const;
    bool isInjectingInput() const { return m_injectingInput; }
    bool is60TpsMode() const;

    std::string getStatusText() const;

    void saveCountsForLevel();
    bool loadCountsForLevel(int levelId);

private:
    CounterEngine() = default;

    int getStepTicks() const { return is60TpsMode() ? 4 : 1; }
    double getActiveRateHz() const { return is60TpsMode() ? 60.0 : 240.0; }

    static double expectedTimeForPrecision(const std::vector<WindowSample>& samples, double L);
    static double computeRawPrecision(const std::vector<WindowSample>& samples);

    void captureFrameFix(PlayLayer* pl);
    void applyFrameFixUpTo(PlayLayer* pl, int64_t limitFrame);

    void classifyAndRecordWindow(int windowFrames, int64_t atTick);
    void advanceAutoCountTest(PlayLayer* pl, bool survived);
    void selectNextAutoCountTarget(PlayLayer* pl);
    void finishAutoCount(PlayLayer* pl);
    int64_t getShiftedTickForIndex(size_t idx) const;
    void playWindowDing(int windowFrames);

    CounterMode m_mode = CounterMode::Live;
    int m_levelId = 0;
    std::string m_levelName;

    int64_t m_currentTick = 0; // Always full 240Hz physics ticks
    bool m_injectingInput = false;
    bool m_levelFinished = false;

    int64_t m_p1PressTick = -1;
    int64_t m_p2PressTick = -1;

    std::vector<InputEvent> m_inputs;
    std::vector<FrameFixPoint> m_frameFixes;
    size_t m_replayCursor = 0;
    size_t m_fixCursor = 0;

    size_t m_acIndex = 0;
    int m_acDelta = 0; // In active TPS steps
    bool m_acTestingEarlier = true;
    int m_acEarliestSafe = 0;
    int m_acLatestSafe = 0;
    int64_t m_acTargetSurviveTick = 0;
    bool m_acPendingReset = false;

    TierCounts m_counts;
    LastWindowInfo m_lastWindow;
    std::vector<WindowSample> m_samples;
    double m_rawPrecision = 0.0;
};
