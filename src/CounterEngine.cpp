#include "CounterEngine.hpp"
#include "CounterHUD.hpp"

#include <fmt/format.h>
#include <algorithm>
#include <cmath>
#include <sstream>

using namespace geode::prelude;

CounterEngine& CounterEngine::get() {
    static CounterEngine instance;
    return instance;
}

bool CounterEngine::is60TpsMode() const {
    return Mod::get()->getSettingValue<bool>("tps-60-mode");
}

int64_t CounterEngine::getCurrentFrame() const {
    return is60TpsMode() ? (m_currentTick / 4) : m_currentTick;
}

double CounterEngine::expectedTimeForPrecision(const std::vector<WindowSample>& samples, double L) {
    if (samples.empty()) return 0.0;
    constexpr double kRespawnSec = 0.5;
    constexpr double kInvSqrt2 = 0.7071067811865475244;

    double pReach = 1.0;
    double expectedTa = 0.0;
    for (const auto& s : samples) {
        double t_i = s.timeSec + kRespawnSec;
        double w_i = static_cast<double>(s.windowFrames) / s.rateHz;
        double sigma_i = 0.5 * w_i * L;
        double p_i = std::erf(sigma_i * kInvSqrt2);
        double q_i = 1.0 - p_i;
        expectedTa += t_i * pReach * q_i;
        pReach *= p_i;
    }
    double tLast = samples.back().timeSec + kRespawnSec;
    expectedTa += tLast * pReach;
    if (pReach <= 1e-300) return 1e300;
    return expectedTa / pReach;
}

double CounterEngine::computeRawPrecision(const std::vector<WindowSample>& samples) {
    if (samples.empty()) return 0.0;
    constexpr double kTarget24h = 86400.0;

    double lo = 0.01;
    double hi = 2000.0;
    while (expectedTimeForPrecision(samples, hi) > kTarget24h && hi < 1e8) {
        hi *= 2.0;
    }
    for (int i = 0; i < 42; ++i) {
        double mid = 0.5 * (lo + hi);
        if (expectedTimeForPrecision(samples, mid) > kTarget24h) {
            lo = mid;
        } else {
            hi = mid;
        }
    }
    return 0.5 * (lo + hi);
}

void CounterEngine::captureFrameFix(PlayLayer* pl) {
    if (!pl || !pl->m_player1) return;
    FrameFixPoint fp;
    fp.frame = m_currentTick;
    auto p1Pos = pl->m_player1->getPosition();
    fp.p1x = p1Pos.x;
    fp.p1y = p1Pos.y;
    fp.p1rot = pl->m_player1->getRotation();
    fp.p1yVel = pl->m_player1->m_yVelocity;

    if (pl->m_player2 && pl->m_gameState.m_isDualMode) {
        fp.hasP2 = true;
        auto p2Pos = pl->m_player2->getPosition();
        fp.p2x = p2Pos.x;
        fp.p2y = p2Pos.y;
        fp.p2rot = pl->m_player2->getRotation();
        fp.p2yVel = pl->m_player2->m_yVelocity;
    }
    m_frameFixes.push_back(fp);
}

void CounterEngine::applyFrameFixUpTo(PlayLayer* pl, int64_t limitFrame) {
    if (!pl || !pl->m_player1 || m_frameFixes.empty()) return;
    if (!Mod::get()->getSettingValue<bool>("frame-fix")) return;

    while (m_fixCursor < m_frameFixes.size() && m_frameFixes[m_fixCursor].frame < m_currentTick) {
        m_fixCursor++;
    }
    if (m_fixCursor < m_frameFixes.size()) {
        const auto& fp = m_frameFixes[m_fixCursor];
        if (fp.frame == m_currentTick && fp.frame < limitFrame) {
            pl->m_player1->setPosition({fp.p1x, fp.p1y});
            pl->m_player1->setRotation(fp.p1rot);
            pl->m_player1->m_yVelocity = fp.p1yVel;
            if (fp.hasP2 && pl->m_player2) {
                pl->m_player2->setPosition({fp.p2x, fp.p2y});
                pl->m_player2->setRotation(fp.p2rot);
                pl->m_player2->m_yVelocity = fp.p2yVel;
            }
            m_fixCursor++;
        }
    }
}

