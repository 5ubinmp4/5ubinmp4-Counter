#include "CounterEngine.hpp"

#include <fmt/format.h>
#include <algorithm>
#include <cmath>
#include <sstream>

using namespace geode::prelude;

CounterEngine& CounterEngine::get() {
    static CounterEngine instance;
    return instance;
}

void CounterEngine::onLevelInit(PlayLayer* pl) {
    m_currentFrame = 0;
    m_counts = {};
    m_lastWindow = {};
    m_p1PressFrame = -1;
    m_p2PressFrame = -1;
    m_replayCursor = 0;
    m_levelFinished = false;
    m_acPendingReset = false;

    if (pl && pl->m_level) {
        int newId = pl->m_level->m_levelID.value();
        std::string newName = pl->m_level->m_levelName;
        if (newId != m_levelId || newName != m_levelName) {
            m_levelId = newId;
            m_levelName = newName;
            m_inputs.clear();
            m_mode = CounterMode::Live;
            if (m_levelId > 0) {
                loadCountsForLevel(m_levelId);
            }
        }
    }
}

void CounterEngine::onLevelReset(PlayLayer* pl) {
    m_currentFrame = 0;
    m_p1PressFrame = -1;
    m_p2PressFrame = -1;
    m_replayCursor = 0;
    m_levelFinished = false;
    m_acPendingReset = false;

    if (m_mode == CounterMode::Recording) {
        m_inputs.clear();
        m_counts = {};
        m_lastWindow = {};
    } else if (m_mode == CounterMode::Live || m_mode == CounterMode::Replaying) {
        m_counts = {};
        m_lastWindow = {};
    }
}

void CounterEngine::onLevelQuit() {
    if (m_mode == CounterMode::AutoCounting) {
        m_mode = CounterMode::Live;
    }
    m_acPendingReset = false;
    m_currentFrame = 0;
}

void CounterEngine::onLevelComplete(PlayLayer* pl) {
    m_levelFinished = true;
    if (m_mode == CounterMode::Recording) {
        m_mode = CounterMode::Live;
    } else if (m_mode == CounterMode::AutoCounting) {
        // Reaching level complete means the shifted input survived!
        advanceAutoCountTest(pl, true);
    }
}

void CounterEngine::onPlayerDeath(PlayLayer* pl) {
    if (m_mode == CounterMode::AutoCounting && !m_acPendingReset) {
        advanceAutoCountTest(pl, false);
    }
}

int64_t CounterEngine::getShiftedFrameForIndex(size_t idx) const {
    int64_t f = m_inputs[idx].frame;
    if (m_mode == CounterMode::AutoCounting && idx == m_acIndex) {
        f = std::max<int64_t>(0, f + m_acDelta);
    }
    return f;
}

void CounterEngine::onPhysicsStep(GJBaseGameLayer* layer) {
    auto* pl = typeinfo_cast<PlayLayer*>(layer);
    if (!pl) return;

    if (m_acPendingReset) {
        m_acPendingReset = false;
        pl->resetLevel();
        return;
    }

    // Replay or Auto-Count input injection at current physics frame
    if ((m_mode == CounterMode::Replaying || m_mode == CounterMode::AutoCounting) && !m_inputs.empty()) {
        while (m_replayCursor < m_inputs.size()) {
            int64_t targetFrame = getShiftedFrameForIndex(m_replayCursor);
            if (targetFrame > m_currentFrame) {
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
                    classifyAndRecordWindow(ev.windowFrames, m_currentFrame);
                }
            }
            m_replayCursor++;
        }

        // Check survival horizon in Auto-Count mode
        if (m_mode == CounterMode::AutoCounting && m_currentFrame >= m_acTargetSurviveFrame) {
            advanceAutoCountTest(pl, true);
            return;
        }
    }

    m_currentFrame++;
}

void CounterEngine::onHandleButton(GJBaseGameLayer* layer, bool down, int button, bool isPlayer1) {
    if (m_injectingInput) return;
    if (!typeinfo_cast<PlayLayer*>(layer)) return;

    if (m_mode == CounterMode::Recording) {
        InputEvent ev;
        ev.frame = m_currentFrame;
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
        int64_t& pressRef = isPlayer1 ? m_p1PressFrame : m_p2PressFrame;
        if (down) {
            m_counts.totalClicks++;
            pressRef = m_currentFrame;
        } else if (pressRef >= 0) {
            int holdFrames = static_cast<int>(std::max<int64_t>(1, m_currentFrame - pressRef));
            pressRef = -1;
            // In Live Mode, display tight micro-click hold windows (<= 12 frames at 240 TPS)
            if (holdFrames <= 12) {
                classifyAndRecordWindow(holdFrames, m_currentFrame);
            }
        }
    }
}

