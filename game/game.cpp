#include "game.h"
#include <optional>

#include "Data/VariantData.h"
#include "Systems/SpawnManager.h"
#include "Mechanics/Progression.h"

#include <algorithm>
#include <cmath>
#include <fstream>
#include <iostream>

Game::Game()
    : window(sf::VideoMode({1280, 720}), "The Story of Stick"),
      screen(Screen::MainMenu),
      fontLoaded(false),
      pet("Ember", 4, 1),
      selectedEnemy(0),
      highestFloor(1),
      animationTime(0.0f),
      combatState(CombatState::PlayerIdle),
      combatTimer(0.0f),
      damageDealt(false),
      currentAttackerIndex(-1),
      playerHitFlash(0.0f),
      floorBannerTimer(0.0f),
      playerDisplayHP(0.0f),
      frozenTurns(0),
      poisonTurns(0),
      enemyActionSkipped(false) {

    window.setFramerateLimit(60);

    // CachyOS / Arch Linux Font Path
    fontLoaded = font.openFromFile(
        "/usr/share/fonts/TTF/DejaVuSans.ttf"
    );

    message = fontLoaded
        ? "Escape the 2D world."
        : "Font missing: check your Linux font path.";
}

void Game::run() {
    sf::Clock clock;

    while (window.isOpen()) {
        float deltaTime = clock.restart().asSeconds();

        processEvents();
        update(deltaTime);
        render();
    }
}

void Game::processEvents() {
    while (const std::optional event = window.pollEvent()) {
        if (event->is<sf::Event::Closed>()) {
            window.close();
        }

        if (const auto* mouse = event->getIf<sf::Event::MouseButtonReleased>()) {
            if (mouse->button == sf::Mouse::Button::Left) {
                handleClick({
                    static_cast<float>(mouse->position.x),
                    static_cast<float>(mouse->position.y)
                });
            }
        }
    }
}

void Game::update(float deltaTime) {
    animationTime += deltaTime;
    updateCombat(deltaTime);
    updateEffects(deltaTime);
}

// -----------------------------------------------------------
// Effects: damage numbers, hit flashes, ghosts, smooth HP bars
// -----------------------------------------------------------

void Game::spawnDamageNumber(const std::string& text,
                             float x, float y,
                             const sf::Color& color,
                             unsigned int size) {
    damageNumbers.push_back({text, {x, y}, 1.0f, color, size});
}

void Game::updateEffects(float deltaTime) {
    // Damage numbers float up and fade
    for (auto& d : damageNumbers) {
        d.life -= deltaTime;
        d.pos.y -= 45.0f * deltaTime;
    }
    damageNumbers.erase(
        std::remove_if(damageNumbers.begin(), damageNumbers.end(),
            [](const DamageNumber& d) { return d.life <= 0.0f; }),
        damageNumbers.end());

    // Hit flashes decay
    if (playerHitFlash > 0.0f) playerHitFlash -= deltaTime;
    for (auto& f : enemyHitFlashes) {
        if (f > 0.0f) f -= deltaTime;
    }

    // Defeated enemies fade out
    for (auto& g : ghosts) {
        g.life -= deltaTime;
    }
    ghosts.erase(
        std::remove_if(ghosts.begin(), ghosts.end(),
            [](const DefeatedGhost& g) { return g.life <= 0.0f; }),
        ghosts.end());

    // Floor banner countdown
    if (floorBannerTimer > 0.0f) floorBannerTimer -= deltaTime;

    // Smoothed (lerped) health bar values
    if (player) {
        float target = static_cast<float>(player->getCurrentHP());
        playerDisplayHP += (target - playerDisplayHP)
                         * std::min(1.0f, deltaTime * 6.0f);
        if (std::abs(target - playerDisplayHP) < 0.5f) {
            playerDisplayHP = target;
        }
    }

    if (enemyDisplayHP.size() != enemies.size()) {
        enemyDisplayHP.resize(enemies.size());
        enemyHitFlashes.resize(enemies.size(), 0.0f);
        for (size_t i = 0; i < enemies.size(); ++i) {
            enemyDisplayHP[i] = static_cast<float>(enemies[i]->getCurrentHP());
        }
    }
    for (size_t i = 0; i < enemies.size(); ++i) {
        float target = static_cast<float>(enemies[i]->getCurrentHP());
        enemyDisplayHP[i] += (target - enemyDisplayHP[i])
                            * std::min(1.0f, deltaTime * 6.0f);
        if (std::abs(target - enemyDisplayHP[i]) < 0.5f) {
            enemyDisplayHP[i] = target;
        }
    }
}

// -----------------------------------------------------------
// Drawing helpers
// -----------------------------------------------------------

void Game::drawText(const std::string& value,
                    float x, float y, unsigned int size) {
    drawTextCentered(value, x, y, size, sf::Color(235, 235, 245));
}

void Game::drawTextCentered(const std::string& value,
                           float x, float y, unsigned int size,
                           const sf::Color& color) {
    if (!fontLoaded) return;

    sf::Text text(font, value, size);
    text.setFillColor(color);
    text.setPosition({x, y});
    window.draw(text);
}

// Text whose CENTER is at (centerX, centerY)
void Game::drawTextMiddle(const std::string& value,
                          float centerX, float centerY, unsigned int size,
                          const sf::Color& color) {
    if (!fontLoaded) return;

    sf::Text text(font, value, size);
    sf::FloatRect b = text.getLocalBounds();
    text.setOrigin({b.position.x + b.size.x / 2.0f,
                    b.position.y + b.size.y / 2.0f});
    text.setPosition({centerX, centerY});
    text.setFillColor(color);
    window.draw(text);
}

// Shared scene behind the main menu and class selection:
// a green field with a medieval tower on the right side.
void Game::drawMenuBackground() {
    // Sky and sun
    sf::RectangleShape sky({1280.0f, 430.0f});
    sky.setFillColor(sf::Color(140, 205, 240));
    window.draw(sky);

    sf::CircleShape sun(42.0f);
    sun.setFillColor(sf::Color(255, 235, 165));
    sun.setPosition({120.0f, 75.0f});
    window.draw(sun);

    // Distant hills on the horizon
    sf::ConvexShape hill1;
    hill1.setPointCount(3);
    hill1.setPoint(0, {0.0f, 430.0f});
    hill1.setPoint(1, {190.0f, 350.0f});
    hill1.setPoint(2, {400.0f, 430.0f});
    hill1.setFillColor(sf::Color(80, 150, 85));
    window.draw(hill1);

    sf::ConvexShape hill2;
    hill2.setPointCount(3);
    hill2.setPoint(0, {260.0f, 430.0f});
    hill2.setPoint(1, {480.0f, 365.0f});
    hill2.setPoint(2, {720.0f, 430.0f});
    hill2.setFillColor(sf::Color(70, 140, 78));
    window.draw(hill2);

    // Green field
    sf::RectangleShape field({1280.0f, 290.0f});
    field.setFillColor(sf::Color(100, 180, 90));
    field.setPosition({0.0f, 430.0f});
    window.draw(field);

    // Medieval tower on the right side
    const float towerX = 880.0f;
    const float towerW = 300.0f;

    sf::RectangleShape tower({towerW, 540.0f});
    tower.setFillColor(sf::Color(138, 132, 126));
    tower.setOutlineThickness(3.0f);
    tower.setOutlineColor(sf::Color(88, 83, 78));
    tower.setPosition({towerX, 180.0f});
    window.draw(tower);

    // Battlements along the top
    for (int i = 0; i < 5; ++i) {
        sf::RectangleShape block({48.0f, 36.0f});
        block.setFillColor(sf::Color(138, 132, 126));
        block.setOutlineThickness(3.0f);
        block.setOutlineColor(sf::Color(88, 83, 78));
        block.setPosition({towerX + 6.0f + i * 58.0f, 144.0f});
        window.draw(block);
    }

    // Flag on top of the tower
    sf::RectangleShape pole({4.0f, 66.0f});
    pole.setFillColor(sf::Color(90, 65, 40));
    pole.setPosition({towerX + towerW / 2.0f - 2.0f, 78.0f});
    window.draw(pole);

    sf::ConvexShape flag;
    flag.setPointCount(3);
    flag.setPoint(0, {towerX + towerW / 2.0f + 2.0f, 78.0f});
    flag.setPoint(1, {towerX + towerW / 2.0f + 62.0f, 95.0f});
    flag.setPoint(2, {towerX + towerW / 2.0f + 2.0f, 112.0f});
    flag.setFillColor(sf::Color(200, 60, 55));
    window.draw(flag);

    // Arrow-slit window
    sf::RectangleShape slit({16.0f, 42.0f});
    slit.setFillColor(sf::Color(45, 40, 45));
    slit.setPosition({towerX + towerW / 2.0f - 8.0f, 205.0f});
    window.draw(slit);

    // Arched wooden door at the base
    sf::CircleShape arch(46.0f);
    arch.setFillColor(sf::Color(88, 58, 36));
    arch.setPosition({towerX + towerW / 2.0f - 46.0f, 578.0f});
    window.draw(arch);

    sf::RectangleShape door({92.0f, 100.0f});
    door.setFillColor(sf::Color(88, 58, 36));
    door.setPosition({towerX + towerW / 2.0f - 46.0f, 620.0f});
    window.draw(door);
}

// A thick line segment: used for arms, legs and bow limbs,
// so hands and legs are the same thickness as the body.
void Game::drawLimb(float x1, float y1, float x2, float y2,
                    float thickness, const sf::Color& color) {
    float dx = x2 - x1;
    float dy = y2 - y1;
    float len = std::sqrt(dx * dx + dy * dy);
    if (len <= 0.0f) return;

    sf::RectangleShape limb({len, thickness});
    limb.setOrigin({0.0f, thickness / 2.0f});
    limb.setPosition({x1, y1});
    limb.setRotation(sf::degrees(std::atan2(dy, dx) * 180.0f / 3.14159265f));
    limb.setFillColor(color);
    window.draw(limb);
}

