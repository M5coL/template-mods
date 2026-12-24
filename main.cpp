#include <Geode/Geode.hpp>
#include <Geode/modify/MenuLayer.hpp>
#include <Geode/modify/PauseLayer.hpp>
#include <Geode/modify/PlayLayer.hpp>
#include <Geode/modify/PlayerObject.hpp>
#include <Geode/modify/GJBaseGameLayer.hpp>
#include <Geode/modify/CCKeyboardDispatcher.hpp>

using namespace geode::prelude;

static bool isOn(char const* key) {
    return Mod::get()->getSavedValue<bool>(key, false);
}
static int speed() {
    return Mod::get()->getSavedValue<int>("speed", 100);
}
static bool cheating() {
    return isOn("noclip") || isOn("safe-mode") || speed() != 100;
}
static void applySpeed() {
    CCDirector::sharedDirector()->getScheduler()->setTimeScale(speed() / 100.f);
}

class ModMenu : public CCLayerColor {
    static constexpr float W = 108.f;
    static constexpr float ROW = 18.f;
    static constexpr float BAR = 15.f;

    std::vector<CCNode*> m_windows;
    CCNode* m_dragging = nullptr;
    CCLabelBMFont* m_speedLabel = nullptr;

    static CCLabelBMFont* text(char const* str) {
        auto label = CCLabelBMFont::create(str, "bigFont.fnt");
        label->limitLabelWidth(W - 10.f, .28f, .1f);
        return label;
    }

    CCNode* makeWindow(char const* title, CCPoint pos, int rows) {
        float h = BAR + rows * ROW + 4.f;
        auto win = CCNode::create();
        win->setContentSize({W, h});
        win->setPosition(pos - ccp(0.f, h));

        win->addChild(CCLayerColor::create({20, 20, 28, 235}, W, h));
        auto bar = CCLayerColor::create({90, 60, 200, 255}, W, BAR);
        bar->setPosition({0.f, h - BAR});
        win->addChild(bar);
        auto label = text(title);
        label->setPosition({W / 2, h - BAR / 2});
        win->addChild(label);

        auto menu = CCMenu::create();
        menu->setPosition({0.f, 0.f});
        menu->setTouchPriority(-501);
        menu->setID("items");
        win->addChild(menu);

        this->addChild(win);
        m_windows.push_back(win);
        return win;
    }

    static float rowY(CCNode* win, int row) {
        return win->getContentSize().height - BAR - ROW / 2 - row * ROW - 2.f;
    }

    void addButton(CCNode* win, CCNode* node, CCPoint pos, std::function<void()> fn) {
        auto btn = CCMenuItemExt::createSpriteExtra(node, [fn](auto) { fn(); });
        btn->setPosition(pos);
        win->getChildByID("items")->addChild(btn);
    }

    void addToggle(CCNode* win, int row, char const* name, char const* key) {
        auto label = text(name);
        label->setColor(isOn(key) ? ccc3(80, 255, 120) : ccc3(255, 255, 255));
        this->addButton(win, label, {W / 2, rowY(win, row)}, [label, key] {
            bool value = !isOn(key);
            Mod::get()->setSavedValue(key, value);
            label->setColor(value ? ccc3(80, 255, 120) : ccc3(255, 255, 255));
        });
    }

    void setSpeed(int value) {
        value = std::clamp(value, 10, 300);
        Mod::get()->setSavedValue("speed", value);
        m_speedLabel->setString(fmt::format("{}%", value).c_str());
        applySpeed();
    }

