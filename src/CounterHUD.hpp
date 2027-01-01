#pragma once

#include <Geode/Geode.hpp>

class CounterHUD : public cocos2d::CCNode {
public:
    static CounterHUD* create();
    bool init() override;
    void refresh();

private:
    cocos2d::CCLabelBMFont* m_headerLabel = nullptr;
    cocos2d::CCLabelBMFont* m_fp240Label = nullptr;
    cocos2d::CCLabelBMFont* m_fp120Label = nullptr;
    cocos2d::CCLabelBMFont* m_fp60Label = nullptr;
    cocos2d::CCLabelBMFont* m_metaLabel = nullptr;
    cocos2d::CCLabelBMFont* m_lastWindowLabel = nullptr;
};
