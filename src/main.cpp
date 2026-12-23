#include <Geode/Geode.hpp>
#include <Geode/modify/PlayLayer.hpp>
#include <Geode/modify/PauseLayer.hpp>
#include <algorithm>
#include <cmath>

using namespace geode::prelude;

static bool isOn() {
    return Mod::get()->getSavedValue<bool>("enabled", true);
}

static void drawBox(CCDrawNode* draw, CCRect r, ccColor4F color) {
    CCPoint points[4] = {
        { r.getMinX(), r.getMinY() }, { r.getMaxX(), r.getMinY() },
        { r.getMaxX(), r.getMaxY() }, { r.getMinX(), r.getMaxY() }
    };
    draw->drawPolygon(points, 4, { 0, 0, 0, 0 }, 0.5f, color);
}

class $modify(NHPlayLayer, PlayLayer) {
    struct Fields {
        CCDrawNode* draw = nullptr;
        float showTime = 0.f;
        bool touched = false;
    };

    static void onModify(auto& self) {
        (void) self.setHookPriorityPre("PlayLayer::destroyPlayer", Priority::Early);
    }

    void resetLevel() {
        m_fields->showTime = 0.f;
        m_fields->touched = false;
        if (m_fields->draw) m_fields->draw->clear();
        PlayLayer::resetLevel();
    }

    void destroyPlayer(PlayerObject* player, GameObject* object) {
        if (!isOn() || object == m_anticheatSpike) {
            PlayLayer::destroyPlayer(player, object);
            return;
        }
        m_fields->showTime = 0.1f;
        m_fields->touched = true;
    }

    void drawHitboxes() {
        auto draw = m_fields->draw;
        draw->clear();
        float px = m_player1->getPositionX();

        for (auto obj : CCArrayExt<GameObject*>(m_objects)) {
            // Solo lo cercano, para que no baje el rendimiento
            if (std::abs(obj->getPositionX() - px) > 700.f) continue;
            auto type = obj->m_objectType;
            if (type == GameObjectType::Decoration || type == GameObjectType::Modifier) continue;

            ccColor4F color = { 0.f, 1.f, 0.f, 1.f };
            if (type == GameObjectType::Hazard || type == GameObjectType::AnimatedHazard) {
                color = { 1.f, 0.f, 0.f, 1.f };
            } else if (type == GameObjectType::Solid || type == GameObjectType::Slope) {
                color = { 0.f, 0.4f, 1.f, 1.f };
            }

            if (obj->m_objectRadius > 0.f) {
                float radius = obj->m_objectRadius *
                    std::max(std::abs(obj->getScaleX()), std::abs(obj->getScaleY()));
                CCPoint circle[20];
                for (int i = 0; i < 20; i++) {
                    float a = i * 6.2831853f / 20.f;
                    circle[i] = obj->getPosition() + ccp(std::cos(a) * radius, std::sin(a) * radius);
                }
                draw->drawPolygon(circle, 20, { 0, 0, 0, 0 }, 0.5f, color);
            } else {
                drawBox(draw, obj->getObjectRect(), color);
            }
        }

        drawBox(draw, m_player1->getObjectRect(), { 1.f, 1.f, 0.f, 1.f });
        if (m_player2 && m_player2->isVisible()) {
            drawBox(draw, m_player2->getObjectRect(), { 1.f, 1.f, 0.f, 1.f });
        }
    }

    void postUpdate(float dt) {
        PlayLayer::postUpdate(dt);
        auto fields = m_fields.self();

        if (fields->showTime > 0.f) {
            if (!fields->draw) {
                fields->draw = CCDrawNode::create();
                m_objectLayer->addChild(fields->draw, 1000);
            }
            fields->showTime -= dt;
            this->drawHitboxes();
            if (fields->showTime <= 0.f) fields->draw->clear();
        }
    }

    void levelComplete() {
        bool testMode = m_isTestMode;
        if (m_fields->touched) m_isTestMode = true;
        PlayLayer::levelComplete();
        m_isTestMode = testMode;
    }
};

class $modify(NHPauseLayer, PauseLayer) {
    void customSetup() {
        PauseLayer::customSetup();

        auto sprite = ButtonSprite::create(isOn() ? "Noclip: ON" : "Noclip: OFF");
        sprite->setScale(0.6f);
        auto button = CCMenuItemSpriteExtra::create(
            sprite, this, menu_selector(NHPauseLayer::onToggle));
        button->setPosition({ 70.f, 30.f });

        auto menu = CCMenu::create();
        menu->setPosition({ 0.f, 0.f });
        menu->addChild(button);
        this->addChild(menu, 100);
    }

    void onToggle(CCObject* sender) {
        Mod::get()->setSavedValue("enabled", !isOn());
        auto sprite = ButtonSprite::create(isOn() ? "Noclip: ON" : "Noclip: OFF");
        sprite->setScale(0.6f);
        static_cast<CCMenuItemSpriteExtra*>(sender)->setNormalImage(sprite);
    }
};