    bool init() override {
        if (!CCLayerColor::initWithColor({0, 0, 0, 90})) return false;
        auto size = CCDirector::sharedDirector()->getWinSize();
        float top = size.height - 40.f;

        auto player = this->makeWindow("Jogador", {5.f, top}, 6);
        this->addToggle(player, 0, "Noclip", "noclip");
        this->addToggle(player, 1, "Sem efeito morte", "no-death-fx");
        this->addToggle(player, 2, "Sem efeito spawn", "no-spawn-fx");
        this->addToggle(player, 3, "Esconder icone", "hide-player");
        this->addToggle(player, 4, "Sem rastro", "no-trail");
        this->addToggle(player, 5, "Sem rastro wave", "no-wave-trail");

        auto level = this->makeWindow("Fase", {118.f, top}, 6);
        this->addToggle(level, 0, "Sem tentativas", "hide-attempts");
        this->addToggle(level, 1, "Sem porcentagem", "hide-percent");
        this->addToggle(level, 2, "Sem barra", "hide-bar");
        this->addToggle(level, 3, "Sem tremor", "no-shake");
        this->addToggle(level, 4, "Sem glitter", "no-glitter");
        this->addToggle(level, 5, "Sem aviso recorde", "no-new-best");

        auto extra = this->makeWindow("Extras", {231.f, top}, 2);
        this->addToggle(extra, 0, "Aviso de cheat", "indicator");
        this->addToggle(extra, 1, "Modo seguro", "safe-mode");

        auto spd = this->makeWindow("Velocidade", {344.f, top}, 4);
        m_speedLabel = CCLabelBMFont::create(fmt::format("{}%", speed()).c_str(), "bigFont.fnt");
        m_speedLabel->setScale(.35f);
        m_speedLabel->setPosition({W / 2, rowY(spd, 0)});
        spd->addChild(m_speedLabel);
        this->addButton(spd, text("- 10"), {28.f, rowY(spd, 1)}, [this] { this->setSpeed(speed() - 10); });
        this->addButton(spd, text("+ 10"), {80.f, rowY(spd, 1)}, [this] { this->setSpeed(speed() + 10); });
        this->addButton(spd, text("50%"), {28.f, rowY(spd, 2)}, [this] { this->setSpeed(50); });
        this->addButton(spd, text("200%"), {80.f, rowY(spd, 2)}, [this] { this->setSpeed(200); });
        this->addButton(spd, text("Normal"), {W / 2, rowY(spd, 3)}, [this] { this->setSpeed(100); });

        auto closeMenu = CCMenu::create();
        closeMenu->setPosition({0.f, 0.f});
        closeMenu->setTouchPriority(-501);
        auto sprite = ButtonSprite::create("Fechar (M)");
        sprite->setScale(.5f);
        auto close = CCMenuItemExt::createSpriteExtra(sprite, [this](auto) {
            this->close();
        });
        close->setPosition({size.width / 2, 18.f});
        closeMenu->addChild(close);
        this->addChild(closeMenu);

        this->setTouchEnabled(true);
        this->setKeypadEnabled(true);
        return true;
    }

    void close() {
        this->removeFromParentAndCleanup(true);
    }

    void keyBackClicked() override {
        this->close();
    }

    void registerWithTouchDispatcher() override {
        CCDirector::sharedDirector()->getTouchDispatcher()->addTargetedDelegate(this, -500, true);
    }

    bool ccTouchBegan(CCTouch* touch, CCEvent*) override {
        m_dragging = nullptr;
        for (auto win : m_windows) {
            auto p = win->convertToNodeSpace(touch->getLocation());
            auto s = win->getContentSize();
            if (p.x >= 0 && p.x <= s.width && p.y >= s.height - BAR && p.y <= s.height) {
                m_dragging = win;
            }
        }
        return true;
    }

    void ccTouchMoved(CCTouch* touch, CCEvent*) override {
        if (m_dragging) {
            m_dragging->setPosition(m_dragging->getPosition() + touch->getDelta());
        }
    }

public:
    static void toggle() {
        auto scene = CCDirector::sharedDirector()->getRunningScene();
        if (!scene) return;
        if (auto old = scene->getChildByID("pocket-menu"_spr)) {
            old->removeFromParentAndCleanup(true);
            return;
        }
        auto ret = new ModMenu();
        if (ret->init()) {
            ret->autorelease();
            ret->setID("pocket-menu"_spr);
            scene->addChild(ret, 1000);
        }
        else delete ret;
    }
};

static void addOpenButton(CCNode* parent) {
    auto size = CCDirector::sharedDirector()->getWinSize();
    auto menu = CCMenu::create();
    menu->setPosition({0.f, 0.f});
    auto sprite = ButtonSprite::create("PM");
    sprite->setScale(.5f);
    auto btn = CCMenuItemExt::createSpriteExtra(sprite, [](auto) {
        ModMenu::toggle();
    });
    btn->setPosition({20.f, size.height - 18.f});
    menu->addChild(btn);
    parent->addChild(menu, 100);
}

