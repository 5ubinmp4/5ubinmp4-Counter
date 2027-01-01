#include "CounterHUD.hpp"
#include "CounterEngine.hpp"

#include <fmt/format.h>

using namespace geode::prelude;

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

    m_headerLabel = CCLabelBMFont::create("5ubinmp4 Counter", "bigFont.fnt");
    m_fp240Label = CCLabelBMFont::create("240 FPS: 0", "bigFont.fnt");
    m_fp120Label = CCLabelBMFont::create("120 FPS: 0", "bigFont.fnt");
    m_fp60Label = CCLabelBMFont::create("60 FPS: 0", "bigFont.fnt");
    m_metaLabel = CCLabelBMFont::create("Frame: 0 | Clicks: 0", "chatFont.fnt");
    m_lastWindowLabel = CCLabelBMFont::create("", "bigFont.fnt");

    // NaN GD inspired tier colors (crisp, zero heavy shaders/shadows)
    m_headerLabel->setColor({235, 240, 255});
    m_fp240Label->setColor({255, 82, 82});   // Red for 240fps 1f
    m_fp120Label->setColor({255, 196, 0});   // Gold/Amber for 120fps 2f
    m_fp60Label->setColor({0, 229, 255});    // Cyan for 60fps 3-4f
    m_metaLabel->setColor({210, 218, 230});
    m_lastWindowLabel->setColor({255, 255, 255});

    this->addChild(m_headerLabel);
    this->addChild(m_fp240Label);
    this->addChild(m_fp120Label);
    this->addChild(m_fp60Label);
    this->addChild(m_metaLabel);
    this->addChild(m_lastWindowLabel);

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

    float scale = static_cast<float>(Mod::get()->getSettingValue<double>("hud-scale"));
    GLubyte opacity = static_cast<GLubyte>(Mod::get()->getSettingValue<int64_t>("hud-opacity"));
    std::string pos = Mod::get()->getSettingValue<std::string>("hud-position");
    bool showFrame = Mod::get()->getSettingValue<bool>("show-frame-number");
    bool showClicks = Mod::get()->getSettingValue<bool>("show-click-count");

    auto winSize = CCDirector::sharedDirector()->getWinSize();
    bool isRight = (pos == "top-right" || pos == "bottom-right");
    bool isBottom = (pos == "bottom-left" || pos == "bottom-right");

    float anchorX = isRight ? 1.0f : 0.0f;
    float baseX = isRight ? (winSize.width - 10.0f) : 10.0f;
    float lineStep = 18.0f * (scale / 0.55f);
    float baseY = isBottom ? (16.0f + lineStep * 5.2f) : (winSize.height - 14.0f);

    m_headerLabel->setString(fmt::format("5ubinmp4 [{}]", eng.getStatusText()).c_str());
    m_fp240Label->setString(fmt::format("240 FPS FP: {}", c.fp240).c_str());
    m_fp120Label->setString(fmt::format("120 FPS FP: {}", c.fp120).c_str());
    m_fp60Label->setString(fmt::format("60 FPS FP: {}", c.fp60).c_str());

    if (showFrame && showClicks) {
        m_metaLabel->setString(fmt::format("Frame: {}  |  Clicks: {}", eng.getCurrentFrame(), c.totalClicks).c_str());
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

    if (lw.valid && (eng.getCurrentFrame() - lw.triggerFrame) < 360) {
        m_lastWindowLabel->setVisible(true);
        m_lastWindowLabel->setString(fmt::format("Last: {}", lw.label).c_str());
        if (lw.tier >= 3) {
            m_lastWindowLabel->setColor({255, 82, 82});
        } else if (lw.tier == 2) {
            m_lastWindowLabel->setColor({255, 196, 0});
        } else if (lw.tier == 1) {
            m_lastWindowLabel->setColor({0, 229, 255});
        } else {
            m_lastWindowLabel->setColor({180, 240, 180});
        }
    } else {
        m_lastWindowLabel->setVisible(false);
    }

    CCLabelBMFont* rows[] = {
        m_headerLabel,
        m_fp240Label,
        m_fp120Label,
        m_fp60Label,
        m_metaLabel,
        m_lastWindowLabel
    };

    float y = baseY;
    for (int i = 0; i < 6; ++i) {
        auto* lbl = rows[i];
        lbl->setAnchorPoint({anchorX, 1.0f});
        lbl->setOpacity(opacity);
        float rowScale = (i == 4) ? (scale * 1.15f) : (i == 0 ? scale * 0.85f : scale);
        lbl->setScale(rowScale);
        lbl->setPosition({baseX, y});
        y -= lineStep;
    }
}
