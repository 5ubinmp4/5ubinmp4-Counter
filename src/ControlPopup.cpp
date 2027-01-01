#include "ControlPopup.hpp"
#include "CounterEngine.hpp"

#include <fmt/format.h>

using namespace geode::prelude;

ControlPopup* ControlPopup::create() {
    auto* ret = new ControlPopup();
    if (ret && ret->init()) {
        ret->autorelease();
        return ret;
    }
    CC_SAFE_DELETE(ret);
    return nullptr;
}

bool ControlPopup::init() {
    if (!this->initWithColor({0, 0, 0, 150})) return false;

    auto winSize = CCDirector::sharedDirector()->getWinSize();

    m_mainLayer = CCLayer::create();
    this->addChild(m_mainLayer);

    auto* bg = CCScale9Sprite::create("GJ_square01.png");
    bg->setContentSize({340.0f, 235.0f});
    bg->setPosition(winSize / 2);
    m_mainLayer->addChild(bg);

    auto* title = CCLabelBMFont::create("5ubinmp4 Counter", "goldFont.fnt");
    title->setScale(0.75f);
    title->setPosition({winSize.width / 2, winSize.height / 2 + 95.0f});
    m_mainLayer->addChild(title);

    m_statusLabel = CCLabelBMFont::create("", "bigFont.fnt");
    m_statusLabel->setScale(0.42f);
    m_statusLabel->setColor({0, 229, 255});
    m_statusLabel->setPosition({winSize.width / 2, winSize.height / 2 + 66.0f});
    m_mainLayer->addChild(m_statusLabel);

    m_infoLabel = CCLabelBMFont::create("", "chatFont.fnt");
    m_infoLabel->setScale(0.65f);
    m_infoLabel->setColor({220, 228, 240});
    m_infoLabel->setPosition({winSize.width / 2, winSize.height / 2 + 44.0f});
    m_mainLayer->addChild(m_infoLabel);

    m_buttonMenu = CCMenu::create();
    m_buttonMenu->setPosition({0.0f, 0.0f});
    m_mainLayer->addChild(m_buttonMenu);

    auto makeBtn = [&](const char* text, const char* bgFile, float x, float y, SEL_MenuHandler cb) {
        auto* spr = ButtonSprite::create(text, 130, true, "bigFont.fnt", bgFile, 28.0f, 0.45f);
        auto* btn = CCMenuItemSpriteExtra::create(spr, this, cb);
        btn->setPosition({x, y});
        m_buttonMenu->addChild(btn);
    };

    float cx = winSize.width / 2;
    float cy = winSize.height / 2;

    makeBtn("Toggle HUD", "GJ_button_01.png", cx - 78.0f, cy + 5.0f, menu_selector(ControlPopup::onToggleHud));
    makeBtn("Record Run", "GJ_button_06.png", cx + 78.0f, cy + 5.0f, menu_selector(ControlPopup::onToggleRecord));
    makeBtn("Auto-Count", "GJ_button_02.png", cx - 78.0f, cy - 35.0f, menu_selector(ControlPopup::onAutoCount));
    makeBtn("Replay HUD", "GJ_button_01.png", cx + 78.0f, cy - 35.0f, menu_selector(ControlPopup::onReplay));
    makeBtn("Clear Data", "GJ_button_05.png", cx - 78.0f, cy - 75.0f, menu_selector(ControlPopup::onClear));
    makeBtn("Close", "GJ_button_04.png", cx + 78.0f, cy - 75.0f, menu_selector(ControlPopup::onClose));

    this->setKeypadEnabled(true);
    this->setTouchEnabled(true);
    refreshLabels();
    return true;
}

void ControlPopup::refreshLabels() {
    auto& eng = CounterEngine::get();
    bool hudOn = Mod::get()->getSettingValue<bool>("enabled");
    m_statusLabel->setString(fmt::format("Mode: {}  |  HUD: {}", eng.getStatusText(), hudOn ? "ON" : "OFF").c_str());
    m_infoLabel->setString(
        fmt::format(
            "Recorded Inputs: {}  |  Counted: {}",
            eng.getRecordedCount(),
            eng.hasCountedWindows() ? "YES" : "NO"
        ).c_str()
    );
}

void ControlPopup::onToggleHud(CCObject*) {
    bool cur = Mod::get()->getSettingValue<bool>("enabled");
    Mod::get()->setSettingValue<bool>("enabled", !cur);
    refreshLabels();
}

void ControlPopup::onToggleRecord(CCObject*) {
    auto& eng = CounterEngine::get();
    if (eng.getMode() == CounterMode::Recording) {
        eng.stopRecording();
    } else {
        eng.startRecording();
        if (auto* pl = PlayLayer::get()) {
            pl->resetLevel();
        }
    }
    refreshLabels();
}

void ControlPopup::onAutoCount(CCObject*) {
    auto& eng = CounterEngine::get();
    if (eng.getMode() == CounterMode::AutoCounting) {
        eng.stopAutoCount();
        refreshLabels();
        return;
    }
    auto* pl = PlayLayer::get();
    if (!eng.startAutoCount(pl)) {
        FLAlertLayer::create(
            "5ubinmp4 Counter",
            "No recorded inputs yet! Press <cr>Record Run</c>, beat or play the section, then press <cb>Auto-Count</c>.",
            "OK"
        )->show();
        return;
    }
    refreshLabels();
}

void ControlPopup::onReplay(CCObject*) {
    auto& eng = CounterEngine::get();
    if (eng.getMode() == CounterMode::Replaying) {
        eng.stopReplay();
        refreshLabels();
        return;
    }
    auto* pl = PlayLayer::get();
    if (!eng.startReplay(pl)) {
        FLAlertLayer::create(
            "5ubinmp4 Counter",
            "No recorded run found for this level yet!",
            "OK"
        )->show();
        return;
    }
    refreshLabels();
}

void ControlPopup::onClear(CCObject*) {
    CounterEngine::get().clearRecordedData();
    refreshLabels();
}

void ControlPopup::onClose(CCObject*) {
    this->removeFromParentAndCleanup(true);
}

void ControlPopup::keyBackClicked() {
    onClose(nullptr);
}