class $modify(CCKeyboardDispatcher) {
    bool dispatchKeyboardMSG(enumKeyCodes key, bool down, bool repeat, double time) {
        // so no menu inicial e na fase, para nao atrapalhar quando digitar
        if (key == KEY_M && down && !repeat) {
            auto scene = CCDirector::sharedDirector()->getRunningScene();
            if (scene && (PlayLayer::get() || scene->getChildByType<MenuLayer>(0))) {
                ModMenu::toggle();
                return true;
            }
        }
        return CCKeyboardDispatcher::dispatchKeyboardMSG(key, down, repeat, time);
    }
};

class $modify(MenuLayer) {
    bool init() {
        if (!MenuLayer::init()) return false;
        applySpeed();
        addOpenButton(this);
        return true;
    }
};

class $modify(PauseLayer) {
    void customSetup() {
        PauseLayer::customSetup();
        addOpenButton(this);
    }
};

class $modify(GJBaseGameLayer) {
    void shakeCamera(float duration, float strength, float interval) {
        if (!isOn("no-shake")) GJBaseGameLayer::shakeCamera(duration, strength, interval);
    }
};

class $modify(PMPlayLayer, PlayLayer) {
    struct Fields {
        bool cheated = false;
        CCLabelBMFont* indicator = nullptr;
        GameObject* antiCheat = nullptr;
    };

    void resetLevel() {
        m_fields->cheated = cheating();
        PlayLayer::resetLevel();
    }

    void postUpdate(float dt) {
        PlayLayer::postUpdate(dt);
        if (cheating()) m_fields->cheated = true;

        if (m_attemptLabel) m_attemptLabel->setVisible(!isOn("hide-attempts"));
        if (m_percentageLabel && isOn("hide-percent")) m_percentageLabel->setVisible(false);
        if (m_progressBar && isOn("hide-bar")) m_progressBar->setVisible(false);

        for (PlayerObject* p : {m_player1, m_player2}) {
            if (!p) continue;
            if (isOn("hide-player")) p->setVisible(false);
            if (isOn("no-trail") && p->m_regularTrail) p->m_regularTrail->setVisible(false);
            if (isOn("no-wave-trail") && p->m_waveTrail) p->m_waveTrail->setVisible(false);
        }

        if (!m_fields->indicator) {
            auto label = CCLabelBMFont::create("CHEAT", "bigFont.fnt");
            label->setScale(.3f);
            label->setColor({255, 70, 70});
            label->setPosition({25.f, 10.f});
            this->addChild(label, 1000);
            m_fields->indicator = label;
        }
        m_fields->indicator->setVisible(isOn("indicator") && m_fields->cheated);
    }

    void toggleGlitter(bool visible) {
        PlayLayer::toggleGlitter(visible && !isOn("no-glitter"));
    }

    void showNewBest(bool newReward, int orbs, int diamonds, bool demonKey, bool noRetry, bool noTitle) {
        if (!isOn("no-new-best")) {
            PlayLayer::showNewBest(newReward, orbs, diamonds, demonKey, noRetry, noTitle);
        }
    }

    void destroyPlayer(PlayerObject* player, GameObject* object) {
        if (!m_fields->antiCheat) m_fields->antiCheat = object;
        if (object != m_fields->antiCheat && isOn("noclip")) {
            m_fields->cheated = true;
            return;
        }
        bool old = m_isTestMode;
        if (m_fields->cheated) m_isTestMode = true;
        PlayLayer::destroyPlayer(player, object);
        m_isTestMode = old;
    }

    void levelComplete() {
        bool old = m_isTestMode;
        if (m_fields->cheated || cheating()) m_isTestMode = true;
        PlayLayer::levelComplete();
        m_isTestMode = old;
    }
};

class $modify(PlayerObject) {
    void playDeathEffect() {
        if (!isOn("no-death-fx")) PlayerObject::playDeathEffect();
    }

    void playSpawnEffect() {
        if (!isOn("no-spawn-fx")) PlayerObject::playSpawnEffect();
    }
};
