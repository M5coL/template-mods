#include <Geode/Geode.hpp>
#include <Geode/ui/OverlayManager.hpp>
#include <Geode/modify/MenuLayer.hpp>
#include <Geode/modify/PlayLayer.hpp>
#include <Geode/modify/PlayerObject.hpp>
#include <Geode/modify/GJBaseGameLayer.hpp>
#include <Geode/modify/HardStreak.hpp>
#include <Geode/modify/GameManager.hpp>
#include <Geode/modify/AchievementNotifier.hpp>
#include <Geode/modify/CCKeyboardDispatcher.hpp>

using namespace geode::prelude;

static bool isOn(char const* key) {
    return Mod::get()->getSavedValue<bool>(key, false);
}
static int speed() {
    return Mod::get()->getSavedValue<int>("speed", 100);
}
static bool cheating() {
    return isOn("noclip") || isOn("jump-hack") || isOn("safe-mode") || speed() != 100;
}
static void applySpeed() {
    CCDirector::sharedDirector()->getScheduler()->setTimeScale(speed() / 100.f);
}
static bool typing(CCNode* node) {
    if (auto input = typeinfo_cast<CCTextInputNode*>(node)) {
        if (input->m_selected) return true;
    }
    if (auto kids = node->getChildren()) {
        for (auto child : CCArrayExt<CCNode*>(kids)) {
            if (typing(child)) return true;
        }
    }
    return false;
}

class ModMenu : public CCLayerColor {
    static constexpr float W = 112.f;
    static constexpr float ROW = 17.f;
    static constexpr float BAR = 15.f;

    std::vector<CCNode*> m_windows;
    CCNode* m_dragging = nullptr;
    CCLabelBMFont* m_speedLabel = nullptr;

    static CCLabelBMFont* text(std::string const& str) {
        auto label = CCLabelBMFont::create(str.c_str(), "bigFont.fnt");
        label->limitLabelWidth(W - 8.f, .28f, .1f);
        return label;
    }