// Painted zone scene behind the battle, game over and victory screens.
void Game::drawBattleBackground() {
    if (!player) return;
    int floor = player->getFloor();

    if (floor <= 3) {
        // ---------------- Volcanic Depths: broken walls and lava ----------------
        sf::RectangleShape base({1280.0f, 720.0f});
        base.setFillColor(sf::Color(42, 20, 22));
        window.draw(base);

        // Broken wall along the horizon
        for (int i = 0; i < 9; ++i) {
            float bh = 80.0f + static_cast<float>((i * 37) % 90);
            float bx = i * 145.0f;
            sf::RectangleShape block({148.0f, bh});
            block.setFillColor(sf::Color(72, 38, 36));
            block.setPosition({bx, 420.0f - bh});
            window.draw(block);
            sf::ConvexShape jag;
            jag.setPointCount(3);
            jag.setPoint(0, {bx, 420.0f - bh});
            jag.setPoint(1, {bx + 74.0f, 420.0f - bh - 26.0f});
            jag.setPoint(2, {bx + 148.0f, 420.0f - bh});
            jag.setFillColor(sf::Color(72, 38, 36));
            window.draw(jag);
        }

        // Lava sea at the bottom
        sf::RectangleShape glow({1280.0f, 130.0f});
        glow.setFillColor(sf::Color(255, 140, 50, 70));
        glow.setPosition({0.0f, 590.0f});
        window.draw(glow);
        sf::RectangleShape lava({1280.0f, 90.0f});
        lava.setFillColor(sf::Color(205, 75, 25));
        lava.setPosition({0.0f, 630.0f});
        window.draw(lava);
        for (int i = 0; i < 8; ++i) {
            float bob = std::sin(animationTime * 2.0f + i) * 4.0f;
            sf::CircleShape bubble(6.0f);
            bubble.setFillColor(sf::Color(255, 190, 80));
            bubble.setPosition({80.0f + i * 150.0f, 645.0f + bob});
            window.draw(bubble);
        }

        // Floating embers
        for (int i = 0; i < 10; ++i) {
            float ex = static_cast<float>((i * 137) % 1240);
            float ey = 160.0f + static_cast<float>((i * 53) % 380)
                     + std::sin(animationTime * 1.3f + i) * 25.0f;
            sf::CircleShape ember(3.0f);
            ember.setFillColor(sf::Color(255, 170, 60, 180));
            ember.setPosition({ex, ey});
            window.draw(ember);
        }
    } else if (floor <= 6) {
        // ---------------- Frozen Kingdom: night snowstorm ----------------
        sf::RectangleShape base({1280.0f, 720.0f});
        base.setFillColor(sf::Color(28, 55, 100));
        window.draw(base);

        // Ice mountains
        for (int i = 0; i < 5; ++i) {
            sf::ConvexShape m;
            m.setPointCount(3);
            float mx = i * 260.0f;
            m.setPoint(0, {mx, 430.0f});
            m.setPoint(1, {mx + 130.0f, 240.0f + (i % 2) * 60.0f});
            m.setPoint(2, {mx + 260.0f, 430.0f});
            m.setFillColor(sf::Color(140, 175, 210));
            window.draw(m);
        }

        // Snow ground
        sf::RectangleShape snow({1280.0f, 290.0f});
        snow.setFillColor(sf::Color(120, 148, 180));
        snow.setPosition({0.0f, 430.0f});
        window.draw(snow);

        // Ice spikes
        for (int i = 0; i < 6; ++i) {
            sf::ConvexShape spike;
            spike.setPointCount(3);
            float sx = 100.0f + i * 210.0f;
            spike.setPoint(0, {sx, 430.0f});
            spike.setPoint(1, {sx + 22.0f, 370.0f});
            spike.setPoint(2, {sx + 44.0f, 430.0f});
            spike.setFillColor(sf::Color(160, 205, 235));
            window.draw(spike);
        }

        // Falling snow
        for (int i = 0; i < 24; ++i) {
            float fx = static_cast<float>((i * 173) % 1280);
            float fy = static_cast<float>((i * 97 + static_cast<int>(animationTime * 40.0f)) % 720);
            sf::CircleShape flake(3.0f);
            flake.setFillColor(sf::Color(255, 255, 255, 200));
            flake.setPosition({fx, fy});
            window.draw(flake);
        }
    } else {
        // ---------------- Ancient Grand Hall: royal gold and carpet ----------------
        sf::RectangleShape base({1280.0f, 720.0f});
        base.setFillColor(sf::Color(45, 34, 58));
        window.draw(base);

        // Gold pillars
        for (float px : {60.0f, 1180.0f}) {
            sf::RectangleShape pillar({44.0f, 720.0f});
            pillar.setFillColor(sf::Color(185, 150, 70));
            pillar.setOutlineThickness(3.0f);
            pillar.setOutlineColor(sf::Color(120, 95, 40));
            pillar.setPosition({px, 0.0f});
            window.draw(pillar);
        }

        // Red carpet with gold trim
        sf::RectangleShape carpet({1280.0f, 110.0f});
        carpet.setFillColor(sf::Color(140, 28, 38));
        carpet.setPosition({0.0f, 610.0f});
        window.draw(carpet);
        sf::RectangleShape trim({1280.0f, 8.0f});
        trim.setFillColor(sf::Color(210, 175, 90));
        trim.setPosition({0.0f, 606.0f});
        window.draw(trim);
        trim.setPosition({0.0f, 716.0f});
        window.draw(trim);

        // Torches with flickering glow
        for (float tx : {220.0f, 1060.0f}) {
            float flicker = 0.6f + 0.4f * std::sin(animationTime * 6.0f + tx);
            sf::CircleShape glowT(26.0f);
            glowT.setFillColor(sf::Color(255, 190, 90,
                static_cast<std::uint8_t>(70 * flicker)));
            glowT.setPosition({tx - 26.0f, 60.0f});
            window.draw(glowT);
            sf::RectangleShape torch({8.0f, 40.0f});
            torch.setFillColor(sf::Color(110, 75, 45));
            torch.setPosition({tx - 4.0f, 100.0f});
            window.draw(torch);
        }
    }
}

void Game::drawButton(const std::string& label,
                      float x, float y,
                      float width, float height,
                      bool ghost) {
    sf::Vector2f mousePos = window.mapPixelToCoords(sf::Mouse::getPosition(window));
    sf::FloatRect bounds({x, y}, {width, height});
    bool hovered = bounds.contains(mousePos);

    // Ghost buttons have no background unless hovered
    if (!ghost || hovered) {
        sf::RectangleShape button({width, height});
        button.setPosition({x, y});

        if (hovered) {
            button.setFillColor(sf::Color(80, 90, 130, ghost ? 140 : 255));
            button.setOutlineColor(sf::Color(240, 190, 95));
        } else {
            button.setFillColor(sf::Color(45, 49, 68));
            button.setOutlineColor(sf::Color(110, 125, 165));
        }

        button.setOutlineThickness(2.0f);
        window.draw(button);
    }

    if (fontLoaded && !(ghost && label.empty())) {
        sf::Text text(font, label, 20);
        sf::FloatRect textBounds = text.getLocalBounds();
        text.setOrigin({textBounds.position.x + textBounds.size.x / 2.0f,
                        textBounds.position.y + textBounds.size.y / 2.0f});
        text.setPosition({x + width / 2.0f, y + height / 2.0f});
        text.setFillColor(hovered ? sf::Color(255, 255, 255) : sf::Color(235, 235, 245));
        window.draw(text);
    }
}

void Game::drawHealthBar(float x, float y,
                         float width, float current, int maximum) {
    sf::RectangleShape background({width, 12.0f});
    background.setPosition({x, y});
    background.setFillColor(sf::Color(65, 35, 45));
    window.draw(background);

    float ratio = maximum > 0
        ? std::clamp(current / static_cast<float>(maximum), 0.0f, 1.0f)
        : 0.0f;

    // Color shifts as health drops
    sf::Color fill = ratio > 0.5f ? sf::Color(80, 210, 125)
                   : ratio > 0.25f ? sf::Color(235, 200, 90)
                                   : sf::Color(220, 90, 90);

    sf::RectangleShape health({width * ratio, 12.0f});
    health.setPosition({x, y});
    health.setFillColor(fill);
    window.draw(health);
}

