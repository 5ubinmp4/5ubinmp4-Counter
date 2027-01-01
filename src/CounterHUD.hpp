#pragma once

#include <Geode/Geode.hpp>
#include <array>

class CounterHUD : public cocos2d::CCNode {
public:
    static CounterHUD* create();
    bool init() override;
    void refresh();

    static void spawnWorldMarker(PlayLayer* pl, cocos2d::CCPoint worldPos, int windowFrames);
    static void clearWorldMarkers(PlayLayer* pl);

private:
    static cocos2d::ccColor3B colorForWindow(int f);

    cocos2d::CCLabelBMFont* m_titleLabel = nullptr;
    std::array<cocos2d::CCLabelBMFont*, 10> m_bucketLabels{};

    cocos2d::CCLabelBMFont* m_rawTitleLabel = nullptr;
    cocos2d::CCLabelBMFont* m_rawValueLabel = nullptr;

    cocos2d::CCLabelBMFont* m_lastWindowLabel = nullptr;
    cocos2d::CCLabelBMFont* m_metaLabel = nullptr;
};