void CounterEngine::onLevelInit(PlayLayer* pl) {
    m_currentTick = 0;
    m_counts = {};
    m_lastWindow = {};
    m_samples.clear();
    m_rawPrecision = 0.0;
    m_p1PressTick = -1;
    m_p2PressTick = -1;
    m_replayCursor = 0;
    m_fixCursor = 0;
    m_levelFinished = false;
    m_acPendingReset = false;

    if (pl && pl->m_level) {
        int newId = pl->m_level->m_levelID.value();
        std::string newName = pl->m_level->m_levelName;
        if (newId != m_levelId || newName != m_levelName) {
            m_levelId = newId;
            m_levelName = newName;
            m_inputs.clear();
            m_frameFixes.clear();
            m_mode = CounterMode::Live;
            if (m_levelId > 0) {
                loadCountsForLevel(m_levelId);
            }
        }
    }
}

void CounterEngine::onLevelReset(PlayLayer* pl) {
    CounterHUD::clearWorldMarkers(pl);
    m_currentTick = 0;
    m_p1PressTick = -1;
    m_p2PressTick = -1;
    m_replayCursor = 0;
    m_fixCursor = 0;
    m_levelFinished = false;
    m_acPendingReset = false;

    if (m_mode == CounterMode::Recording) {
        m_inputs.clear();
        m_frameFixes.clear();
        m_counts = {};
        m_lastWindow = {};
        m_samples.clear();
        m_rawPrecision = 0.0;
    } else if (m_mode == CounterMode::Live || m_mode == CounterMode::Replaying) {
        m_counts = {};
        m_lastWindow = {};
        m_samples.clear();
        m_rawPrecision = 0.0;
    }
}

void CounterEngine::onLevelQuit() {
    if (m_mode == CounterMode::AutoCounting) {
        m_mode = CounterMode::Live;
    }
    m_acPendingReset = false;
    m_currentTick = 0;
}

void CounterEngine::onLevelComplete(PlayLayer* pl) {
    m_levelFinished = true;
    if (m_mode == CounterMode::Recording) {
        m_mode = CounterMode::Live;
    } else if (m_mode == CounterMode::AutoCounting) {
        advanceAutoCountTest(pl, true);
    }
}

void CounterEngine::onPlayerDeath(PlayLayer* pl) {
    if (m_mode == CounterMode::AutoCounting && !m_acPendingReset) {
        advanceAutoCountTest(pl, false);
    }
}

int64_t CounterEngine::getShiftedTickForIndex(size_t idx) const {
    int64_t f = m_inputs[idx].frame;
    if (m_mode == CounterMode::AutoCounting && idx == m_acIndex) {
        f = std::max<int64_t>(0, f + static_cast<int64_t>(m_acDelta) * getStepTicks());
    }
    return f;
}