void Game::drawStickman(float x, float y,
                        bool attacking,
                        const sf::Color& color,
                        float scale,
                        std::uint8_t alpha,
                        WeaponStyle weapon,
                        bool bossAura,
                        bool facingLeft) {
    float bounce = std::sin(animationTime * 5.0f) * 3.0f * scale;
    y += bounce;

    sf::Color body = color;
    body.a = alpha;
    sf::Color dark(30, 30, 40);
    dark.a = alpha;

    // Enemies face the player: every horizontal offset is mirrored
    const float s = facingLeft ? -1.0f : 1.0f;

    // Pulsing aura behind bosses
    if (bossAura) {
        float pulse = 0.5f + 0.5f * std::sin(animationTime * 3.0f);
        sf::Color aura = color;
        aura.a = static_cast<std::uint8_t>(60 * pulse);
        sf::CircleShape auraCircle(48.0f * scale);
        auraCircle.setFillColor(aura);
        auraCircle.setPosition({x - 48.0f * scale, y - 20.0f * scale});
        window.draw(auraCircle);
    }

    // Head + face
    sf::CircleShape head(19.0f * scale);
    head.setFillColor(body);
    head.setPosition({x - 19.0f * scale, y});
    window.draw(head);

    sf::CircleShape eye(3.0f * scale);
    eye.setFillColor(dark);
    eye.setPosition({x + s * -9.0f * scale, y + 7.0f * scale});
    window.draw(eye);
    eye.setPosition({x + s * 4.0f * scale, y + 7.0f * scale});
    window.draw(eye);

    // Body
    sf::RectangleShape bodyShape({8.0f * scale, 55.0f * scale});
    bodyShape.setFillColor(body);
    bodyShape.setPosition({x - 4.0f * scale, y + 38.0f * scale});
    window.draw(bodyShape);

    // Arms and legs are the same thickness as the body
    const float th = 8.0f * scale;

    if (attacking && weapon == WeaponStyle::Bow) {
        // Shooting pose: front arm extended holding the bow
        drawLimb(x, y + 52.0f * scale, x + s * 32.0f * scale, y + 55.0f * scale, th, body);
        drawLimb(x, y + 52.0f * scale, x + s * 20.0f * scale, y + 74.0f * scale, th, body);
    } else if (attacking && (weapon == WeaponStyle::Staff
                          || weapon == WeaponStyle::IceStaff)) {
        // Casting pose: staff arm raised high
        drawLimb(x, y + 52.0f * scale, x + s * 26.0f * scale, y + 20.0f * scale, th, body);
        drawLimb(x, y + 52.0f * scale, x + s * -24.0f * scale, y + 74.0f * scale, th, body);
    } else if (attacking) {
        // Melee swing
        drawLimb(x, y + 52.0f * scale, x + s * -15.0f * scale, y + 75.0f * scale, th, body);
        drawLimb(x, y + 52.0f * scale, x + s * 45.0f * scale, y + 50.0f * scale, th, body);
    } else {
        // Idle
        drawLimb(x, y + 52.0f * scale, x + s * -27.0f * scale, y + 75.0f * scale, th, body);
        drawLimb(x, y + 52.0f * scale, x + s * 27.0f * scale, y + 72.0f * scale, th, body);
    }

    // Legs
    drawLimb(x, y + 90.0f * scale, x - 22.0f * scale, y + 125.0f * scale, th, body);
    drawLimb(x, y + 90.0f * scale, x + 22.0f * scale, y + 125.0f * scale, th, body);

    // Weapon by style
    if (weapon == WeaponStyle::Sword) {
        sf::Color steel(212, 214, 222);
        sf::Color gold(215, 180, 90);
        sf::Color wood(110, 75, 45);

        if (attacking) {
            // Sword thrust forward, toward whoever they face
            sf::RectangleShape blade({56.0f * scale, 6.0f * scale});
            blade.setFillColor(steel);
            blade.setPosition({x + s * 42.0f * scale, y + 47.0f * scale});
            window.draw(blade);
            sf::RectangleShape guard({6.0f * scale, 24.0f * scale});
            guard.setFillColor(gold);
            guard.setPosition({x + s * 36.0f * scale, y + 38.0f * scale});
            window.draw(guard);
            sf::RectangleShape grip({18.0f * scale, 6.0f * scale});
            grip.setFillColor(wood);
            grip.setPosition({x + s * 18.0f * scale, y + 47.0f * scale});
            window.draw(grip);
            sf::CircleShape pommel(4.0f * scale);
            pommel.setFillColor(gold);
            pommel.setPosition({x + s * 12.0f * scale, y + 45.0f * scale});
            window.draw(pommel);

            sf::RectangleShape slash({8.0f, 70.0f * scale});
            slash.setFillColor(sf::Color(255, 255, 255, 160));
            slash.setPosition({x + s * 90.0f * scale, y + 15.0f * scale});
            window.draw(slash);
        } else {
            // Sword resting beside the body, pointing up
            sf::RectangleShape blade({6.0f * scale, 54.0f * scale});
            blade.setFillColor(steel);
            blade.setPosition({x + s * 22.0f * scale, y - 4.0f * scale});
            window.draw(blade);
            sf::RectangleShape guard({22.0f * scale, 6.0f * scale});
            guard.setFillColor(gold);
            guard.setPosition({x + s * 14.0f * scale, y + 50.0f * scale});
            window.draw(guard);
            sf::RectangleShape grip({6.0f * scale, 14.0f * scale});
            grip.setFillColor(wood);
            grip.setPosition({x + s * 22.0f * scale, y + 56.0f * scale});
            window.draw(grip);
            sf::CircleShape pommel(4.0f * scale);
            pommel.setFillColor(gold);
            pommel.setPosition({x + s * 21.0f * scale, y + 70.0f * scale});
            window.draw(pommel);
        }
    } else if (weapon == WeaponStyle::GoldSword) {
        // The Final Guardian's golden blade
        sf::Color gold(228, 192, 92);
        sf::Color goldDark(170, 140, 55);
        sf::Color wood(90, 60, 40);

        if (attacking) {
            sf::RectangleShape blade({60.0f * scale, 7.0f * scale});
            blade.setFillColor(gold);
            blade.setPosition({x + s * 42.0f * scale, y + 47.0f * scale});
            window.draw(blade);
            sf::RectangleShape guard({7.0f * scale, 26.0f * scale});
            guard.setFillColor(goldDark);
            guard.setPosition({x + s * 36.0f * scale, y + 37.0f * scale});
            window.draw(guard);
            sf::RectangleShape grip({18.0f * scale, 7.0f * scale});
            grip.setFillColor(wood);
            grip.setPosition({x + s * 18.0f * scale, y + 47.0f * scale});
            window.draw(grip);

            sf::RectangleShape slash({8.0f, 75.0f * scale});
            slash.setFillColor(sf::Color(255, 230, 150, 160));
            slash.setPosition({x + s * 95.0f * scale, y + 12.0f * scale});
            window.draw(slash);
        } else {
            sf::RectangleShape blade({7.0f * scale, 58.0f * scale});
            blade.setFillColor(gold);
            blade.setPosition({x + s * 22.0f * scale, y - 6.0f * scale});
            window.draw(blade);
            sf::RectangleShape guard({24.0f * scale, 7.0f * scale});
            guard.setFillColor(goldDark);
            guard.setPosition({x + s * 13.0f * scale, y + 52.0f * scale});
            window.draw(guard);
            sf::RectangleShape grip({7.0f * scale, 14.0f * scale});
            grip.setFillColor(wood);
            grip.setPosition({x + s * 22.0f * scale, y + 59.0f * scale});
            window.draw(grip);
        }
    } else if (weapon == WeaponStyle::Staff) {
        sf::RectangleShape staff({5.0f * scale, 58.0f * scale});
        staff.setFillColor(sf::Color(120, 85, 50));
        staff.setPosition({x + s * 24.0f * scale, y + 30.0f * scale});
        window.draw(staff);

        float glow = attacking ? 1.0f : 0.6f + 0.4f * std::sin(animationTime * 4.0f);
        sf::Color orbColor(170, 120, 255);
        orbColor.a = static_cast<std::uint8_t>(alpha * glow);
        sf::CircleShape orb(8.0f * scale);
        orb.setFillColor(orbColor);
        orb.setPosition({x + s * 18.5f * scale, y + 18.0f * scale});
        window.draw(orb);

        if (attacking) {
            // Magic sparks around the orb while casting
            for (int i = 0; i < 4; ++i) {
                float ang = animationTime * 6.0f + i * 1.57f;
                sf::CircleShape spark(2.5f * scale);
                spark.setFillColor(sf::Color(220, 190, 255, alpha));
                spark.setPosition({x + s * (22.5f + std::cos(ang) * 14.0f) * scale,
                                   y + (22.0f + std::sin(ang) * 14.0f) * scale});
                window.draw(spark);
            }
        }
    } else if (weapon == WeaponStyle::IceStaff) {
        // The Frost Sovereign's icy staff
        sf::RectangleShape staff({5.0f * scale, 58.0f * scale});
        staff.setFillColor(sf::Color(150, 185, 215));
        staff.setPosition({x + s * 24.0f * scale, y + 30.0f * scale});
        window.draw(staff);

        float glow = attacking ? 1.0f : 0.6f + 0.4f * std::sin(animationTime * 4.0f);
        sf::Color orbColor(150, 225, 255);
        orbColor.a = static_cast<std::uint8_t>(alpha * glow);
        sf::CircleShape orb(9.0f * scale);
        orb.setFillColor(orbColor);
        orb.setPosition({x + s * 17.5f * scale, y + 16.0f * scale});
        window.draw(orb);

        if (attacking) {
            for (int i = 0; i < 4; ++i) {
                float ang = animationTime * 6.0f + i * 1.57f;
                sf::CircleShape spark(2.5f * scale);
                spark.setFillColor(sf::Color(220, 245, 255, alpha));
                spark.setPosition({x + s * (22.0f + std::cos(ang) * 15.0f) * scale,
                                   y + (20.5f + std::sin(ang) * 15.0f) * scale});
                window.draw(spark);
            }
        }
    } else if (weapon == WeaponStyle::Bow) {
        // Curved bow: two wooden limbs and a string, aimed at whoever they face
        float bx = x + s * 40.0f * scale;
        sf::Color woodC(140, 95, 55);
        drawLimb(bx - s * 8.0f * scale, y + 30.0f * scale,
                 bx + s * 4.0f * scale, y + 58.0f * scale, 4.0f * scale, woodC);
        drawLimb(bx + s * 4.0f * scale, y + 58.0f * scale,
                 bx - s * 8.0f * scale, y + 86.0f * scale, 4.0f * scale, woodC);
        drawLimb(bx - s * 8.0f * scale, y + 30.0f * scale,
                 bx - s * 8.0f * scale, y + 86.0f * scale, 1.5f * scale,
                 sf::Color(235, 235, 235));

        if (attacking) {
            // Arrow nocked and drawn, pointing at the target
            drawLimb(bx - s * 26.0f * scale, y + 58.0f * scale,
                     bx + s * 14.0f * scale, y + 58.0f * scale, 3.0f * scale,
                     sf::Color(240, 240, 240));
        }
    } else if (weapon == WeaponStyle::Club) {
        // The Inferno King's metal club
        sf::RectangleShape handle({7.0f * scale, 45.0f * scale});
        handle.setFillColor(sf::Color(150, 155, 165));
        if (attacking) {
            handle.setRotation(sf::degrees(facingLeft ? 90.0f : -90.0f));
            handle.setPosition({x + s * -40.0f * scale, y + 40.0f * scale});
        } else {
            handle.setPosition({x + s * -28.0f * scale, y + 45.0f * scale});
        }
        window.draw(handle);

        sf::CircleShape knob(9.0f * scale);
        knob.setFillColor(sf::Color(110, 115, 125));
        if (attacking) {
            knob.setPosition({x + s * -58.0f * scale, y + 32.0f * scale});
        } else {
            knob.setPosition({x + s * -34.0f * scale, y + 32.0f * scale});
        }
        window.draw(knob);
    } else if (weapon == WeaponStyle::Guard) {
        // Shield on the outward side
        sf::RectangleShape shield({10.0f * scale, 42.0f * scale});
        shield.setFillColor(sf::Color(90, 110, 150));
        shield.setOutlineThickness(2.0f);
        shield.setOutlineColor(sf::Color(200, 200, 220));
        shield.setPosition({x + s * -34.0f * scale, y + 45.0f * scale});
        window.draw(shield);

        // Short sword in the other hand
        sf::RectangleShape blade({4.0f * scale, 32.0f * scale});
        blade.setFillColor(sf::Color(200, 200, 200));
        if (attacking) {
            blade.setRotation(sf::degrees(facingLeft ? 90.0f : -90.0f));
            blade.setPosition({x + s * -40.0f * scale, y + 40.0f * scale});
        } else {
            blade.setPosition({x + s * 25.0f * scale, y + 48.0f * scale});
        }
        window.draw(blade);
    }
}