    CCNode* makeWindow(char const* title, CCPoint pos, int rows) {
        float h = BAR + rows * ROW + 4.f;
        auto win = CCNode::create();
        win->setContentSize({W, h});
        win->setPosition(pos - ccp(0.f, h));

        win->addChild(CCLayerColor::create({18, 18, 20, 235}, W, h));
        auto bar = CCLayerColor::create({45, 120, 215, 255}, W, BAR);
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

    void addToggle(CCNode* win, int row, std::string name, char const* key) {
        auto label = text((isOn(key) ? "[X] " : "[  ] ") + name);
        label->setColor(isOn(key) ? ccc3(80, 255, 120) : ccc3(255, 255, 255));
        this->addButton(win, label, {W / 2, rowY(win, row)}, [label, name, key] {
            bool value = !isOn(key);
            Mod::get()->setSavedValue(key, value);
            label->setString(((value ? "[X] " : "[  ] ") + name).c_str());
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
        float top = size.height - 6.f;

        auto player = this->makeWindow("Jogador", {4.f, top}, 11);
        this->addToggle(player, 0, "Noclip", "noclip");
        this->addToggle(player, 1, "Jump hack", "jump-hack");
        this->addToggle(player, 2, "Sem efeito morte", "no-death-fx");
        this->addToggle(player, 3, "Sem efeito spawn", "no-spawn-fx");
        this->addToggle(player, 4, "Esconder icone", "hide-player");
        this->addToggle(player, 5, "Icone arco-iris", "rainbow");
        this->addToggle(player, 6, "Sem circulos", "no-circles");
        this->addToggle(player, 7, "Sem circulo portal", "no-portal-circle");
        this->addToggle(player, 8, "Sem rastro", "no-trail");
        this->addToggle(player, 9, "Sem rastro wave", "no-wave-trail");
        this->addToggle(player, 10, "Sem pulso wave", "no-wave-pulse");

        auto level = this->makeWindow("Fase", {120.f, top}, 8);
        this->addToggle(level, 0, "Sem tentativas", "hide-attempts");
        this->addToggle(level, 1, "Sem porcentagem", "hide-percent");
        this->addToggle(level, 2, "Sem barra", "hide-bar");
        this->addToggle(level, 3, "Sem tremor", "no-shake");
        this->addToggle(level, 4, "Sem glitter", "no-glitter");
        this->addToggle(level, 5, "Sem espelho", "no-mirror");
        this->addToggle(level, 6, "Sem aviso recorde", "no-new-best");
        this->addToggle(level, 7, "Sem texto final", "no-end-text");

        auto extra = this->makeWindow("Extras", {236.f, top}, 5);
        this->addToggle(extra, 0, "Aviso de cheat", "indicator");
        this->addToggle(extra, 1, "Modo seguro", "safe-mode");
        this->addToggle(extra, 2, "Mostrar FPS", "show-fps");
        this->addToggle(extra, 3, "Mostrar %", "show-percent");
        this->addToggle(extra, 4, "Contar mortes", "show-deaths");

        auto spd = this->makeWindow("Velocidade", {352.f, top}, 6);
        m_speedLabel = CCLabelBMFont::create(fmt::format("{}%", speed()).c_str(), "bigFont.fnt");
        m_speedLabel->setScale(.35f);
        m_speedLabel->setPosition({W / 2, rowY(spd, 0)});
        spd->addChild(m_speedLabel);
        this->addButton(spd, text("- 10"), {30.f, rowY(spd, 1)}, [this] { this->setSpeed(speed() - 10); });
        this->addButton(spd, text("+ 10"), {82.f, rowY(spd, 1)}, [this] { this->setSpeed(speed() + 10); });
        this->addButton(spd, text("25%"), {30.f, rowY(spd, 2)}, [this] { this->setSpeed(25); });
        this->addButton(spd, text("50%"), {82.f, rowY(spd, 2)}, [this] { this->setSpeed(50); });
        this->addButton(spd, text("75%"), {30.f, rowY(spd, 3)}, [this] { this->setSpeed(75); });
        this->addButton(spd, text("150%"), {82.f, rowY(spd, 3)}, [this] { this->setSpeed(150); });
        this->addButton(spd, text("200%"), {30.f, rowY(spd, 4)}, [this] { this->setSpeed(200); });
        this->addButton(spd, text("300%"), {82.f, rowY(spd, 4)}, [this] { this->setSpeed(300); });
        this->addButton(spd, text("Normal"), {W / 2, rowY(spd, 5)}, [this] { this->setSpeed(100); });

        auto visual = this->makeWindow("Visual", {120.f, top - 159.f}, 4);
        this->addToggle(visual, 0, "Sem efeito spider", "no-spider-fx");
        this->addToggle(visual, 1, "Sem efeito final", "no-end-fx");
        this->addToggle(visual, 2, "Sem aviso conquista", "no-achievement");
        this->addToggle(visual, 3, "Auto pratica", "auto-practice");

        auto info = this->makeWindow("Info", {236.f, top - 108.f}, 2);
        this->addToggle(info, 0, "Mostrar relogio", "show-clock");
        this->addToggle(info, 1, "Mostrar tempo", "show-time");

        auto bypass = this->makeWindow("Bypass", {352.f, top - 125.f}, 2);
        this->addToggle(bypass, 0, "Todos os icones", "all-icons");
        this->addToggle(bypass, 1, "Todas as cores", "all-colors");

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

class PMButton : public CCNode {
    bool init() override {
        if (!CCNode::init()) return false;
        auto size = CCDirector::sharedDirector()->getWinSize();
        auto menu = CCMenu::create();
        menu->setPosition({0.f, 0.f});
        menu->setTouchPriority(-505);
        auto sprite = ButtonSprite::create("PM");
        sprite->setScale(.45f);
        auto btn = CCMenuItemExt::createSpriteExtra(sprite, [](auto) {
            ModMenu::toggle();
        });
        btn->setPosition({16.f, size.height / 2});
        menu->addChild(btn);
        this->addChild(menu);
        this->scheduleUpdate();
        return true;
    }

    void update(float) override {
        auto pl = PlayLayer::get();
        this->setVisible(!pl || pl->m_isPaused);
    }

public:
    static PMButton* create() {
        auto ret = new PMButton();
        if (ret->init()) {
            ret->autorelease();
            return ret;
        }
        delete ret;
        return nullptr;
    }
};

class $modify(CCKeyboardDispatcher) {
    bool dispatchKeyboardMSG(enumKeyCodes key, bool down, bool repeat, double time) {
        if (key == KEY_M && down && !repeat) {
            auto scene = CCDirector::sharedDirector()->getRunningScene();
            if (scene && !typing(scene)) {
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
        auto overlay = OverlayManager::get();
        if (!overlay->getChildByID("pm-button"_spr)) {
            auto button = PMButton::create();
            button->setID("pm-button"_spr);
            overlay->addChild(button);
        }
        return true;
    }
};

class $modify(GJBaseGameLayer) {
    void shakeCamera(float duration, float strength, float interval) {
        if (!isOn("no-shake")) GJBaseGameLayer::shakeCamera(duration, strength, interval);
    }

    void toggleFlipped(bool flip, bool noEffects) {
        GJBaseGameLayer::toggleFlipped(flip && !isOn("no-mirror"), noEffects);
    }
};

class $modify(PMPlayLayer, PlayLayer) {
    struct Fields {
        bool cheated = false;
        int deaths = 0;
        float hue = 0.f;
        float time = 0.f;
        CCLabelBMFont* indicator = nullptr;
        CCLabelBMFont* info = nullptr;
        GameObject* antiCheat = nullptr;
    };

    void setupHasCompleted() {
        PlayLayer::setupHasCompleted();
        if (isOn("auto-practice")) this->togglePracticeMode(true);
    }

    void showCompleteEffect() {
        if (!isOn("no-end-fx")) PlayLayer::showCompleteEffect();
    }

    void resetLevel() {
        m_fields->time = 0.f;
        m_fields->cheated = cheating();
        PlayLayer::resetLevel();
    }

    void postUpdate(float dt) {
        PlayLayer::postUpdate(dt);
        if (cheating()) m_fields->cheated = true;

        if (m_attemptLabel) m_attemptLabel->setVisible(!isOn("hide-attempts"));
        if (m_percentageLabel && isOn("hide-percent")) m_percentageLabel->setVisible(false);
        if (m_progressBar && isOn("hide-bar")) m_progressBar->setVisible(false);

        m_fields->hue += dt * .05f;
        float t = m_fields->hue;
        ccColor3B rainbow = ccc3(
            static_cast<GLubyte>(127 + 127 * std::sin(t)),
            static_cast<GLubyte>(127 + 127 * std::sin(t + 2.1f)),
            static_cast<GLubyte>(127 + 127 * std::sin(t + 4.2f))
        );

        for (PlayerObject* p : {m_player1, m_player2}) {
            if (!p) continue;
            if (isOn("rainbow")) p->setColor(rainbow);
            if (isOn("hide-player")) p->setVisible(false);
            if (isOn("no-trail") && p->m_regularTrail) p->m_regularTrail->setVisible(false);
            if (isOn("no-wave-trail") && p->m_waveTrail) p->m_waveTrail->setVisible(false);
        }

        auto size = CCDirector::sharedDirector()->getWinSize();
        if (!m_fields->indicator) {
            auto label = CCLabelBMFont::create("CHEAT", "bigFont.fnt");
            label->setScale(.3f);
            label->setColor({255, 70, 70});
            label->setPosition({25.f, 10.f});
            this->addChild(label, 1000);
            m_fields->indicator = label;

            auto info = CCLabelBMFont::create("", "bigFont.fnt");
            info->setScale(.3f);
            info->setAnchorPoint({0.f, 1.f});
            info->setPosition({5.f, size.height - 20.f});
            this->addChild(info, 1000);
            m_fields->info = info;
        }
        m_fields->indicator->setVisible(isOn("indicator") && m_fields->cheated);

        std::string str;
        float frame = CCDirector::sharedDirector()->getDeltaTime();
        if (isOn("show-fps") && frame > 0.f) str += fmt::format("FPS {:.0f}\n", 1.f / frame);
        if (isOn("show-percent")) str += fmt::format("{:.2f}%\n", this->getCurrentPercent());
        if (isOn("show-deaths")) str += fmt::format("Mortes {}\n", m_fields->deaths);
        m_fields->time += dt;
        if (isOn("show-time")) str += fmt::format("Tempo {:.1f}s\n", m_fields->time);
        if (isOn("show-clock")) {
            std::time_t now = std::time(nullptr);
            char buffer[16] = {};
            std::strftime(buffer, sizeof(buffer), "%H:%M", std::localtime(&now));
            str += buffer;
        }
        m_fields->info->setString(str.c_str());
    }

    void toggleGlitter(bool visible) {
        PlayLayer::toggleGlitter(visible && !isOn("no-glitter"));
    }

    void spawnCircle() {
        if (!isOn("no-circles")) PlayLayer::spawnCircle();
    }

    void showCompleteText() {
        if (!isOn("no-end-text")) PlayLayer::showCompleteText();
    }

    void showNewBest(bool newReward, int orbs, int diamonds, bool demonKey, bool noRetry, bool noTitle) {
        if (!isOn("no-new-best")) {
            PlayLayer::showNewBest(newReward, orbs, diamonds, demonKey, noRetry, noTitle);
        }
    }

    void destroyPlayer(PlayerObject* player, GameObject* object) {
        if (!m_fields->antiCheat) m_fields->antiCheat = object;
        bool real = object != m_fields->antiCheat;
        if (real && isOn("noclip")) {
            m_fields->cheated = true;
            return;
        }
        if (real) m_fields->deaths++;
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
    bool pushButton(PlayerButton button) {
        if (isOn("jump-hack") && button == PlayerButton::Jump && PlayLayer::get()) {
            m_isOnGround = true;
        }
        return PlayerObject::pushButton(button);
    }

    void playSpiderDashEffect(CCPoint from, CCPoint to) {
        if (!isOn("no-spider-fx")) PlayerObject::playSpiderDashEffect(from, to);
    }

    void playDeathEffect() {
        if (!isOn("no-death-fx")) PlayerObject::playDeathEffect();
    }

    void playSpawnEffect() {
        if (!isOn("no-spawn-fx")) PlayerObject::playSpawnEffect();
    }

    void spawnCircle() {
        if (!isOn("no-circles")) PlayerObject::spawnCircle();
    }

    void spawnDualCircle() {
        if (!isOn("no-circles")) PlayerObject::spawnDualCircle();
    }

    void spawnScaleCircle() {
        if (!isOn("no-circles")) PlayerObject::spawnScaleCircle();
    }

    void spawnPortalCircle(ccColor3B color, float radius) {
        if (!isOn("no-portal-circle")) PlayerObject::spawnPortalCircle(color, radius);
    }
};

class $modify(HardStreak) {
    void updateStroke(float dt) {
        if (isOn("no-wave-pulse")) m_pulseSize = 1.f;
        HardStreak::updateStroke(dt);
    }
};

class $modify(GameManager) {
    bool isIconUnlocked(int id, IconType type) {
        return isOn("all-icons") || GameManager::isIconUnlocked(id, type);
    }

    bool isColorUnlocked(int id, UnlockType type) {
        return isOn("all-colors") || GameManager::isColorUnlocked(id, type);
    }
};

class $modify(AchievementNotifier) {
    void notifyAchievement(char const* title, char const* desc, char const* icon, bool quest) {
        if (!isOn("no-achievement")) {
            AchievementNotifier::notifyAchievement(title, desc, icon, quest);
        }
    }
};
