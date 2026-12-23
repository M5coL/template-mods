#include <Geode/Geode.hpp>
#include <Geode/modify/MenuLayer.hpp>
#include <Geode/modify/PauseLayer.hpp>
#include <Geode/modify/PlayLayer.hpp>
#include <Geode/modify/PlayerObject.hpp>

using namespace geode::prelude;

static bool isOn(char const* key) {
    return Mod::get()->getSavedValue<bool>(key, false);
}
// velocidade em porcentagem (100 = normal)
static int speed() {
    return Mod::get()->getSavedValue<int>("speed", 100);
}
static bool cheating() {
    return isOn("noclip") || speed() != 100;
}
static void applySpeed() {
    CCDirector::sharedDirector()->getScheduler()->setTimeScale(speed() / 100.f);
}

class ModMenu : public CCLayerColor {
    std::vector<CCNode*> m_windows;
    CCNode* m_dragging = nullptr;
    CCLabelBMFont* m_speedLabel = nullptr;

    CCNode* makeWindow(char const* title, CCPoint pos, int rows) {
        float h = 26.f + rows * 26.f;
        auto win = CCNode::create();
        win->setContentSize({130.f, h});
        win->setPosition(pos - ccp(0.f, h));

        auto bg = CCLayerColor::create({20, 20, 28, 235}, 130.f, h);
        win->addChild(bg);
        auto bar = CCLayerColor::create({90, 60, 200, 255}, 130.f, 22.f);
        bar->setPosition({0.f, h - 22.f});
        win->addChild(bar);
        auto label = CCLabelBMFont::create(title, "bigFont.fnt");
        label->setScale(.4f);
        label->setPosition({65.f, h - 11.f});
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

    static CCLabelBMFont* text(char const* str) {
        auto label = CCLabelBMFont::create(str, "bigFont.fnt");
        label->limitLabelWidth(115.f, .4f, .1f);
        return label;
    }

    void addButton(CCNode* win, CCNode* node, CCPoint pos, std::function<void()> fn) {
        auto btn = CCMenuItemExt::createSpriteExtra(node, [fn](auto) { fn(); });
        btn->setPosition(pos);
        win->getChildByID("items")->addChild(btn);
    }

    void addToggle(CCNode* win, int row, char const* name, char const* key) {
        auto label = text(name);
        label->setColor(isOn(key) ? ccc3(80, 255, 120) : ccc3(255, 255, 255));
        float y = win->getContentSize().height - 36.f - row * 26.f;
        this->addButton(win, label, {65.f, y}, [label, key] {
            bool value = !isOn(key);
            Mod::get()->setSavedValue(key, value);
            label->setColor(value ? ccc3(80, 255, 120) : ccc3(255, 255, 255));
        });
    }

    void changeSpeed(int delta) {
        int value = std::clamp(speed() + delta, 10, 300);
        if (delta == 0) value = 100;
        Mod::get()->setSavedValue("speed", value);
        m_speedLabel->setString(fmt::format("{}%", value).c_str());
        applySpeed();
    }

    bool init() override {
        if (!CCLayerColor::initWithColor({0, 0, 0, 120})) return false;
        auto size = CCDirector::sharedDirector()->getWinSize();
        float top = size.height - 45.f;

        auto player = this->makeWindow("Jogador", {10.f, top}, 3);
        this->addToggle(player, 0, "Noclip", "noclip");
        this->addToggle(player, 1, "Sem efeito morte", "no-death-fx");
        this->addToggle(player, 2, "Esconder icone", "hide-player");

        auto level = this->makeWindow("Fase", {150.f, top}, 2);
        this->addToggle(level, 0, "Sem tentativas", "hide-attempts");
        this->addToggle(level, 1, "Aviso de cheat", "indicator");

        auto spd = this->makeWindow("Velocidade", {290.f, top}, 3);
        float h = spd->getContentSize().height;
        m_speedLabel = CCLabelBMFont::create(fmt::format("{}%", speed()).c_str(), "bigFont.fnt");
        m_speedLabel->setScale(.5f);
        m_speedLabel->setPosition({65.f, h - 36.f});
        spd->addChild(m_speedLabel);
        this->addButton(spd, text("- 10"), {35.f, h - 62.f}, [this] { this->changeSpeed(-10); });
        this->addButton(spd, text("+ 10"), {95.f, h - 62.f}, [this] { this->changeSpeed(10); });
        this->addButton(spd, text("Normal"), {65.f, h - 88.f}, [this] { this->changeSpeed(0); });

        auto closeMenu = CCMenu::create();
        closeMenu->setPosition({0.f, 0.f});
        closeMenu->setTouchPriority(-501);
        auto close = CCMenuItemExt::createSpriteExtra(ButtonSprite::create("Fechar"), [this](auto) {
            this->close();
        });
        close->setPosition({size.width / 2, 25.f});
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
            if (p.x >= 0 && p.x <= s.width && p.y >= s.height - 22.f && p.y <= s.height) {
                m_dragging = win;
            }
        }
        return true; // bloqueia toques no jogo atras
    }

    void ccTouchMoved(CCTouch* touch, CCEvent*) override {
        if (m_dragging) {
            m_dragging->setPosition(m_dragging->getPosition() + touch->getDelta());
        }
    }

public:
    static void open() {
        auto scene = CCDirector::sharedDirector()->getRunningScene();
        if (!scene || scene->getChildByID("pocket-menu"_spr)) return;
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
    auto btn = CCMenuItemExt::createSpriteExtra(ButtonSprite::create("PM"), [](auto) {
        ModMenu::open();
    });
    btn->setPosition({30.f, size.height - 25.f});
    menu->addChild(btn);
    parent->addChild(menu, 100);
}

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
        if (isOn("hide-player")) {
            if (m_player1) m_player1->setVisible(false);
            if (m_player2) m_player2->setVisible(false);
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

    void destroyPlayer(PlayerObject* player, GameObject* object) {
        // o primeiro "obstaculo" e o anticheat do jogo: deixar passar
        if (!m_fields->antiCheat) m_fields->antiCheat = object;
        if (object != m_fields->antiCheat && isOn("noclip")) {
            m_fields->cheated = true;
            return;
        }
        // modo seguro: com cheat, conta como teste e nao salva progresso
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
};