void Game::drawDamageNumbers() {
    if (!fontLoaded) return;

    for (const auto& d : damageNumbers) {
        sf::Color c = d.color;
        c.a = static_cast<std::uint8_t>(255 * std::clamp(d.life, 0.0f, 1.0f));
        sf::Text text(font, d.text, d.size);
        text.setFillColor(c);
        text.setPosition(d.pos);
        window.draw(text);
    }
}

void Game::drawFloorBanner() {
    if (floorBannerTimer <= 0.0f || !fontLoaded) return;

    // Fade out over the last 0.5 seconds
    float fade = std::min(1.0f, floorBannerTimer / 0.5f);
    std::uint8_t a = static_cast<std::uint8_t>(255 * fade);

    sf::RectangleShape band({1280.0f, 110.0f});
    band.setPosition({0.0f, 300.0f});
    band.setFillColor(sf::Color(0, 0, 0, static_cast<std::uint8_t>(160 * fade)));
    window.draw(band);

    sf::Color textColor(240, 190, 95);
    textColor.a = a;

    sf::Text text(font, floorBannerText, 40);
    sf::FloatRect bounds = text.getLocalBounds();
    text.setOrigin({bounds.position.x + bounds.size.x / 2.0f,
                    bounds.position.y + bounds.size.y / 2.0f});
    text.setPosition({640.0f, 355.0f});
    text.setFillColor(textColor);
    window.draw(text);
}

// -----------------------------------------------------------
// Button registration & Input
// -----------------------------------------------------------

void Game::clearButtons() {
    activeButtons.clear();
}

void Game::addButton(const std::string& label,
                     float x, float y,
                     float width, float height,
                     std::function<void()> onClick,
                     bool ghost) {
    activeButtons.push_back({
        label,
        sf::FloatRect({x, y}, {width, height}),
        std::move(onClick)
    });
    drawButton(label, x, y, width, height, ghost);
}

void Game::handleClick(sf::Vector2f position) {
    if (screen == Screen::Battle && combatState != CombatState::PlayerIdle) {
        return;
    }

    for (const Button& b : activeButtons) {
        if (b.bounds.contains(position)) {
            b.onClick();
            return;
        }
    }

    if (screen == Screen::Battle && !enemies.empty()) {
        if (position.x >= 620.0f && position.x <= 1240.0f &&
            position.y >= 150.0f && position.y <= 470.0f) {
            int index = static_cast<int>((position.y - 150.0f) / 100.0f);
            if (index >= 0 && index < static_cast<int>(enemies.size())) {
                selectedEnemy = index;
            }
        }
    }
}

// -----------------------------------------------------------
// Gameplay & Combat Flow
// -----------------------------------------------------------

void Game::startNewGame(const std::string& className) {
    Stats startingStats = VariantData::getStartingStats(className);
    player = std::make_unique<Player>("Stickman", className, startingStats);
    player->setFloor(1);
    highestFloor = 1;
    selectedEnemy = 0;
    message = "Choose your target and attack!";
    screen = Screen::Battle;
    combatState = CombatState::PlayerIdle;
    currentAttackerIndex = -1;
    playerDisplayHP = static_cast<float>(player->getCurrentHP());
    createEnemyGroup();

    floorBannerText = "FLOOR 1 - VOLCANIC DEPTHS";
    floorBannerTimer = 2.5f;
}

void Game::createEnemyGroup() {
    player->resetBattleState();
    enemies = SpawnManager::createEnemyGroup(player->getFloor(), *player);
    for (auto& e : enemies) {
        e->setParty(&enemies);
    }
    selectedEnemy = 0;
    frozenTurns = 0;
    poisonTurns = 0;
    enemyHitFlashes.assign(enemies.size(), 0.0f);
    enemyDisplayHP.clear();
    ghosts.clear();
    damageNumbers.clear();
}

void Game::startAttack(bool useSkill) {
    if (!player || enemies.empty() || combatState != CombatState::PlayerIdle) return;

    if (useSkill && player->getMana() < 8) {
        message = "Not enough mana!";
        return;
    }

    pendingAction = useSkill ? PendingAction::BaseSkill
                            : PendingAction::BasicAttack;
    combatState = CombatState::PlayerAttacking;
    combatTimer = 0.0f;
    damageDealt = false;
    message = useSkill ? "Unleashing " + player->getUnlockedSkills().front() + "!"
                       : "Attacking!";
}

void Game::startSkillUse(PendingAction action) {
    if (!player || enemies.empty() || combatState != CombatState::PlayerIdle) return;

    // Arrow Rain has its own cooldown state on the player
    if (action == PendingAction::ArrowRain) {
        if (!player->activateArrowRain()) {
            message = player->getMana() < 4 ? "Not enough mana!"
                                           : "Arrow Rain is not ready yet!";
            return;
        }
    } else {
        int cost = 0;
        if (action == PendingAction::FireArrow)       cost = 5;
        else if (action == PendingAction::Fireball)   cost = 6;
        else if (action == PendingAction::ShieldBash) cost = 5;

        if (!player->spendMana(cost)) {
            message = "Not enough mana!";
            return;
        }
    }

    pendingAction = action;
    combatState = CombatState::PlayerAttacking;
    combatTimer = 0.0f;
    damageDealt = false;

    if (action == PendingAction::FireArrow)            message = "Fire Arrow!";
    else if (action == PendingAction::Fireball)       message = "Fireball!";
    else if (action == PendingAction::ShieldBash)      message = "Shield Bash!";
    else                                              message = "Arrow Rain!";
}

void Game::beginPlayerTurn() {
    if (!player) return;

    // Per-turn upkeep lives on the player: mana regen, healing spell,
    // shield duration and skill cooldowns
    player->tickPlayerTurn();

    // Present healing done by the Healing Spell at the start of the turn
    int healed = player->getLastTurnHeal();
    if (healed > 0) {
        spawnDamageNumber(
            "+" + std::to_string(healed),
            250.0f, 245.0f,
            sf::Color(90, 230, 120),
            22);
        message = "Your healing spell restores " + std::to_string(healed) + " HP!";
    }
}

std::string Game::baseSkillLabel() const {
    if (!player) return "Skill";
    if (player->getClassName() == "Warrior") return "Hack & Slash";
    if (player->getClassName() == "Mage") return "Random Spell";
    return "Knife Attack";
}

int Game::burnDamagePerTurn() const {
    // Burn intensifies after the second boss
    return player && player->getFloor() >= 7 ? 8 : 4;
}

// The enemy decides and acts the moment its attack animation STARTS.
// This pre-commits the action so the weapon and range presentation
// (club vs skull throw, gold sword vs bow, casting staff) match the
// chosen move from the very first frame, with no mid-animation switch.
void Game::resolveEnemyAction() {
    enemyActionSkipped = false;
    if (currentAttackerIndex < 0
        || currentAttackerIndex >= static_cast<int>(enemies.size())) {
        return;
    }

    Enemy& actor = *enemies[currentAttackerIndex];

    // Burn ticks at the start of the enemy's turn
    if (actor.isBurning()) {
        int burn = actor.getBurnDamage();
        actor.tickBurn();
        spawnDamageNumber(
            std::to_string(burn),
            730.0f, 150.0f + currentAttackerIndex * 105.0f,
            sf::Color(255, 150, 60),
            20);
        if (currentAttackerIndex < static_cast<int>(enemyHitFlashes.size())) {
            enemyHitFlashes[currentAttackerIndex] = 0.25f;
        }
        if (!actor.isAlive()) {
            message = actor.getName() + " succumbs to the burn!";
            enemyActionSkipped = true;
            return;
        }
    }

    // Concussion: the enemy loses its turn
    if (actor.isStunned()) {
        actor.consumeStun();
        message = actor.getName() + " has a CONCUSSION and loses its turn!";
        enemyActionSkipped = true;
        return;
    }

    // The AI runs and the damage/heal lands NOW; the animation
    // only presents what already happened.
    actor.takeTurn(*player);
}

