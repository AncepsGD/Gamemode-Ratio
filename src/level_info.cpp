#include "gamemode_ratio.hpp"

#include <Geode/modify/LevelInfoLayer.hpp>

class $modify(GamemodeInfoLayer, LevelInfoLayer)
{
    struct Fields
    {
        FLAlertLayer *ratioAlert = nullptr;
    };

    bool init(GJGameLevel *level, bool challenge)
    {
        if (!LevelInfoLayer::init(level, challenge))
            return false;

        auto sprite = CircleButtonSprite::createWithSprite(
            "icon.png"_spr,
            .8f,
            CircleBaseColor::Green,
            CircleBaseSize::MediumAlt);
        auto button = CCMenuItemSpriteExtra::create(
            sprite, this, menu_selector(GamemodeInfoLayer::onGamemodeRatio));
        button->setID("gamemode-ratio-button"_spr);

        auto menu = this->getChildByID("left-side-menu");
        if (menu)
        {
            menu->addChild(button);
            menu->updateLayout();
        }
        else
        {
            auto fallback = CCMenu::create();
            auto winSize = CCDirector::sharedDirector()->getWinSize();
            fallback->setPosition({winSize.width - 30.f, winSize.height / 2.f});
            fallback->addChild(button);
            this->addChild(fallback);
        }
        return true;
    }

    void onGamemodeRatio(CCObject *)
    {
        if (!m_level)
        {
            FLAlertLayer::create("Gamemode Ratio", "No level is loaded.", "OK")->show();
            return;
        }
        auto result = gamemode_ratio::analyse(m_level->m_levelString);
        if (!result.valid)
        {
            auto message = fmt::format(
                "Level data is not available yet. Wait for the download to finish and try again.\n\nReason: {}",
                result.failureReason);
            FLAlertLayer::create("Gamemode Ratio", message.c_str(), "OK")->show();
            return;
        }

        m_fields->ratioAlert = FLAlertLayer::create(
            this,
            "Gamemode Ratio",
            gamemode_ratio::describe(result),
            "OK",
            "Copy",
            420.f,
            false,
            280.f,
            .8f);
        gamemode_ratio::colorizeLabels(m_fields->ratioAlert);
        m_fields->ratioAlert->show();
    }

    void FLAlert_Clicked(FLAlertLayer *layer, bool btn2)
    {
        if (layer != m_fields->ratioAlert || !btn2)
        {
            LevelInfoLayer::FLAlert_Clicked(layer, btn2);
            return;
        }

        auto result = gamemode_ratio::analyse(m_level->m_levelString);
        if (result.valid)
            PlatformToolbox::copyToClipboard(gamemode_ratio::condensed(result));
        m_fields->ratioAlert = nullptr;
    }
};
