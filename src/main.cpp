#include <Geode/Geode.hpp>
#include <Geode/modify/PlayLayer.hpp>

using namespace geode::prelude;

class $modify(NHPlayLayer, PlayLayer) {
    struct Fields {
        float showTime = 0.f;
        bool visible = false;
        bool touched = false;
    };

    void hideHitboxes() {
        m_isDebugDrawEnabled = false;
        if (m_debugDrawNode) {
            m_debugDrawNode->clear();
            m_debugDrawNode->setVisible(false);
        }
        m_fields->visible = false;
    }

    void resetLevel() {
        m_fields->showTime = 0.f;
        m_fields->touched = false;
        if (m_fields->visible) this->hideHitboxes();
        PlayLayer::resetLevel();
    }

    void destroyPlayer(PlayerObject* player, GameObject* object) {
        if (object == m_anticheatSpike) {
            PlayLayer::destroyPlayer(player, object);
            return;
        }
        m_fields->showTime = 0.1f;
        m_fields->touched = true;
    }

    void postUpdate(float dt) {
        PlayLayer::postUpdate(dt);
        auto fields = m_fields.self();

        if (fields->showTime > 0.f) {
            if (!m_debugDrawNode) return;
            fields->showTime -= dt;
            fields->visible = true;
            m_isDebugDrawEnabled = true;
            m_debugDrawNode->setVisible(true);
            this->updateDebugDraw();
        } else if (fields->visible) {
            this->hideHitboxes();
        }
    }

    void levelComplete() {
        bool testMode = m_isTestMode;
        if (m_fields->touched) m_isTestMode = true;
        PlayLayer::levelComplete();
        m_isTestMode = testMode;
    }
};