void Game::updateCombat(float deltaTime) {
    if (combatState == CombatState::PlayerIdle) return;

    combatTimer += deltaTime;

    if (combatTimer > 0.3f && !damageDealt) {
        damageDealt = true;

        if (combatState == CombatState::PlayerAttacking) {
            int base = player->getStats().getAttackPower() + pet.getAttackBonus();

            // Arrow Rain hits every enemy at once
            if (pendingAction == PendingAction::ArrowRain) {
                int dmg = base;
                for (std::size_t i = 0; i < enemies.size(); ++i) {
                    if (!enemies[i]->isAlive()) continue;
                    enemies[i]->takeDamage(dmg);
                    spawnDamageNumber(
                        std::to_string(dmg),
                        730.0f, 150.0f + i * 105.0f,
                        sf::Color(255, 180, 90),
                        24);
                    if (i < enemyHitFlashes.size()) {
                        enemyHitFlashes[i] = 0.25f;
                    }
                }
                message = "ARROW RAIN! Every enemy takes " + std::to_string(dmg) + " damage!";
            } else if (selectedEnemy < enemies.size()) {
                int dmg = base;
                bool appliesBurn = false;
                bool appliesStun = false;
                std::string lead;

                switch (pendingAction) {
                    case PendingAction::BaseSkill:
                        player->spendMana(8);
                        dmg *= 2;
                        lead = "You and Ember hit for ";
                        break;
                    case PendingAction::FireArrow:
                        dmg = base;
                        appliesBurn = true;
                        lead = "Fire Arrow hits for ";
                        break;
                    case PendingAction::Fireball:
                        dmg = 12;
                        appliesBurn = true;
                        lead = "Fireball explodes for ";
                        break;
                    case PendingAction::ShieldBash:
                        dmg = base / 2;
                        appliesStun = true;
                        lead = "Shield Bash hits for ";
                        break;
                    default:
                        lead = "You and Ember hit for ";
                        break;
                }

                enemies[selectedEnemy]->takeDamage(dmg);
                message = lead + std::to_string(dmg) + " damage!";

                if (appliesBurn) {
                    enemies[selectedEnemy]->applyBurn(2, burnDamagePerTurn());
                    message += " The enemy is burning!";
                }
                if (appliesStun) {
                    enemies[selectedEnemy]->applyStun(1);
                    message += " CONCUSSION! The enemy loses its next turn!";
                }

                // Floating damage number over the target
                spawnDamageNumber(
                    std::to_string(dmg),
                    730.0f, 150.0f + selectedEnemy * 105.0f,
                    pendingAction == PendingAction::BaseSkill ? sf::Color(255, 200, 80)
                                                              : sf::Color(255, 255, 255),
                    pendingAction == PendingAction::BaseSkill ? 28 : 24);

                if (selectedEnemy < enemyHitFlashes.size()) {
                    enemyHitFlashes[selectedEnemy] = 0.25f;
                }
            }
        } else if (combatState == CombatState::EnemyAttacking) {
            // The enemy already decided and acted when its animation started
            // (resolveEnemyAction); mid-animation we only present it.
            Enemy& actor = *enemies[currentAttackerIndex];
            if (actor.isAlive() && !enemyActionSkipped) {
                presentEnemyAction(actor);
            }
        }
    }

    if (combatTimer > 0.8f) {
        if (combatState == CombatState::PlayerAttacking) {
            removeDefeatedEnemies();

            if (enemies.empty()) {
                combatState = CombatState::PlayerIdle;
                completeFloor();
                return;
            } else {
                currentAttackerIndex = 0;
                performEnemyPhase();
            }
        }
        else if (combatState == CombatState::EnemyAttacking) {
            if (!player->isAlive()) {
                message = "You were defeated. Retry this floor?";
                screen = Screen::GameOver;
                combatState = CombatState::PlayerIdle;
                currentAttackerIndex = -1;
            } else {
                currentAttackerIndex++;
                while (currentAttackerIndex < enemies.size() && !enemies[currentAttackerIndex]->isAlive()) {
                    currentAttackerIndex++;
                }

                if (currentAttackerIndex < enemies.size()) {
                    combatState = CombatState::EnemyAttacking;
                    combatTimer = 0.0f;
                    damageDealt = false;
                    message = enemies[currentAttackerIndex]->getName() + " is attacking...";
                resolveEnemyAction();
                } else {
                    // Poison ticks at the start of the player's turn (ignores defense)
                    if (poisonTurns > 0) {
                        poisonTurns--;
                        player->setCurrentHP(player->getCurrentHP() - 4);
                        spawnDamageNumber(
                            "4",
                            250.0f, 245.0f,
                            sf::Color(190, 130, 240),
                            22);

                        if (!player->isAlive()) {
                            message = "The poison finished you. Retry this floor?";
                            screen = Screen::GameOver;
                            combatState = CombatState::PlayerIdle;
                            currentAttackerIndex = -1;
                            return;
                        }
                    }

                    // Frozen: the player loses this turn, enemies act again
                    if (frozenTurns > 0) {
                        frozenTurns--;
                        message = "You are frozen! You lose your turn!";
                        currentAttackerIndex = 0;
                        performEnemyPhase();
                        return;
                    }

                    beginPlayerTurn();
                    if (player->getLastTurnHeal() <= 0) {
                        message = "Your turn!";
                    }
                    combatState = CombatState::PlayerIdle;
                    currentAttackerIndex = -1;
                }
            }
        }
    }
}

void Game::presentEnemyAction(Enemy& actor) {
    // Present the result of the enemy's polymorphic takeTurn() call:
    // messages, floating numbers, and player status effects live here,
    // the behavior itself lives in the enemy classes.
    switch (actor.getLastKind()) {
        case Enemy::ActionKind::Attack: {
            int dealt = player->getLastDamageTaken();
            message = actor.getLastText() + " You took " + std::to_string(dealt) + " damage!";
            spawnDamageNumber(
                std::to_string(dealt),
                250.0f, 245.0f,
                sf::Color(255, 90, 90),
                24);
            playerHitFlash = 0.25f;
            break;
        }

        case Enemy::ActionKind::PoisonAttack: {
            int dealt = player->getLastDamageTaken();
            poisonTurns = 2;
            message = actor.getLastText() + " You took " + std::to_string(dealt) + " damage!";
            spawnDamageNumber(
                std::to_string(dealt),
                250.0f, 245.0f,
                sf::Color(255, 90, 90),
                24);
            spawnDamageNumber(
                "POISON",
                250.0f, 205.0f,
                sf::Color(190, 130, 240),
                22);
            playerHitFlash = 0.25f;
            break;
        }

        case Enemy::ActionKind::HealAlly: {
            int idx = actor.getLastTargetIndex();
            message = actor.getLastText() + " (+" + std::to_string(actor.getLastValue()) + " HP)";
            if (idx >= 0 && idx < static_cast<int>(enemies.size())) {
                spawnDamageNumber(
                    "+" + std::to_string(actor.getLastValue()),
                    730.0f, 150.0f + idx * 105.0f,
                    sf::Color(90, 230, 120),
                    22);
            }
            break;
        }

        case Enemy::ActionKind::HealSelf: {
            message = actor.getLastText() + " (+" + std::to_string(actor.getLastValue()) + " HP)";
            if (currentAttackerIndex >= 0 && currentAttackerIndex < static_cast<int>(enemies.size())) {
                spawnDamageNumber(
                    "+" + std::to_string(actor.getLastValue()),
                    730.0f, 150.0f + currentAttackerIndex * 105.0f,
                    sf::Color(90, 230, 120),
                    22);
            }
            break;
        }

        case Enemy::ActionKind::Freeze: {
            int dealt = player->getLastDamageTaken();
            frozenTurns = 1;
            message = actor.getLastText() + " You took " + std::to_string(dealt) + " damage!";
            spawnDamageNumber(
                std::to_string(dealt),
                250.0f, 245.0f,
                sf::Color(255, 90, 90),
                24);
            spawnDamageNumber(
                "FROZEN",
                250.0f, 210.0f,
                sf::Color(140, 220, 255),
                22);
            playerHitFlash = 0.25f;
            break;
        }

        case Enemy::ActionKind::Enrage:
        default:
            message = actor.getLastText();
            break;
    }
}

void Game::performEnemyPhase() {
    if (!player) return;

    currentAttackerIndex = 0;
    while (currentAttackerIndex < enemies.size() && !enemies[currentAttackerIndex]->isAlive()) {
        currentAttackerIndex++;
    }

    if (currentAttackerIndex < enemies.size()) {
        combatState = CombatState::EnemyAttacking;
        combatTimer = 0.0f;
        damageDealt = false;
        message = enemies[currentAttackerIndex]->getName() + " is attacking...";
                resolveEnemyAction();
    } else {
        beginPlayerTurn();
        if (player->getLastTurnHeal() <= 0) {
            message = "Your turn!";
        }
        combatState = CombatState::PlayerIdle;
    }
}

void Game::removeDefeatedEnemies() {
    // Leave a fading ghost at each defeated enemy's position
    for (size_t i = 0; i < enemies.size(); ++i) {
        if (!enemies[i]->isAlive()) {
            float scale = enemies[i]->isBoss() ? 1.5f
                        : enemies[i]->getRole() == Enemy::Role::Healer ? 0.9f
                        : enemies[i]->getRole() == Enemy::Role::Archer ? 0.95f
                        : 1.0f;
            ghosts.push_back({700.0f, 150.0f + i * 105.0f, 0.6f, scale});
        }
    }

    enemies.erase(
        std::remove_if(
            enemies.begin(), enemies.end(),
            [](const std::unique_ptr<Enemy>& enemy) { return !enemy->isAlive(); }
        ),
        enemies.end()
    );

    enemyHitFlashes.resize(enemies.size(), 0.0f);
    enemyDisplayHP.clear(); // rebuilt next frame from actual values

    if (enemies.empty()) {
        selectedEnemy = 0;
    } else if (selectedEnemy >= static_cast<int>(enemies.size())) {
        selectedEnemy = static_cast<int>(enemies.size()) - 1;
    }
}

