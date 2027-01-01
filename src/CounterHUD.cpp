#include "CounterHUD.hpp"
#include "CounterEngine.hpp"

#include <fmt/format.h>
#include <algorithm>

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

    // Bottom-left: NaN GD Raw Precision
    m_rawTitleLabel = CCLabelBMFont::create("Raw Precision", "bigFont.fnt");
    m_rawTitleLabel->setColor({205, 215, 230});
    this->addChild(m_rawTitleLabel);

    m_rawValueLabel = CCLabelBMFont::create("0.00", "bigFont.fnt");
    m_rawValueLabel->setColor({255, 255, 255});
    this->addChild(m_rawValueLabel);

    // Bottom-right: Last window popup + Frame/Clicks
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

    // --- TOP-LEFT: 5ubinmp4 Counter + 1f..10f stack ---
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

        // Subtle pulse on the bucket that just triggered
        float pulse = 1.0f;
        if (lw.valid && lw.windowFrames == (i + 1) && age >= 0 && age < 36) {
            pulse = 1.0f + 0.18f * (1.0f - static_cast<float>(age) / 36.0f);
        }
        lbl->setScale(rowScale * pulse);
        lbl->setOpacity(c.buckets[i] > 0 ? opacity : static_cast<GLubyte>(opacity * 0.55f));
        y -= lineStep;
    }

    // --- BOTTOM-LEFT: Raw Precision (NaN GD signature corner) ---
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

    // --- BOTTOM-RIGHT: Last Window Popup + Frame/Clicks ---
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

    if (lw.valid && age >= 0 && age < 280) {
        m_lastWindowLabel->setVisible(true);
        m_lastWindowLabel->setString(lw.label.c_str());
        m_lastWindowLabel->setColor(colorForWindow(lw.windowFrames));
        m_lastWindowLabel->setAnchorPoint({1.0f, 0.0f});

        float pop = (age < 24) ? (1.0f + 0.25f * (1.0f - static_cast<float>(age) / 24.0f)) : 1.0f;
        float fade = (age > 200) ? (1.0f - static_cast<float>(age - 200) / 80.0f) : 1.0f;
        m_lastWindowLabel->setScale(scale * 1.25f * pop);
        m_lastWindowLabel->setOpacity(static_cast<GLubyte>(opacity * std::clamp(fade, 0.0f, 1.0f)));
        m_lastWindowLabel->setPosition({winSize.width - 10.0f, 24.0f * (scale / 0.55f)});
    } else {
        m_lastWindowLabel->setVisible(false);
    }
}
