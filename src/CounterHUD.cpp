#include "CounterHUD.hpp"
#include "CounterEngine.hpp"

#include <fmt/format.h>
#include <algorithm>
#include <cmath>

using namespace geode::prelude;

ccColor3B CounterHUD::colorForWindow(int f) {
    static constexpr ccColor3B kPalette[10] = {
        {255, 46, 76},   // 1f  - Crimson Red
        {255, 107, 43},  // 2f  - Red-Orange
        {255, 162, 38},  // 3f  - Orange
        {255, 212, 38},  // 4f  - Gold
        {217, 240, 48},  // 5f  - Yellow-Lime
        {140, 230, 76},  // 6f  - Lime Green
        {56, 217, 122},  // 7f  - Emerald
        {43, 212, 184},  // 8f  - Teal
        {56, 182, 255},  // 9f  - Sky Cyan
        {125, 168, 255}  // 10f - Soft Blue
    };
    int idx = std::clamp(f - 1, 0, 9);
    return kPalette[idx];
}

void CounterHUD::spawnWorldMarker(PlayLayer* pl, CCPoint worldPos, int windowFrames) {
    if (!pl || !pl->m_objectLayer) return;
    if (!Mod::get()->getSettingValue<bool>("enabled")) return;

    auto* container = pl->m_objectLayer->getChildByID("5ubinmp4-world-markers");
    if (!container) {
        container = CCNode::create();
        container->setID("5ubinmp4-world-markers");
        pl->m_objectLayer->addChild(container, 1500);
    }

    auto* marker = CCNode::create();
    marker->setPosition(worldPos);
    container->addChild(marker);

    auto* ring = CCDrawNode::create();
    constexpr int kSegments = 28;
    constexpr float kRadius = 18.5f;
    constexpr float kTwoPi = 6.28318530718f;

    ccColor3B c3 = colorForWindow(windowFrames);
    ccColor4F outlineCol{0.0f, 0.0f, 0.0f, 0.65f};
    ccColor4F ringCol{c3.r / 255.0f, c3.g / 255.0f, c3.b / 255.0f, 0.96f};

    for (int i = 0; i < kSegments; ++i) {
        float a0 = kTwoPi * static_cast<float>(i) / kSegments;
        float a1 = kTwoPi * static_cast<float>(i + 1) / kSegments;
        CCPoint p0{std::cos(a0) * kRadius, std::sin(a0) * kRadius};
        CCPoint p1{std::cos(a1) * kRadius, std::sin(a1) * kRadius};
        ring->drawSegment(p0, p1, 2.6f, outlineCol);
        ring->drawSegment(p0, p1, 1.55f, ringCol);
    }
    marker->addChild(ring);

    auto* lbl = CCLabelBMFont::create(fmt::format("{}f", windowFrames).c_str(), "bigFont.fnt");
    lbl->setColor(c3);
    lbl->setAnchorPoint({0.0f, 0.5f});
    lbl->setScale(0.55f);
    lbl->setPosition({kRadius + 6.0f, 10.0f});
    marker->addChild(lbl);

    marker->setScale(0.55f);
    marker->runAction(CCSequence::create(
        CCEaseOut::create(CCScaleTo::create(0.09f, 1.0f), 2.5f),
        CCDelayTime::create(1.5f),
        CCRemoveSelf::create(),
        nullptr
    ));
}

void CounterHUD::clearWorldMarkers(PlayLayer* pl) {
    if (!pl || !pl->m_objectLayer) return;
    if (auto* container = pl->m_objectLayer->getChildByID("5ubinmp4-world-markers")) {
        container->removeAllChildrenWithCleanup(true);
    }
}

CounterHUD* CounterHUD::create() {
    auto* ret = new CounterHUD();
    if (ret && ret->init()) {
        ret->autorelease();
        return ret;
    }
    CC_SAFE_DELETE(ret);
    return nullptr;
}

bool CounterHUD::init() {
    if (!CCNode::init()) return false;

    this->setID("5ubinmp4-counter-hud");
    this->setZOrder(200);

    m_titleLabel = CCLabelBMFont::create("5ubinmp4 Counter", "bigFont.fnt");
    m_titleLabel->setColor({245, 248, 255});
    this->addChild(m_titleLabel);

    for (int i = 0; i < 10; ++i) {
        m_bucketLabels[i] = CCLabelBMFont::create(fmt::format("{}f: 0", i + 1).c_str(), "bigFont.fnt");
        m_bucketLabels[i]->setColor(colorForWindow(i + 1));
        this->addChild(m_bucketLabels[i]);
    }

    m_rawTitleLabel = CCLabelBMFont::create("Raw Precision", "bigFont.fnt");
    m_rawTitleLabel->setColor({205, 215, 230});
    this->addChild(m_rawTitleLabel);

    m_rawValueLabel = CCLabelBMFont::create("0.00", "bigFont.fnt");
    m_rawValueLabel->setColor({255, 255, 255});
    this->addChild(m_rawValueLabel);

    m_lastWindowLabel = CCLabelBMFont::create("", "bigFont.fnt");
    this->addChild(m_lastWindowLabel);

    m_metaLabel = CCLabelBMFont::create("Frame: 0 | Clicks: 0", "chatFont.fnt");
    m_metaLabel->setColor({210, 218, 230});
    this->addChild(m_metaLabel);

    refresh();
    return true;
}