void Game::completeFloor() {
    int floor = player->getFloor();
    message = "Floor cleared!";
    Progression::awardExperience(*player, 100 + floor * 50);

    if (floor >= 9) {
        screen = Screen::Victory;
        return;
    }

    player->setFloor(floor + 1);
    highestFloor = player->getFloor();
    player->restoreHealth();
    player->restoreMana();
    player->refillHealCharges();

    saveGame();
    createEnemyGroup();

    std::string region = player->getFloor() <= 3 ? "VOLCANIC DEPTHS"
                      : player->getFloor() <= 6 ? "FROZEN KINGDOM"
                                                 : "ANCIENT GRAND HALL";
    floorBannerText = "FLOOR " + std::to_string(player->getFloor())
                    + " - " + region;
    floorBannerTimer = 2.5f;
}

void Game::retryFloor() {
    if (!player) return;
    player->restoreHealth();
    player->restoreMana();
    player->refillHealCharges();
    createEnemyGroup();
    combatState = CombatState::PlayerIdle;
    currentAttackerIndex = -1;
    message = "Floor restarted. Good luck!";
    screen = Screen::Battle;
}

// -----------------------------------------------------------
// Persistence
// -----------------------------------------------------------

bool Game::hasSaveFile() const {
    std::ifstream in("save.txt");
    return in.good();
}

void Game::saveGame() {
    if (!player) return;

    std::ofstream out("save.txt");
    if (!out) return;

    const Stats& s = player->getStats();
    out << player->getName()   << "\n"
        << player->getClassName() << "\n"
        << player->getLevel()    << "\n"
        << player->getFloor()    << "\n"
        << player->getExperience() << "\n"
        << player->getCurrentHP()  << "\n"
        << s.getAttackPower()      << "\n"
        << s.getMaxHP()            << "\n"
        << s.getDefense()          << "\n"
        << s.getSpeed()            << "\n";
}

bool Game::loadGame() {
    std::ifstream in("save.txt");
    if (!in) return false;

    std::string name, cls;
    int lvl = 1, flr = 1, xp = 0, hp = 0;
    int atk = 1, mhp = 10, def = 0, spd = 1;

    if (!(std::getline(in, name) &&
          std::getline(in, cls))) {
        return false;
    }
    if (!(in >> lvl >> flr >> xp >> hp
             >> atk >> mhp >> def >> spd)) {
        return false;
    }

    if (!VariantData::isValidClass(cls)) return false;

    Stats stats(atk, mhp, def, spd);
    player = std::make_unique<Player>(name, cls, stats);
    player->setFloor(flr);
    player->setExperience(xp);
    player->setCurrentHP(hp);

    while (player->getExperience() >=
           100 * player->getLevel() * player->getLevel()) {
        player->levelUp();
    }
    player->setCurrentHP(hp);

    selectedEnemy = 0;
    message = "Save loaded. Fight!";
    screen = Screen::Battle;
    combatState = CombatState::PlayerIdle;
    currentAttackerIndex = -1;
    playerDisplayHP = static_cast<float>(player->getCurrentHP());
    createEnemyGroup();

    std::string region = flr <= 3 ? "VOLCANIC DEPTHS"
                      : flr <= 6 ? "FROZEN KINGDOM"
                                 : "ANCIENT GRAND HALL";
    floorBannerText = "FLOOR " + std::to_string(flr) + " - " + region;
    floorBannerTimer = 2.5f;
    return true;
}

// -----------------------------------------------------------
// Boss presentation
// -----------------------------------------------------------

// Weapon a boss shows, based on its identity and chosen action
WeaponStyle Game::bossWeaponFor(const Enemy& enemy) const {
    const std::string& ename = enemy.getName();
    if (ename == "Inferno King")    return WeaponStyle::Club;
    if (ename == "Frost Sovereign") return WeaponStyle::IceStaff;
    // The Final Guardian switches to a bow for Arrow Rain
    if (enemy.getLastKind() == Enemy::ActionKind::PoisonAttack) {
        return WeaponStyle::Bow;
    }
    return WeaponStyle::GoldSword;
}

// Whether the boss's current action is performed from afar
bool Game::bossActionIsRanged(const Enemy& enemy) const {
    const std::string& ename = enemy.getName();

    if (ename == "Inferno King") {
        // Smash (16) is melee, the burning skull throw (11) is ranged
        return enemy.getLastValue() == 11;
    }
    if (ename == "Frost Sovereign") {
        return true; // a caster through and through
    }
    // The Final Guardian: Arrow Rain and Frostbite are cast,
    // the skull throw (16) is thrown, the slash (24) is melee
    if (enemy.getLastKind() == Enemy::ActionKind::PoisonAttack
     || enemy.getLastKind() == Enemy::ActionKind::Freeze) {
        return true;
    }
    return enemy.getLastValue() == 16;
}

// -----------------------------------------------------------
// Render
// -----------------------------------------------------------