void CounterEngine::classifyAndRecordWindow(int windowFrames, int64_t atFrame) {
    windowFrames = std::max(1, windowFrames);
    double equivFps = 240.0 / static_cast<double>(windowFrames);

    int tier = 0;
    if (windowFrames <= 1) {
        tier = 3;
        m_counts.fp240++;
    } else if (windowFrames <= 2) {
        tier = 2;
        m_counts.fp120++;
    } else if (windowFrames <= 4) {
        tier = 1;
        m_counts.fp60++;
    }
    m_counts.totalCounted++;

    m_lastWindow.valid = true;
    m_lastWindow.windowFrames = windowFrames;
    m_lastWindow.equivFps = equivFps;
    m_lastWindow.tier = tier;
    m_lastWindow.triggerFrame = atFrame;

    if (tier == 3) {
        m_lastWindow.label = fmt::format("{}f (240 FPS FP!)", windowFrames);
    } else if (tier == 2) {
        m_lastWindow.label = fmt::format("{}f (120 FPS FP)", windowFrames);
    } else if (tier == 1) {
        m_lastWindow.label = fmt::format("{}f ({:.0f} FPS FP)", windowFrames, equivFps);
    } else {
        m_lastWindow.label = fmt::format("{}f ({:.0f} FPS)", windowFrames, equivFps);
    }

    if (tier >= 1) {
        playWindowDing(tier);
    }
}

void CounterEngine::playWindowDing(int tier) {
    if (!Mod::get()->getSettingValue<bool>("window-ding-sfx")) return;
    auto* audio = FMODAudioEngine::sharedEngine();
    if (!audio) return;
    if (tier >= 3) {
        audio->playEffect("achievement_01.ogg");
    } else {
        audio->playEffect("crystal01.ogg");
    }
}

void CounterEngine::startRecording() {
    m_inputs.clear();
    m_counts = {};
    m_lastWindow = {};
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
    m_mode = CounterMode::AutoCounting;
    m_acIndex = 0;
    selectNextAutoCountTarget(pl);
    return true;
}

void CounterEngine::selectNextAutoCountTarget(PlayLayer* pl) {
    bool countReleases = Mod::get()->getSettingValue<bool>("autocount-releases");
    while (m_acIndex < m_inputs.size()) {
        if (m_inputs[m_acIndex].down || countReleases) {
            break;
        }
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
    m_acTargetSurviveFrame = std::max<int64_t>(0, m_inputs[m_acIndex].frame + m_acDelta) + lookahead;
    m_acPendingReset = true;
}

void CounterEngine::advanceAutoCountTest(PlayLayer* pl, bool survived) {
    if (m_acIndex >= m_inputs.size()) {
        finishAutoCount(pl);
        return;
    }

    int maxRadius = static_cast<int>(Mod::get()->getSettingValue<int64_t>("autocount-radius"));
    int64_t lookahead = Mod::get()->getSettingValue<int64_t>("autocount-lookahead");

    if (m_acTestingEarlier) {
        if (survived) {
            m_acEarliestSafe = m_acDelta;
            if (std::abs(m_acDelta) < maxRadius && (m_inputs[m_acIndex].frame + m_acDelta) > 0) {
                m_acDelta -= 1;
                m_acTargetSurviveFrame = std::max<int64_t>(0, m_inputs[m_acIndex].frame + m_acDelta) + lookahead;
                m_acPendingReset = true;
                return;
            }
        }
        // Switch to testing later frames (+1, +2, ...)
        m_acTestingEarlier = false;
        m_acDelta = 1;
        m_acTargetSurviveFrame = m_inputs[m_acIndex].frame + m_acDelta + lookahead;
        m_acPendingReset = true;
        return;
    } else {
        if (survived) {
            m_acLatestSafe = m_acDelta;
            if (m_acDelta < maxRadius) {
                m_acDelta += 1;
                m_acTargetSurviveFrame = m_inputs[m_acIndex].frame + m_acDelta + lookahead;
                m_acPendingReset = true;
                return;
            }
        }

        // Done counting this input!
        auto& ev = m_inputs[m_acIndex];
        ev.counted = true;
        ev.earliestDelta = m_acEarliestSafe;
        ev.latestDelta = m_acLatestSafe;
        ev.windowFrames = (m_acLatestSafe - m_acEarliestSafe) + 1;
        classifyAndRecordWindow(ev.windowFrames, ev.frame);

        m_acIndex++;
        selectNextAutoCountTarget(pl);
    }
}

void CounterEngine::finishAutoCount(PlayLayer* pl) {
    saveCountsForLevel();
    m_mode = CounterMode::Replaying;
    m_counts = {};
    m_lastWindow = {};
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
    m_replayCursor = 0;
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
    m_counts = {};
    m_lastWindow = {};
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
    switch (m_mode) {
        case CounterMode::Live:
            return "LIVE";
        case CounterMode::Recording:
            return fmt::format("REC ({})", m_inputs.size());
        case CounterMode::AutoCounting:
            return fmt::format("COUNTING {}/{} ({:+}f)", m_acIndex + 1, m_inputs.size(), m_acDelta);
        case CounterMode::Replaying:
            return "REPLAY + COUNTER";
    }
    return "LIVE";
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
    if (!std::getline(iss, line)) return false; // header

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