void CounterEngine::onPhysicsStep(GJBaseGameLayer* layer, bool isHalfTick, bool isLastTick) {
    if (isHalfTick) return;
    auto* pl = typeinfo_cast<PlayLayer*>(layer);
    if (!pl) return;

    if (m_acPendingReset) {
        m_acPendingReset = false;
        pl->resetLevel();
        return;
    }

    if (m_mode == CounterMode::Recording) {
        if ((m_currentTick % 4) == 0) {
            captureFrameFix(pl);
        }
    } else if ((m_mode == CounterMode::Replaying || m_mode == CounterMode::AutoCounting) && !m_inputs.empty()) {
        int64_t fixLimit = (m_mode == CounterMode::AutoCounting && m_acIndex < m_inputs.size())
            ? std::min(m_inputs[m_acIndex].frame, getShiftedTickForIndex(m_acIndex))
            : INT64_MAX;
        applyFrameFixUpTo(pl, fixLimit);

        while (m_replayCursor < m_inputs.size()) {
            int64_t targetTick = getShiftedTickForIndex(m_replayCursor);
            if (targetTick > m_currentTick) {
                break;
            }
            const auto& ev = m_inputs[m_replayCursor];
            m_injectingInput = true;
            layer->handleButton(ev.down, ev.button, ev.isPlayer1);
            m_injectingInput = false;

            if (m_mode == CounterMode::Replaying) {
                if (ev.down) {
                    m_counts.totalClicks++;
                }
                if (ev.counted && ev.windowFrames > 0) {
                    classifyAndRecordWindow(pl, ev.windowFrames, m_currentTick, ev.isPlayer1);
                }
            }
            m_replayCursor++;
        }

        if (m_mode == CounterMode::AutoCounting && m_currentTick >= m_acTargetSurviveTick) {
            advanceAutoCountTest(pl, true);
            return;
        }
    }

    m_currentTick++;
}

void CounterEngine::onHandleButton(GJBaseGameLayer* layer, bool down, int button, bool isPlayer1) {
    if (m_injectingInput) return;
    auto* pl = typeinfo_cast<PlayLayer*>(layer);
    if (!pl) return;

    if (m_mode == CounterMode::Recording) {
        int step = getStepTicks();
        InputEvent ev;
        ev.frame = (m_currentTick / step) * step;
        ev.down = down;
        ev.button = button;
        ev.isPlayer1 = isPlayer1;
        m_inputs.push_back(ev);
        if (down) {
            m_counts.totalClicks++;
        }
        return;
    }

    if (m_mode == CounterMode::Live) {
        int64_t& pressRef = isPlayer1 ? m_p1PressTick : m_p2PressTick;
        if (down) {
            m_counts.totalClicks++;
            pressRef = m_currentTick;
        } else if (pressRef >= 0) {
            int step = getStepTicks();
            int holdSteps = static_cast<int>(std::max<int64_t>(1, (m_currentTick - pressRef + step - 1) / step));
            pressRef = -1;
            if (holdSteps <= 10) {
                classifyAndRecordWindow(pl, holdSteps, m_currentTick, isPlayer1);
            }
        }
    }
}

void CounterEngine::classifyAndRecordWindow(PlayLayer* pl, int windowFrames, int64_t atTick, bool isPlayer1) {
    windowFrames = std::max(1, windowFrames);
    if (windowFrames <= 10) {
        m_counts.buckets[windowFrames - 1]++;
        m_counts.totalCounted++;
        m_samples.push_back({static_cast<double>(atTick) / 240.0, windowFrames, getActiveRateHz()});
        m_rawPrecision = computeRawPrecision(m_samples);

        m_lastWindow.valid = true;
        m_lastWindow.windowFrames = windowFrames;
        m_lastWindow.triggerFrame = getCurrentFrame();
        m_lastWindow.label = fmt::format("{}f", windowFrames);

        if (m_mode != CounterMode::AutoCounting && pl && pl->m_player1) {
            CCPoint pos = (!isPlayer1 && pl->m_player2 && pl->m_gameState.m_isDualMode)
                ? pl->m_player2->getPosition()
                : pl->m_player1->getPosition();
            CounterHUD::spawnWorldMarker(pl, pos, windowFrames);
        }

        if (windowFrames <= 4) {
            playWindowDing(windowFrames);
        }
    }
}

void CounterEngine::playWindowDing(int windowFrames) {
    if (!Mod::get()->getSettingValue<bool>("window-ding-sfx")) return;
    auto* audio = FMODAudioEngine::sharedEngine();
    if (!audio) return;
    if (windowFrames <= 1) {
        audio->playEffect("achievement_01.ogg");
    } else {
        audio->playEffect("crystal01.ogg");
    }
}