void Game::render() {
    window.clear(sf::Color(20, 22, 35));
    clearButtons();

    // The main menu and class selection share one painted scene
    if (screen == Screen::MainMenu || screen == Screen::ChooseClass) {
        drawMenuBackground();
    } else if (player && (screen == Screen::Battle
                       || screen == Screen::GameOver
                       || screen == Screen::Victory)) {
        // Battle screens use the painted zone scene for the current floor
        drawBattleBackground();
    }

    // ---------------- Main Menu ----------------
    if (screen == Screen::MainMenu) {
        bool hasSave = hasSaveFile();

        // Title floats over the scene, no panel behind it
        drawTextMiddle("THE STORY OF STICK", 640.0f, 95.0f, 44, sf::Color(30, 42, 70));
        drawTextMiddle("Escape the 2D world.", 640.0f, 150.0f, 24, sf::Color(50, 62, 90));

        // Menu buttons live on the tower, no background unless hovered
        addButton("New Game", 900, 250, 240, 55, [this] {
            screen = Screen::ChooseClass;
        }, true);
        if (hasSave) {
            addButton("Continue Game", 900, 320, 240, 55, [this] {
                loadGame();
            }, true);
        }
        addButton("Exit to Desktop", 900, hasSave ? 390 : 320, 240, 55, [this] {
            window.close();
        }, true);
        addButton("Credits", 30, 630, 170, 45, [this] { screen = Screen::Credits; });
    }

    // ---------------- Choose Class ----------------
    else if (screen == Screen::ChooseClass) {
        drawTextMiddle("CHOOSE YOUR CLASS", 640.0f, 105.0f, 36, sf::Color(30, 42, 70));

        // ---- Warrior: name written on a sword ----
        addButton("", 240, 195, 620, 130, [this] { startNewGame("Warrior"); }, true);
        drawStickman(300.0f, 205.0f, false, sf::Color(115, 190, 255), 1.0f, 255, WeaponStyle::Sword, false);
        {
            sf::RectangleShape handle({46.0f, 12.0f});
            handle.setFillColor(sf::Color(110, 75, 45));
            handle.setPosition({475.0f, 252.0f});
            window.draw(handle);
            sf::RectangleShape guard({12.0f, 46.0f});
            guard.setFillColor(sf::Color(215, 180, 90));
            guard.setPosition({518.0f, 235.0f});
            window.draw(guard);
            sf::RectangleShape blade({285.0f, 26.0f});
            blade.setFillColor(sf::Color(205, 205, 215));
            blade.setPosition({530.0f, 245.0f});
            window.draw(blade);
            sf::ConvexShape tip;
            tip.setPointCount(3);
            tip.setPoint(0, {815.0f, 245.0f});
            tip.setPoint(1, {815.0f, 271.0f});
            tip.setPoint(2, {845.0f, 258.0f});
            tip.setFillColor(sf::Color(205, 205, 215));
            window.draw(tip);
        }
        drawTextMiddle("WARRIOR", 672.0f, 258.0f, 22, sf::Color(40, 45, 65));
        drawTextMiddle("High HP and defense", 672.0f, 295.0f, 15, sf::Color(50, 62, 90));

        // ---- Mage: name written on a closed scroll ----
        addButton("", 240, 335, 620, 130, [this] { startNewGame("Mage"); }, true);
        drawStickman(300.0f, 345.0f, false, sf::Color(190, 120, 255), 1.0f, 255, WeaponStyle::Staff, false);
        {
            sf::RectangleShape scroll({270.0f, 30.0f});
            scroll.setFillColor(sf::Color(218, 195, 155));
            scroll.setPosition({535.0f, 393.0f});
            window.draw(scroll);
            sf::RectangleShape rollL({20.0f, 42.0f});
            rollL.setFillColor(sf::Color(172, 148, 110));
            rollL.setPosition({530.0f, 387.0f});
            window.draw(rollL);
            sf::RectangleShape rollR({20.0f, 42.0f});
            rollR.setFillColor(sf::Color(172, 148, 110));
            rollR.setPosition({790.0f, 387.0f});
            window.draw(rollR);
        }
        drawTextMiddle("MAGE", 670.0f, 408.0f, 22, sf::Color(70, 50, 35));
        drawTextMiddle("High attack", 670.0f, 445.0f, 15, sf::Color(50, 62, 90));

        // ---- Archer: name written over the arrow's wooden shaft ----
        addButton("", 240, 475, 620, 130, [this] { startNewGame("Archer"); }, true);
        drawStickman(300.0f, 485.0f, false, sf::Color(120, 220, 140), 1.0f, 255, WeaponStyle::Bow, false);
        {
            sf::RectangleShape shaft({280.0f, 9.0f});
            shaft.setFillColor(sf::Color(150, 110, 70));
            shaft.setPosition({520.0f, 546.0f});
            window.draw(shaft);
            sf::ConvexShape arrowHead;
            arrowHead.setPointCount(3);
            arrowHead.setPoint(0, {800.0f, 538.0f});
            arrowHead.setPoint(1, {800.0f, 563.0f});
            arrowHead.setPoint(2, {840.0f, 550.0f});
            arrowHead.setFillColor(sf::Color(185, 190, 200));
            window.draw(arrowHead);
            sf::RectangleShape fletch1({20.0f, 7.0f});
            fletch1.setFillColor(sf::Color(235, 235, 245));
            fletch1.setPosition({525.0f, 534.0f});
            window.draw(fletch1);
            sf::RectangleShape fletch2({20.0f, 7.0f});
            fletch2.setFillColor(sf::Color(235, 235, 245));
            fletch2.setPosition({525.0f, 560.0f});
            window.draw(fletch2);
        }
        drawTextMiddle("ARCHER", 660.0f, 528.0f, 22, sf::Color(40, 45, 65));
        drawTextMiddle("High speed", 660.0f, 585.0f, 15, sf::Color(50, 62, 90));

        addButton("Back", 40, 640, 320, 55, [this] { screen = Screen::MainMenu; }, true);
    }

    // ---------------- Battle ----------------
    else if (screen == Screen::Battle && player) {
        int floor = player->getFloor();
        drawText("THE STORY OF STICK", 35, 20, 28);
        drawText("Floor " + std::to_string(floor) + " / 9", 35, 65, 21);

        std::string region = floor <= 3 ? "Volcanic Depths" : floor <= 6 ? "Frozen Kingdom" : "Ancient Grand Hall";
        drawText(region, 35, 95, 19);

        drawText("PLAYER", 90, 170, 23);

        // Player color and weapon by class
        const std::string& cls = player->getClassName();
        sf::Color playerColor = cls == "Mage"   ? sf::Color(190, 120, 255)
                              : cls == "Archer" ? sf::Color(120, 220, 140)
                                                : sf::Color(115, 190, 255);
        WeaponStyle playerWeapon = cls == "Mage"   ? WeaponStyle::Staff
                                  : cls == "Archer" ? WeaponStyle::Bow
                                                     : WeaponStyle::Sword;

        // White flash when the player takes a hit
        if (playerHitFlash > 0.0f) {
            playerColor = sf::Color(255, 255, 255);
        }

        float playerX = 190.0f;
        float playerY = 225.0f;
        bool playerIsAttacking = false;

        // Melee attacks lunge at the target; ranged ones shoot/cast from afar
        bool playerMelee = playerWeapon == WeaponStyle::Sword
                        || (playerWeapon == WeaponStyle::Bow
                            && pendingAction == PendingAction::BaseSkill);
        if (combatState == CombatState::PlayerAttacking) {
            playerIsAttacking = true;
            if (playerMelee) {
                float progress = combatTimer / 0.8f;
                float lunge = std::sin(progress * 3.14159f) * 250.0f;
                playerX += lunge;
            }
        }
        drawStickman(playerX, playerY, playerIsAttacking,
                     playerColor, 1.0f, 255, playerWeapon, false);

        drawText(cls, 70, 380, 20);
        drawText("Level " + std::to_string(player->getLevel()), 70, 410, 18);

        // Status effect indicators
        if (frozenTurns > 0) {
            drawTextCentered("FROZEN - you lose your turn!", 70, 432, 15, sf::Color(140, 220, 255));
        } else if (poisonTurns > 0) {
            drawTextCentered("POISONED (" + std::to_string(poisonTurns) + " turns)", 70, 432, 15, sf::Color(190, 130, 240));
        } else if (player->getShieldTurns() > 0) {
            drawTextCentered("SHIELD (+" + std::to_string(player->getShieldDefense()) + " def, "
                             + std::to_string(player->getShieldTurns()) + " turns)",
                             70, 432, 14, sf::Color(160, 200, 255));
        }
        drawHealthBar(65, 450, 260, playerDisplayHP, player->getMaxHP());
        drawText("HP " + std::to_string(player->getCurrentHP()) + " / " + std::to_string(player->getMaxHP()), 65, 470, 17);
        drawText("Mana " + std::to_string(player->getMana()) + " / " + std::to_string(player->getMaxMana()), 65, 492, 16);
        drawText("PET: " + pet.getName(), 65, 515, 18);

        // Pet: Ember, a fiery kitten
        float petBounce = std::sin(animationTime * 6.0f) * 4.0f;
        float py = 540.0f + petBounce;
        float flicker = 0.5f + 0.5f * std::sin(animationTime * 9.0f);
        sf::CircleShape petAura(22.0f);
        petAura.setFillColor(sf::Color(255, 120, 40,
            static_cast<std::uint8_t>(45 + 40 * flicker)));
        petAura.setPosition({158.0f, py - 8.0f});
        window.draw(petAura);

        sf::CircleShape petBody(15.0f);
        petBody.setFillColor(sf::Color(235, 130, 60));
        petBody.setPosition({165.0f, py});
        window.draw(petBody);

        sf::ConvexShape earL;
        earL.setPointCount(3);
        earL.setPoint(0, {166.0f, py + 2.0f});
        earL.setPoint(1, {171.0f, py - 9.0f});
        earL.setPoint(2, {177.0f, py + 2.0f});
        earL.setFillColor(sf::Color(235, 130, 60));
        window.draw(earL);
        sf::ConvexShape earR;
        earR.setPointCount(3);
        earR.setPoint(0, {179.0f, py + 2.0f});
        earR.setPoint(1, {184.0f, py - 9.0f});
        earR.setPoint(2, {190.0f, py + 2.0f});
        earR.setFillColor(sf::Color(235, 130, 60));
        window.draw(earR);

        sf::CircleShape petEye(2.5f);
        petEye.setFillColor(sf::Color(40, 30, 20));
        petEye.setPosition({171.0f, py + 7.0f});
        window.draw(petEye);
        petEye.setPosition({178.0f, py + 7.0f});
        window.draw(petEye);

        // Fiery tail
        drawLimb(180.0f, py + 13.0f, 202.0f, py + 2.0f, 4.0f, sf::Color(235, 130, 60));
        sf::CircleShape tailFlame(5.0f);
        tailFlame.setFillColor(sf::Color(255, 200, 70));
        tailFlame.setPosition({199.0f, py - 8.0f});
        window.draw(tailFlame);

        drawText("ENEMIES", 800, 90, 25);

        // Enemy look by role (Warrior / Healer / Archer)
        auto roleScale = [](Enemy::Role r) {
            if (r == Enemy::Role::Healer) return 0.9f;
            if (r == Enemy::Role::Archer) return 0.95f;
            return 1.0f;
        };
        auto roleWeapon = [](Enemy::Role r) {
            if (r == Enemy::Role::Healer) return WeaponStyle::Staff;
            if (r == Enemy::Role::Archer) return WeaponStyle::Bow;
            return WeaponStyle::Sword;
        };
        auto roleColor = [](Enemy::Role r) {
            if (r == Enemy::Role::Healer) return sf::Color(120, 230, 150);
            if (r == Enemy::Role::Archer) return sf::Color(240, 170, 80);
            return sf::Color(230, 95, 95);
        };

        for (int i = 0; i < static_cast<int>(enemies.size()); ++i) {
            float y = 145.0f + i * 105.0f;
            if (y > 460.0f) break;

            Enemy& enemy = *enemies[i];

            sf::RectangleShape card({560, 90});
            card.setPosition({640, y});
            card.setFillColor(i == selectedEnemy ? sf::Color(75, 57, 76) : sf::Color(36, 39, 55));
            card.setOutlineThickness(2);
            card.setOutlineColor(i == selectedEnemy ? sf::Color(240, 190, 95) : sf::Color(80, 85, 110));
            window.draw(card);

            // Boss look: bigger, unique color, pulsing aura
            bool isBoss = enemy.isBoss();
            Enemy::Role role = enemy.getRole();
            float enemyScale = isBoss ? 1.5f : roleScale(role);
            WeaponStyle enemyWeapon = isBoss ? bossWeaponFor(enemy)
                                             : roleWeapon(role);
            bool enemyRanged = isBoss ? bossActionIsRanged(enemy)
                                      : (role != Enemy::Role::Warrior);

            sf::Color enemyColor = roleColor(role);
            if (isBoss) {
                const std::string& ename = enemy.getName();
                if (ename == "Inferno King")        enemyColor = sf::Color(255, 120, 60);
                else if (ename == "Frost Sovereign") enemyColor = sf::Color(140, 220, 255);
                else                                enemyColor = sf::Color(240, 200, 90);
            }

            // White flash when this enemy takes a hit
            if (i < enemyHitFlashes.size() && enemyHitFlashes[i] > 0.0f) {
                enemyColor = sf::Color(255, 255, 255);
            }

            float enemyX = 700.0f;
            float enemyY = y + 5.0f;
            bool enemyIsAttacking = false;

            if (combatState == CombatState::EnemyAttacking && i == currentAttackerIndex) {
                enemyIsAttacking = true;
                // Melee attacks lunge; casts and throws stay at range
                if (!enemyRanged) {
                    float progress = combatTimer / 0.8f;
                    float lunge = std::sin(progress * 3.14159f) * -250.0f;
                    enemyX += lunge;
                }
            }
            drawStickman(enemyX, enemyY, enemyIsAttacking,
                         enemyColor, enemyScale, 255, enemyWeapon, isBoss, true);

            std::string name = enemy.getName();
            if (isBoss) name += " (BOSS)";
            drawText(name, 760, y + 8, 18);

            // Small HP bar floating above the enemy's head
            float displayHP = i < enemyDisplayHP.size() ? enemyDisplayHP[i]
                                                          : static_cast<float>(enemy.getCurrentHP());
            drawHealthBar(enemyX - 30.0f, y - 12.0f, 60.0f, displayHP, enemy.getMaxHP());

            if (enemy.isBurning()) {
                drawTextCentered("BURNING", 1110, y + 40, 13, sf::Color(255, 150, 60));
            } else if (enemy.isStunned()) {
                drawTextCentered("CONCUSSED", 1110, y + 40, 13, sf::Color(240, 220, 120));
            }
        }

        // Projectiles for ranged attacks in flight
        if (combatState == CombatState::PlayerAttacking && !playerMelee
            && selectedEnemy < enemies.size()) {
            float t = std::clamp(combatTimer / 0.8f, 0.0f, 1.0f);
            float toY = 150.0f + selectedEnemy * 105.0f + 45.0f;
            float px = 235.0f + (690.0f - 235.0f) * t;
            float py = 280.0f + (toY - 280.0f) * t;
            if (playerWeapon == WeaponStyle::Bow) {
                drawLimb(px - 11.0f, py, px + 11.0f, py, 3.0f, sf::Color(240, 240, 240));
            } else {
                sf::CircleShape orb(7.0f);
                orb.setFillColor(sf::Color(190, 140, 255));
                orb.setPosition({px - 7.0f, py - 7.0f});
                window.draw(orb);
            }
        }
        if (combatState == CombatState::EnemyAttacking
            && currentAttackerIndex >= 0
            && currentAttackerIndex < static_cast<int>(enemies.size())) {
            const Enemy& atk = *enemies[currentAttackerIndex];
            bool ranged = atk.isBoss() ? bossActionIsRanged(atk)
                                       : atk.getRole() != Enemy::Role::Warrior;
            // Heals happen on the enemy side, nothing flies at the player
            bool heals = atk.getLastKind() == Enemy::ActionKind::HealSelf
                      || atk.getLastKind() == Enemy::ActionKind::HealAlly;
            if (ranged && !heals) {
                float t = std::clamp(combatTimer / 0.8f, 0.0f, 1.0f);
                float fromY = 150.0f + currentAttackerIndex * 105.0f + 45.0f;
                float px = 690.0f + (235.0f - 690.0f) * t;
                float py = fromY + (280.0f - fromY) * t;

                const std::string& aname = atk.getName();
                bool skullThrow = atk.isBoss()
                              && atk.getLastKind() == Enemy::ActionKind::Attack
                              && ((aname == "Inferno King" && atk.getLastValue() == 11)
                               || (aname == "The Final Guardian" && atk.getLastValue() == 16));

                if (!atk.isBoss() && atk.getRole() == Enemy::Role::Archer) {
                    // Enemy archer's arrow
                    drawLimb(px - 11.0f, py, px + 11.0f, py, 3.0f, sf::Color(240, 240, 240));
                } else if (skullThrow) {
                    // A burning skull arcs toward the player
                    sf::CircleShape skull(9.0f);
                    skull.setFillColor(sf::Color(255, 140, 50));
                    skull.setPosition({px - 9.0f, py - 9.0f});
                    window.draw(skull);
                    sf::CircleShape eyeS(2.0f);
                    eyeS.setFillColor(sf::Color(60, 20, 10));
                    eyeS.setPosition({px - 5.0f, py - 4.0f});
                    window.draw(eyeS);
                    eyeS.setPosition({px + 2.0f, py - 4.0f});
                    window.draw(eyeS);
                    sf::RectangleShape flame({5.0f, 13.0f});
                    flame.setFillColor(sf::Color(255, 210, 90));
                    flame.setPosition({px - 2.0f, py - 22.0f});
                    window.draw(flame);
                } else if (aname == "The Final Guardian"
                           && atk.getLastKind() == Enemy::ActionKind::PoisonAttack) {
                    // Arrow Rain: a volley of arrows
                    drawLimb(px - 11.0f, py, px + 11.0f, py, 3.0f, sf::Color(240, 240, 240));
                    drawLimb(px - 18.0f, py + 14.0f, px + 4.0f, py + 14.0f, 3.0f, sf::Color(240, 240, 240));
                    drawLimb(px - 4.0f, py - 14.0f, px + 18.0f, py - 14.0f, 3.0f, sf::Color(240, 240, 240));
                } else if (atk.getLastKind() == Enemy::ActionKind::Freeze) {
                    // Frostbite shard
                    sf::CircleShape shard(8.0f);
                    shard.setFillColor(sf::Color(140, 220, 255));
                    shard.setPosition({px - 8.0f, py - 8.0f});
                    window.draw(shard);
                } else if (!atk.isBoss()) {
                    // Enemy healer's weak attack orb
                    sf::CircleShape orb(7.0f);
                    orb.setFillColor(sf::Color(140, 235, 160));
                    orb.setPosition({px - 7.0f, py - 7.0f});
                    window.draw(orb);
                } else {
                    // Frost Sovereign: Ice Lance orb
                    sf::CircleShape orb(8.0f);
                    orb.setFillColor(sf::Color(160, 225, 255));
                    orb.setPosition({px - 8.0f, py - 8.0f});
                    window.draw(orb);
                }
            }
        }

        // Details of the highlighted enemy, under the enemy cards
        if (!enemies.empty() && selectedEnemy >= 0
            && selectedEnemy < static_cast<int>(enemies.size())) {
            const Enemy& sel = *enemies[selectedEnemy];
            std::string selName = sel.getName();
            if (sel.isBoss()) selName += " (BOSS)";
            drawText(selName, 700, 475, 20);

            float selHP = selectedEnemy < static_cast<int>(enemyDisplayHP.size())
                        ? enemyDisplayHP[selectedEnemy]
                        : static_cast<float>(sel.getCurrentHP());
            drawHealthBar(700, 505, 390, selHP, sel.getMaxHP());
            drawText(std::to_string(sel.getCurrentHP()) + " / "
                     + std::to_string(sel.getMaxHP()), 700, 521, 16);
        }

        // Fading ghosts of defeated enemies
        for (const auto& g : ghosts) {
            std::uint8_t a = static_cast<std::uint8_t>(255 * std::clamp(g.life / 0.6f, 0.0f, 1.0f));
            drawStickman(g.x, g.y, false, sf::Color(230, 95, 95), g.scale, a, WeaponStyle::None, false, true);
        }

        drawText(message, 35, 565, 18);

        if (combatState == CombatState::PlayerIdle) {
            addButton("Attack", 40, 605, 150, 55, [this] { startAttack(false); });
            addButton(baseSkillLabel(), 200, 605, 165, 55, [this] { startAttack(true); });

            // Skill unlocked after the first boss (floor 4+)
            if (floor >= 4) {
                if (cls == "Warrior") {
                    addButton("Shield", 375, 605, 165, 55, [this] {
                        if (!player->activateShield()) {
                            message = player->getMana() < 4 ? "Not enough mana!"
                                                            : "Shield is not ready yet!";
                            return;
                        }
                        message = "You raise your shield! (+" +
                                  std::to_string(player->getShieldDefense()) +
                                  " defense for 2 turns)";
                        performEnemyPhase();
                    });
                } else if (cls == "Mage") {
                    addButton("Fireball", 375, 605, 165, 55,
                              [this] { startSkillUse(PendingAction::Fireball); });
                } else {
                    addButton("Fire Arrow", 375, 605, 165, 55,
                              [this] { startSkillUse(PendingAction::FireArrow); });
                }
            }

            // Skill unlocked after the second boss (floor 7+)
            if (floor >= 7) {
                if (cls == "Warrior") {
                    addButton("Shield Bash", 550, 605, 165, 55,
                              [this] { startSkillUse(PendingAction::ShieldBash); });
                } else if (cls == "Mage") {
                    addButton("Heal Spell", 550, 605, 165, 55, [this] {
                        if (!player->activateHealSpell()) {
                            message = player->getMana() < 3 ? "Not enough mana!"
                                                            : "The healing spell is still recovering!";
                            return;
                        }
                        message = "Healing spell active: 25% HP per turn for 2 turns.";
                        performEnemyPhase();
                    });
                } else {
                    addButton("Arrow Rain", 550, 605, 165, 55,
                              [this] { startSkillUse(PendingAction::ArrowRain); });
                }
            }

            addButton("Heal (" + std::to_string(player->getHealCharges()) + ")",
                      725, 605, 150, 55, [this] {
                if (!player->spendHealCharge()) { message = "No heals remaining!"; return; }
                int before = player->getCurrentHP();
                player->drinkPotion();
                int healed = player->getCurrentHP() - before;
                message = "You recovered " + std::to_string(healed) + " HP!";
                spawnDamageNumber("+" + std::to_string(healed),
                                  190.0f, 200.0f, sf::Color(90, 230, 120), 24);
                performEnemyPhase();
            });

            addButton("SKIP FLOOR (TEST)", 1050, 605, 210, 55, [this] {
                message = "Floor skipped (test).";
                completeFloor();
            });
        }

        drawText("XP: " + std::to_string(player->getExperience()), 850, 590, 18);
    }

    // ---------------- Credits ----------------
    else if (screen == Screen::Credits) {
        drawText("CREDITS", 510, 180, 36);
        drawText("Created by Salama and Badee.", 460, 280, 23);
        addButton("Back", 480, 580, 320, 55, [this] { screen = Screen::MainMenu; });
    }

    // ---------------- Options ----------------
    else if (screen == Screen::Options) {
        drawText("OPTIONS", 500, 180, 36);
        drawText("Settings will be expanded later.", 370, 280, 23);
        addButton("Back", 480, 580, 320, 55, [this] { screen = Screen::MainMenu; });
    }

    // ---------------- Game Over ----------------
    else if (screen == Screen::GameOver) {
        drawText("YOU HAVE FALLEN", 420, 200, 38);
        drawText(message, 330, 275, 21);
        addButton("Retry Floor", 430, 340, 420, 65, [this] { retryFloor(); });
        addButton("Main Menu", 430, 430, 420, 65, [this] { screen = Screen::MainMenu; });
    }

    // ---------------- Victory ----------------
    else if (screen == Screen::Victory) {
        drawText("YOU BECAME 3D!", 400, 190, 42);
        addButton("Main Menu", 430, 490, 420, 65, [this] { screen = Screen::MainMenu; });
    }

    // Overlay effects on top of everything
    drawDamageNumbers();
    drawFloorBanner();

    window.display();
}