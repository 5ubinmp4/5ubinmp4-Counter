#pragma once

#include <Geode/Geode.hpp>

class ControlPopup : public FLAlertLayer {
public:
    static ControlPopup* create();
    bool init() override;
    void keyBackClicked() override;

private:
    void refreshLabels();
    void onToggleHud(cocos2d::CCObject*);
    void onToggleRecord(cocos2d::CCObject*);
    void onAutoCount(cocos2d::CCObject*);
    void onReplay(cocos2d::CCObject*);
    void onClear(cocos2d::CCObject*);
    void onClose(cocos2d::CCObject*);

    cocos2d::CCLabelBMFont* m_statusLabel = nullptr;
    cocos2d::CCLabelBMFont* m_infoLabel = nullptr;
};
