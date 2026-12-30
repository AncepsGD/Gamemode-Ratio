#include "gamemode_ratio.hpp"

#include <Geode/modify/EditLevelLayer.hpp>

class $modify(GamemodeEditLevelLayer, EditLevelLayer)
{
    struct Fields
    {
        FLAlertLayer *ratioAlert = nullptr;
    };

    bool init(GJGameLevel *level)
    {
        if (!EditLevelLayer::init(level))
            return false;

        auto button = CCMenuItemSpriteExtra::create(
            CircleButtonSprite::createWithSprite(
                "icon.png"_spr,
                .8f,
                CircleBaseColor::Green,
                CircleBaseSize::Small),
            this,
            menu_selector(GamemodeEditLevelLayer::onGamemodeRatio));
        button->setID("gamemode-ratio-editor-button"_spr);

        auto menu = this->getChildByID("folder-menu");
        if (menu)
        {
            menu->addChild(button);
            menu->updateLayout();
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
            EditLevelLayer::FLAlert_Clicked(layer, btn2);
            return;
        }

        auto result = gamemode_ratio::analyse(m_level->m_levelString);
        if (result.valid)
            PlatformToolbox::copyToClipboard(gamemode_ratio::condensed(result));
        m_fields->ratioAlert = nullptr;
    }
};
