#include <Geode/Geode.hpp>
#include <Geode/modify/CCMouseDispatcher.hpp>
#include <Geode/modify/PlayLayer.hpp>
#include <algorithm>
#include <cmath>

using namespace geode::prelude;

static constexpr float ZOOM_MIN = 0.5f;
static constexpr float ZOOM_MAX = 5.0f;
static constexpr float ZOOM_PAS = 1.15f;

static void resetZoom(PlayLayer* layer) {
    layer->setScale(1.f);
    layer->setPosition({0.f, 0.f});
}

// Zoome vers le curseur de la souris
static void zoomer(PlayLayer* layer, float facteur) {
    float ancien = layer->getScale();
    float nouveau = std::clamp(ancien * facteur, ZOOM_MIN, ZOOM_MAX);

    // Revient pile a x1 quand on le traverse
    if ((ancien - 1.f) * (nouveau - 1.f) < 0.f || std::abs(nouveau - 1.f) < 0.01f) {
        nouveau = 1.f;
    }

    auto centre = CCDirector::get()->getWinSize() / 2;
    auto souris = getMousePos();
    auto ecart = souris - ccp(centre.width, centre.height);
    auto pos = ecart - (ecart - layer->getPosition()) * (nouveau / ancien);

    // Empeche de sortir de l'image quand on zoome
    float maxX = centre.width * std::max(nouveau - 1.f, 0.f);
    float maxY = centre.height * std::max(nouveau - 1.f, 0.f);
    pos.x = std::clamp(pos.x, -maxX, maxX);
    pos.y = std::clamp(pos.y, -maxY, maxY);

    layer->setScale(nouveau);
    layer->setPosition(pos);

    // Cache le menu pause tant qu'on est zoome
    if (auto menu = CCScene::get()->getChildByType<PauseLayer>(0)) {
        menu->setVisible(nouveau == 1.f);
    }
}

class $modify(CCMouseDispatcher) {
    bool dispatchScrollMSG(float y, float x) {
        auto layer = PlayLayer::get();
        if (layer && y != 0.f) {
            bool enPause = CCScene::get()->getChildByType<PauseLayer>(0) != nullptr;
            bool mort = layer->m_player1 && layer->m_player1->m_isDead;
            if (enPause || mort) {
                zoomer(layer, y < 0.f ? ZOOM_PAS : 1.f / ZOOM_PAS);
                return true;
            }
        }
        return CCMouseDispatcher::dispatchScrollMSG(y, x);
    }
};

class $modify(PlayLayer) {
    // Si on a zoome a la mort, on bloque le respawn automatique
    void delayedResetLevel() {
        if (std::abs(this->getScale() - 1.f) > 0.01f) return;
        PlayLayer::delayedResetLevel();
    }

    void resetLevel() {
        resetZoom(this);
        PlayLayer::resetLevel();
    }

    void resume() {
        // Apres une mort, on garde le zoom
        if (!(m_player1 && m_player1->m_isDead)) resetZoom(this);
        PlayLayer::resume();
    }
};