void CounterEngine::startRecording() {
    m_inputs.clear();
    m_frameFixes.clear();
    m_counts = {};
    m_lastWindow = {};
    m_samples.clear();
    m_rawPrecision = 0.0;
    m_mode = CounterMode::Recording;
}

void CounterEngine::stopRecording() {
    if (m_mode == CounterMode::Recording) {
        m_mode = CounterMode::Live;
    }
}

bool CounterEngine::startAutoCount(PlayLayer* pl) {
    if (m_inputs.empty() || !pl) return false;
    for (auto& ev : m_inputs) {
        ev.counted = false;
        ev.earliestDelta = 0;
        ev.latestDelta = 0;
        ev.windowFrames = 0;
    }
    m_counts = {};
    m_lastWindow = {};
    m_samples.clear();
    m_rawPrecision = 0.0;
    m_mode = CounterMode::AutoCounting;
    m_acIndex = 0;
    selectNextAutoCountTarget(pl);
    return true;
}

void CounterEngine::selectNextAutoCountTarget(PlayLayer* pl) {
    bool countReleases = Mod::get()->getSettingValue<bool>("autocount-releases");
    while (m_acIndex < m_inputs.size()) {
        if (m_inputs[m_acIndex].down || countReleases) break;
        m_acIndex++;
    }
    if (m_acIndex >= m_inputs.size()) {
        finishAutoCount(pl);
        return;
    }
    int64_t lookahead = Mod::get()->getSettingValue<int64_t>("autocount-lookahead");
    m_acTestingEarlier = true;
    m_acEarliestSafe = 0;
    m_acLatestSafe = 0;
    m_acDelta = -1;
    m_acTargetSurviveTick = getShiftedTickForIndex(m_acIndex) + lookahead;
    m_acPendingReset = true;
}

void CounterEngine::advanceAutoCountTest(PlayLayer* pl, bool survived) {
    if (m_acIndex >= m_inputs.size()) {
        finishAutoCount(pl);
        return;
    }
    int maxRadius = static_cast<int>(Mod::get()->getSettingValue<int64_t>("autocount-radius"));
    int64_t lookahead = Mod::get()->getSettingValue<int64_t>("autocount-lookahead");
    int step = getStepTicks();

    if (m_acTestingEarlier) {
        if (survived) {
            m_acEarliestSafe = m_acDelta;
            if (std::abs(m_acDelta) < maxRadius && (m_inputs[m_acIndex].frame + static_cast<int64_t>(m_acDelta) * step) > 0) {
                m_acDelta -= 1;
                m_acTargetSurviveTick = getShiftedTickForIndex(m_acIndex) + lookahead;
                m_acPendingReset = true;
                return;
            }
        }
        m_acTestingEarlier = false;
        m_acDelta = 1;
        m_acTargetSurviveTick = getShiftedTickForIndex(m_acIndex) + lookahead;
        m_acPendingReset = true;
        return;
    } else {
        if (survived) {
            m_acLatestSafe = m_acDelta;
            if (m_acDelta < maxRadius) {
                m_acDelta += 1;
                m_acTargetSurviveTick = getShiftedTickForIndex(m_acIndex) + lookahead;
                m_acPendingReset = true;
                return;
            }
        }
        auto& ev = m_inputs[m_acIndex];
        ev.counted = true;
        ev.earliestDelta = m_acEarliestSafe;
        ev.latestDelta = m_acLatestSafe;
        ev.windowFrames = (m_acLatestSafe - m_acEarliestSafe) + 1;
        classifyAndRecordWindow(pl, ev.windowFrames, ev.frame, ev.isPlayer1);

        m_acIndex++;
        selectNextAutoCountTarget(pl);
    }
}

void CounterEngine::finishAutoCount(PlayLayer* pl) {
    saveCountsForLevel();
    m_mode = CounterMode::Replaying;
    m_counts = {};
    m_lastWindow = {};
    m_samples.clear();
    m_rawPrecision = 0.0;
    m_acPendingReset = true;
}

