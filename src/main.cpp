#include <Geode/Geode.hpp>
#include <Geode/modify/GJBaseGameLayer.hpp>
#include <Geode/modify/PlayLayer.hpp>
#include <Geode/modify/PauseLayer.hpp>

#include "CounterEngine.hpp"
#include "CounterHUD.hpp"
#include "ControlPopup.hpp"

using namespace geode::prelude;

class $modify(CounterPlayLayer, PlayLayer) {
    struct Fields {
        CounterHUD* m_hud = nullptr;
    };

    bool init(GJGameLevel* level, bool dontCreateObjects) {
        if (!PlayLayer::init(level, dontCreateObjects)) {
            return false;
        }

        CounterEngine::get().onLevelInit(this);

        auto* hud = CounterHUD::create();
        if (hud) {
            this->addChild(hud, 200);
            m_fields->m_hud = hud;
        }
        return true;
    }

    void resetLevel() {
        PlayLayer::resetLevel();
        CounterEngine::get().onLevelReset(this);
        if (m_fields->m_hud) {
            m_fields->m_hud->refresh();
        }
    }

    void destroyPlayer(PlayerObject* player, GameObject* object) {
        if (object != m_anticheatSpike) {
            CounterEngine::get().onPlayerDeath(this);
        }
        PlayLayer::destroyPlayer(player, object);
        if (m_fields->m_hud) {
            m_fields->m_hud->refresh();
        }
    }

    void levelComplete() {
        CounterEngine::get().onLevelComplete(this);
        PlayLayer::levelComplete();
        if (m_fields->m_hud) {
            m_fields->m_hud->refresh();
        }
    }

    void onQuit() {
        CounterEngine::get().onLevelQuit();
        PlayLayer::onQuit();
    }

    void refreshCounterHud() {
        if (m_fields->m_hud) {
            m_fields->m_hud->refresh();
        }
    }
};

class $modify(CounterBaseGameLayer, GJBaseGameLayer) {
    void processCommands(float dt, bool isHalfTick, bool isLastTick) {
        if (!isHalfTick) {
            CounterEngine::get().onPhysicsStep(this, isHalfTick, isLastTick);
        }
        GJBaseGameLayer::processCommands(dt, isHalfTick, isLastTick);

        if (!isHalfTick) {
            if (auto* pl = static_cast<CounterPlayLayer*>(PlayLayer::get())) {
                pl->refreshCounterHud();
            }
        }
    }

    void handleButton(bool down, int button, bool isPlayer1) {
        CounterEngine::get().onHandleButton(this, down, button, isPlayer1);
        GJBaseGameLayer::handleButton(down, button, isPlayer1);
    }
};

class $modify(CounterPauseLayer, PauseLayer) {
    void customSetup() {
        PauseLayer::customSetup();

        auto* spr = ButtonSprite::create("5ubinmp4", 72, true, "bigFont.fnt", "GJ_button_01.png", 26.0f, 0.38f);
        auto* btn = CCMenuItemSpriteExtra::create(
            spr,
            this,
            menu_selector(CounterPauseLayer::onOpenCounterPanel)
        );
        btn->setID("5ubinmp4-counter-btn");

        if (auto* leftMenu = this->getChildByID("left-button-menu")) {
            leftMenu->addChild(btn);
            leftMenu->updateLayout();
        } else {
            auto* menu = CCMenu::create();
            menu->setPosition({48.0f, 44.0f});
            menu->addChild(btn);
            this->addChild(menu, 10);
        }
    }

    void onOpenCounterPanel(CCObject*) {
        if (auto* popup = ControlPopup::create()) {
            popup->show();
        }
    }
};