void CounterHUD::refresh() {
    bool enabled = Mod::get()->getSettingValue<bool>("enabled");
    this->setVisible(enabled);
    if (!enabled) return;

    auto& eng = CounterEngine::get();
    const auto& c = eng.getCounts();
    const auto& lw = eng.getLastWindow();
    double rawPrec = eng.getRawPrecision();

    float scale = static_cast<float>(Mod::get()->getSettingValue<double>("hud-scale"));
    GLubyte opacity = static_cast<GLubyte>(Mod::get()->getSettingValue<int64_t>("hud-opacity"));
    bool showFrame = Mod::get()->getSettingValue<bool>("show-frame-number");
    bool showClicks = Mod::get()->getSettingValue<bool>("show-click-count");

    auto winSize = CCDirector::sharedDirector()->getWinSize();

    std::string status = eng.getStatusText();
    if (status.empty()) {
        m_titleLabel->setString("5ubinmp4 Counter");
    } else {
        m_titleLabel->setString(fmt::format("5ubinmp4 Counter [{}]", status).c_str());
    }
    m_titleLabel->setAnchorPoint({0.0f, 1.0f});
    m_titleLabel->setScale(scale * 0.80f);
    m_titleLabel->setOpacity(opacity);
    m_titleLabel->setPosition({10.0f, winSize.height - 10.0f});

    float rowScale = scale * 0.72f;
    float lineStep = 13.5f * (scale / 0.55f);
    float y = winSize.height - 10.0f - (17.0f * (scale / 0.55f));

    int64_t age = lw.valid ? (eng.getCurrentFrame() - lw.triggerFrame) : 9999;

    for (int i = 0; i < 10; ++i) {
        auto* lbl = m_bucketLabels[i];
        lbl->setString(fmt::format("{}f: {}", i + 1, c.buckets[i]).c_str());
        lbl->setAnchorPoint({0.0f, 1.0f});
        lbl->setPosition({10.0f, y});

        float pulse = 1.0f;
        if (lw.valid && lw.windowFrames == (i + 1) && age >= 0 && age < 18) {
            pulse = 1.0f + 0.18f * (1.0f - static_cast<float>(age) / 18.0f);
        }
        lbl->setScale(rowScale * pulse);
        lbl->setOpacity(c.buckets[i] > 0 ? opacity : static_cast<GLubyte>(opacity * 0.55f));
        y -= lineStep;
    }

    m_rawTitleLabel->setAnchorPoint({0.0f, 0.0f});
    m_rawTitleLabel->setScale(scale * 0.62f);
    m_rawTitleLabel->setOpacity(static_cast<GLubyte>(opacity * 0.85f));
    m_rawTitleLabel->setPosition({10.0f, 10.0f + 18.0f * (scale / 0.55f)});

    m_rawValueLabel->setString(fmt::format("{:.2f}", rawPrec).c_str());
    m_rawValueLabel->setAnchorPoint({0.0f, 0.0f});
    m_rawValueLabel->setScale(scale * 1.05f);
    m_rawValueLabel->setOpacity(opacity);
    m_rawValueLabel->setPosition({10.0f, 8.0f});

    if (rawPrec >= 300.0) {
        m_rawValueLabel->setColor({255, 58, 78});
    } else if (rawPrec >= 200.0) {
        m_rawValueLabel->setColor({255, 158, 42});
    } else if (rawPrec >= 100.0) {
        m_rawValueLabel->setColor({255, 224, 64});
    } else {
        m_rawValueLabel->setColor({235, 245, 255});
    }

    if (showFrame && showClicks) {
        m_metaLabel->setString(fmt::format("Frame: {} | Clicks: {}", eng.getCurrentFrame(), c.totalClicks).c_str());
        m_metaLabel->setVisible(true);
    } else if (showFrame) {
        m_metaLabel->setString(fmt::format("Frame: {}", eng.getCurrentFrame()).c_str());
        m_metaLabel->setVisible(true);
    } else if (showClicks) {
        m_metaLabel->setString(fmt::format("Clicks: {}", c.totalClicks).c_str());
        m_metaLabel->setVisible(true);
    } else {
        m_metaLabel->setVisible(false);
    }
    m_metaLabel->setAnchorPoint({1.0f, 0.0f});
    m_metaLabel->setScale(scale * 1.05f);
    m_metaLabel->setOpacity(static_cast<GLubyte>(opacity * 0.85f));
    m_metaLabel->setPosition({winSize.width - 10.0f, 8.0f});

    int64_t fadeMax = eng.is60TpsMode() ? 75 : 280;
    if (lw.valid && age >= 0 && age < fadeMax) {
        m_lastWindowLabel->setVisible(true);
        m_lastWindowLabel->setString(lw.label.c_str());
        m_lastWindowLabel->setColor(colorForWindow(lw.windowFrames));
        m_lastWindowLabel->setAnchorPoint({1.0f, 0.0f});

        float fadeStart = fadeMax * 0.7f;
        float fade = (age > fadeStart) ? (1.0f - static_cast<float>(age - fadeStart) / (fadeMax - fadeStart)) : 1.0f;
        m_lastWindowLabel->setScale(scale * 1.25f);
        m_lastWindowLabel->setOpacity(static_cast<GLubyte>(opacity * std::clamp(fade, 0.0f, 1.0f)));
        m_lastWindowLabel->setPosition({winSize.width - 10.0f, 24.0f * (scale / 0.55f)});
    } else {
        m_lastWindowLabel->setVisible(false);
    }
}