void CounterEngine::stopAutoCount() {
    if (m_mode == CounterMode::AutoCounting) {
        m_mode = CounterMode::Live;
        m_acPendingReset = false;
    }
}

bool CounterEngine::startReplay(PlayLayer* pl) {
    if (m_inputs.empty() || !pl) return false;
    m_mode = CounterMode::Replaying;
    m_counts = {};
    m_lastWindow = {};
    m_samples.clear();
    m_rawPrecision = 0.0;
    m_replayCursor = 0;
    m_fixCursor = 0;
    m_acPendingReset = true;
    return true;
}

void CounterEngine::stopReplay() {
    if (m_mode == CounterMode::Replaying) {
        m_mode = CounterMode::Live;
    }
}

void CounterEngine::clearRecordedData() {
    m_inputs.clear();
    m_frameFixes.clear();
    m_counts = {};
    m_lastWindow = {};
    m_samples.clear();
    m_rawPrecision = 0.0;
    m_mode = CounterMode::Live;
    m_acPendingReset = false;
}

bool CounterEngine::hasCountedWindows() const {
    for (const auto& ev : m_inputs) {
        if (ev.counted) return true;
    }
    return false;
}

std::string CounterEngine::getStatusText() const {
    const char* tpsTag = is60TpsMode() ? "60TPS" : "240TPS";
    switch (m_mode) {
        case CounterMode::Live:
            return tpsTag;
        case CounterMode::Recording:
            return fmt::format("REC {} | {}", m_inputs.size(), tpsTag);
        case CounterMode::AutoCounting:
            return fmt::format("COUNT {}/{} ({:+}f)", m_acIndex + 1, m_inputs.size(), m_acDelta);
        case CounterMode::Replaying:
            return fmt::format("REPLAY | {}", tpsTag);
    }
    return tpsTag;
}

void CounterEngine::saveCountsForLevel() {
    if (m_levelId <= 0 || m_inputs.empty()) return;
    auto path = Mod::get()->getSaveDir() / fmt::format("counts_{}.csv", m_levelId);
    std::ostringstream oss;
    oss << "frame,down,button,isPlayer1,counted,earliest,latest,window\n";
    for (const auto& ev : m_inputs) {
        oss << ev.frame << ","
            << (ev.down ? 1 : 0) << ","
            << ev.button << ","
            << (ev.isPlayer1 ? 1 : 0) << ","
            << (ev.counted ? 1 : 0) << ","
            << ev.earliestDelta << ","
            << ev.latestDelta << ","
            << ev.windowFrames << "\n";
    }
    (void)utils::file::writeString(path, oss.str());
}

bool CounterEngine::loadCountsForLevel(int levelId) {
    if (levelId <= 0) return false;
    auto path = Mod::get()->getSaveDir() / fmt::format("counts_{}.csv", levelId);
    auto res = utils::file::readString(path);
    if (!res) return false;

    std::istringstream iss(res.unwrap());
    std::string line;
    if (!std::getline(iss, line)) return false;

    std::vector<InputEvent> loaded;
    while (std::getline(iss, line)) {
        if (line.empty()) continue;
        std::istringstream ls(line);
        std::string tok;
        std::vector<int64_t> vals;
        while (std::getline(ls, tok, ',')) {
            try {
                vals.push_back(std::stoll(tok));
            } catch (...) {
                vals.push_back(0);
            }
        }
        if (vals.size() >= 8) {
            InputEvent ev;
            ev.frame = vals[0];
            ev.down = vals[1] != 0;
            ev.button = static_cast<int>(vals[2]);
            ev.isPlayer1 = vals[3] != 0;
            ev.counted = vals[4] != 0;
            ev.earliestDelta = static_cast<int>(vals[5]);
            ev.latestDelta = static_cast<int>(vals[6]);
            ev.windowFrames = static_cast<int>(vals[7]);
            loaded.push_back(ev);
        }
    }

    if (!loaded.empty()) {
        m_inputs = std::move(loaded);
        return true;
    }
    return false;
}
