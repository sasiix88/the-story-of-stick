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
      isSkillAttack(false),
      currentAttackerIndex(-1) {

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
}

// -----------------------------------------------------------
// Drawing helpers
// -----------------------------------------------------------

void Game::drawText(const std::string& value,
                    float x, float y, unsigned int size) {
    if (!fontLoaded) return;

    sf::Text text(font, value, size);
    text.setFillColor(sf::Color(235, 235, 245));
    text.setPosition({x, y});
    window.draw(text);
}

void Game::drawButton(const std::string& label,
                      float x, float y,
                      float width, float height) {
    sf::RectangleShape button({width, height});
    button.setPosition({x, y});
    
    sf::Vector2f mousePos = window.mapPixelToCoords(sf::Mouse::getPosition(window));
    sf::FloatRect bounds({x, y}, {width, height});
    bool hovered = bounds.contains(mousePos);

    if (hovered) {
        button.setFillColor(sf::Color(80, 90, 130));
        button.setOutlineColor(sf::Color(240, 190, 95));
    } else {
        button.setFillColor(sf::Color(45, 49, 68));
        button.setOutlineColor(sf::Color(110, 125, 165));
    }
    
    button.setOutlineThickness(2.0f);
    window.draw(button);

    if (fontLoaded) {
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
                         float width, int current, int maximum) {
    sf::RectangleShape background({width, 12.0f});
    background.setPosition({x, y});
    background.setFillColor(sf::Color(65, 35, 45));
    window.draw(background);

    float ratio = maximum > 0
        ? std::clamp(static_cast<float>(current) /
                     static_cast<float>(maximum), 0.0f, 1.0f)
        : 0.0f;

    sf::RectangleShape health({width * ratio, 12.0f});
    health.setPosition({x, y});
    health.setFillColor(sf::Color(80, 210, 125));
    window.draw(health);
}

void Game::drawStickman(float x, float y,
                        bool enemy, bool attacking) {
    float bounce = std::sin(animationTime * 5.0f) * 3.0f;
    y += bounce;

    sf::Color color = enemy
        ? sf::Color(230, 95, 95)
        : sf::Color(115, 190, 255);

    sf::CircleShape head(19.0f);
    head.setFillColor(color);
    head.setPosition({x - 19.0f, y});
    window.draw(head);

    sf::RectangleShape body({8.0f, 55.0f});
    body.setFillColor(color);
    body.setPosition({x - 4.0f, y + 38.0f});
    window.draw(body);

    if (attacking) {
        sf::Vertex arms[] = {
            sf::Vertex{{x, y + 52.0f}, color},
            sf::Vertex{{x - 15.0f, y + 75.0f}, color},
            sf::Vertex{{x, y + 52.0f}, color},
            sf::Vertex{{x + 45.0f, y + 50.0f}, color}
        };
        window.draw(arms, 4, sf::PrimitiveType::Lines);
    } else {
        sf::Vertex arms[] = {
            sf::Vertex{{x, y + 52.0f}, color},
            sf::Vertex{{x - 27.0f, y + 75.0f}, color},
            sf::Vertex{{x, y + 52.0f}, color},
            sf::Vertex{{x + 27.0f, y + 72.0f}, color}
        };
        window.draw(arms, 4, sf::PrimitiveType::Lines);
    }

    sf::Vertex legs[] = {
        sf::Vertex{{x, y + 90.0f}, color},
        sf::Vertex{{x - 22.0f, y + 125.0f}, color},
        sf::Vertex{{x, y + 90.0f}, color},
        sf::Vertex{{x + 22.0f, y + 125.0f}, color}
    };
    window.draw(legs, 4, sf::PrimitiveType::Lines);

    if (!enemy) {
        sf::RectangleShape weapon({4.0f, 40.0f});
        weapon.setFillColor(sf::Color(200, 200, 200));
        
        if (attacking) {
            weapon.setRotation(sf::degrees(90.0f));
            weapon.setPosition({x + 40.0f, y + 30.0f});
            
            sf::RectangleShape slash({6.0f, 70.0f});
            slash.setFillColor(sf::Color(255, 255, 255, 180));
            slash.setPosition({x + 50.0f, y + 10.0f});
            window.draw(slash);
        } else {
            weapon.setPosition({x + 25.0f, y + 40.0f});
        }
        window.draw(weapon);
    } else {
        sf::RectangleShape weapon({4.0f, 30.0f});
        weapon.setFillColor(sf::Color(150, 50, 50));
        if (attacking) {
            weapon.setRotation(sf::degrees(-90.0f));
            weapon.setPosition({x - 40.0f, y + 40.0f});
        } else {
            weapon.setPosition({x - 25.0f, y + 50.0f});
        }
        window.draw(weapon);
    }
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
                     std::function<void()> onClick) {
    activeButtons.push_back({
        label,
        sf::FloatRect({x, y}, {width, height}),
        std::move(onClick)
    });
    drawButton(label, x, y, width, height);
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
    createEnemyGroup();
}

void Game::createEnemyGroup() {
    enemies = SpawnManager::createEnemyGroup(player->getFloor(), *player);
    selectedEnemy = 0;
}

void Game::startAttack(bool useSkill) {
    if (!player || enemies.empty() || combatState != CombatState::PlayerIdle) return;

    if (useSkill && player->getMana() < 8) {
        message = "Not enough mana!";
        return;
    }

    combatState = CombatState::PlayerAttacking;
    combatTimer = 0.0f;
    damageDealt = false;
    isSkillAttack = useSkill;
    message = useSkill ? "Casting magic..." : "Attacking!";
}

void Game::updateCombat(float deltaTime) {
    if (combatState == CombatState::PlayerIdle) return;

    combatTimer += deltaTime;

    if (combatTimer > 0.3f && !damageDealt) {
        damageDealt = true;
        
        if (combatState == CombatState::PlayerAttacking) {
            if (selectedEnemy < enemies.size()) {
                int dmg = player->getStats().getAttackPower();
                if (isSkillAttack) {
                    player->spendMana(8);
                    dmg *= 2;
                }
                enemies[selectedEnemy].takeDamage(dmg);
                message = "Hit for " + std::to_string(dmg) + " damage!";
            }
        } else if (combatState == CombatState::EnemyAttacking) {
            int dmg = enemies[currentAttackerIndex].getStats().getAttackPower();
            player->takeDamage(dmg);
            message = "You took " + std::to_string(dmg) + " damage!";
        }
    }

    if (combatTimer > 0.8f) {
        if (combatState == CombatState::PlayerAttacking) {
            removeDefeatedEnemies();
            
            if (enemies.empty()) {
                combatState = CombatState::PlayerIdle;
                completeFloor();
                return;
            }

            if (selectedEnemy < enemies.size()) {
                enemies[selectedEnemy].takeDamage(pet.getAttackBonus() + 4);
                message += " Ember attacked!";
                removeDefeatedEnemies();
            }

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
                while (currentAttackerIndex < enemies.size() && !enemies[currentAttackerIndex].isAlive()) {
                    currentAttackerIndex++;
                }

                if (currentAttackerIndex < enemies.size()) {
                    combatState = CombatState::EnemyAttacking;
                    combatTimer = 0.0f;
                    damageDealt = false;
                    message = enemies[currentAttackerIndex].getName() + " is attacking...";
                } else {
                    message = "Your turn!";
                    combatState = CombatState::PlayerIdle;
                    currentAttackerIndex = -1;
                }
            }
        }
    }
}

void Game::performEnemyPhase() {
    if (!player) return;

    currentAttackerIndex = 0;
    while (currentAttackerIndex < enemies.size() && !enemies[currentAttackerIndex].isAlive()) {
        currentAttackerIndex++;
    }

    if (currentAttackerIndex < enemies.size()) {
        combatState = CombatState::EnemyAttacking;
        combatTimer = 0.0f;
        damageDealt = false;
        message = enemies[currentAttackerIndex].getName() + " is attacking...";
    } else {
        message = "Your turn!";
        combatState = CombatState::PlayerIdle;
    }
}

void Game::removeDefeatedEnemies() {
    enemies.erase(
        std::remove_if(
            enemies.begin(), enemies.end(),
            [](const Enemy& enemy) { return !enemy.isAlive(); }
        ),
        enemies.end()
    );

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

    if (floor >= 15) {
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
    createEnemyGroup();
    return true;
}

// -----------------------------------------------------------
// Render
// -----------------------------------------------------------

void Game::render() {
    sf::Color background(20, 22, 35);
    if (screen != Screen::MainMenu && player) {
        if (player->getFloor() <= 5) background = sf::Color(55, 29, 31);
        else if (player->getFloor() <= 10) background = sf::Color(24, 43, 62);
        else background = sf::Color(44, 35, 59);
    }

    window.clear(background);
    clearButtons();

    // ---------------- Main Menu ----------------
    if (screen == Screen::MainMenu) {
        bool hasSave = hasSaveFile();
        sf::Color volcanic(80, 30, 25);
        sf::Color frozen(20, 45, 70);
        sf::Color ancient(50, 40, 60);

        sf::RectangleShape leftZone({426, 720});
        leftZone.setFillColor(volcanic);
        window.draw(leftZone);

        sf::RectangleShape rightZone({426, 720});
        rightZone.setFillColor(frozen);
        rightZone.setPosition({854, 0});
        window.draw(rightZone);

        sf::RectangleShape centerZone({428, 720});
        centerZone.setFillColor(ancient);
        centerZone.setPosition({426, 0});
        window.draw(centerZone);

        sf::ConvexShape vMountain;
        vMountain.setPointCount(3);
        vMountain.setPoint(0, {0, 720});
        vMountain.setPoint(1, {200, 400});
        vMountain.setPoint(2, {426, 720});
        vMountain.setFillColor(sf::Color(120, 40, 30));
        window.draw(vMountain);

        sf::ConvexShape iceSpike;
        iceSpike.setPointCount(3);
        iceSpike.setPoint(0, {854, 720});
        iceSpike.setPoint(1, {1064, 450});
        iceSpike.setPoint(2, {1280, 720});
        iceSpike.setFillColor(sf::Color(50, 100, 140));
        window.draw(iceSpike);

        sf::RectangleShape pillar1({60, 720});
        pillar1.setFillColor(sf::Color(80, 70, 90));
        pillar1.setPosition({460, 0});
        window.draw(pillar1);
        pillar1.setPosition({760, 0});
        window.draw(pillar1);

        float cx = 640.0f;
        float cy = 320.0f;
        sf::Color heroColor(200, 220, 255);
        sf::CircleShape head(45.0f);
        head.setFillColor(heroColor);
        head.setPosition({cx - 45.0f, cy});
        window.draw(head);
        sf::RectangleShape body({15.0f, 130.0f});
        body.setFillColor(heroColor);
        body.setPosition({cx - 7.5f, cy + 90.0f});
        window.draw(body);

        sf::RectangleShape overlay({500, 300});
        overlay.setFillColor(sf::Color(0, 0, 0, 160));
        overlay.setPosition({390, 60});
        window.draw(overlay);

        drawText("THE STORY OF STICK", 390, 100, 42);
        drawText("Escape the 2D world.", 485, 165, 24);

        addButton("New Game", 480, 260, 320, 55, [this] {
            screen = Screen::ChooseClass;
        });
        if (hasSave) {
            addButton("Continue Game", 480, 330, 320, 55, [this] {
                loadGame();
            });
        }
        addButton("Options", 1080, 30, 170, 45, [this] { screen = Screen::Options; });
        addButton("Leave", 1080, 90, 170, 45, [this] { window.close(); });
        addButton("Credits", 30, 630, 170, 45, [this] { screen = Screen::Credits; });
    }

    // ---------------- Choose Class ----------------
    else if (screen == Screen::ChooseClass) {
        drawText("CHOOSE YOUR CLASS", 405, 145, 36);
        addButton("Warrior - High HP and defense", 350, 260, 580, 60, [this] { startNewGame("Warrior"); });
        addButton("Mage - High attack", 350, 340, 580, 60, [this] { startNewGame("Mage"); });
        addButton("Archer - High speed", 350, 420, 580, 60, [this] { startNewGame("Archer"); });
        addButton("Back", 480, 530, 320, 55, [this] { screen = Screen::MainMenu; });
    }

    // ---------------- Battle ----------------
    else if (screen == Screen::Battle && player) {
        int floor = player->getFloor();
        drawText("THE STORY OF STICK", 35, 20, 28);
        drawText("Floor " + std::to_string(floor) + " / 15", 35, 65, 21);

        std::string region = floor <= 5 ? "Volcanic Depths" : floor <= 10 ? "Frozen Kingdom" : "Ancient Grand Hall";
        drawText(region, 35, 95, 19);

        drawText("PLAYER", 90, 170, 23);
        
        float playerX = 190.0f;
        float playerY = 225.0f;
        bool playerIsAttacking = false;

        if (combatState == CombatState::PlayerAttacking) {
            playerIsAttacking = true;
            float progress = combatTimer / 0.8f;
            float lunge = std::sin(progress * 3.14159f) * 250.0f; 
            playerX += lunge;
        }
        drawStickman(playerX, playerY, false, playerIsAttacking);

        drawText(player->getClassName(), 70, 380, 20);
        drawText("Level " + std::to_string(player->getLevel()), 70, 410, 18);
        drawHealthBar(65, 450, 260, player->getCurrentHP(), player->getMaxHP());
        drawText("HP " + std::to_string(player->getCurrentHP()) + " / " + std::to_string(player->getMaxHP()), 65, 470, 17);
        drawText("Mana " + std::to_string(player->getMana()) + " / " + std::to_string(player->getMaxMana()), 65, 492, 16);
        drawText("PET: " + pet.getName(), 65, 515, 18);
        
        sf::CircleShape petBody(15);
        petBody.setFillColor(sf::Color(235, 170, 70));
        petBody.setPosition({165, 540});
        window.draw(petBody);

        drawText("ENEMIES", 800, 90, 25);

        for (int i = 0; i < static_cast<int>(enemies.size()); ++i) {
            float y = 145.0f + i * 105.0f;
            if (y > 460.0f) break;

            Enemy& enemy = enemies[i];

            sf::RectangleShape card({560, 90});
            card.setPosition({640, y});
            card.setFillColor(i == selectedEnemy ? sf::Color(75, 57, 76) : sf::Color(36, 39, 55));
            card.setOutlineThickness(2);
            card.setOutlineColor(i == selectedEnemy ? sf::Color(240, 190, 95) : sf::Color(80, 85, 110));
            window.draw(card);

            float enemyX = 700.0f;
            float enemyY = y + 5.0f;
            bool enemyIsAttacking = false;

            if (combatState == CombatState::EnemyAttacking && i == currentAttackerIndex) { 
                enemyIsAttacking = true;
                float progress = combatTimer / 0.8f;
                float lunge = std::sin(progress * 3.14159f) * -250.0f; 
                enemyX += lunge;
            }
            drawStickman(enemyX, enemyY, true, enemyIsAttacking);

            std::string name = enemy.getName();
            if (enemy.isBoss()) name += " (BOSS)";
            drawText(name, 760, y + 8, 18);

            drawHealthBar(760, y + 43, 390, enemy.getCurrentHP(), enemy.getMaxHP());
            drawText("HP " + std::to_string(enemy.getCurrentHP()) + " / " + std::to_string(enemy.getMaxHP()), 760, y + 59, 15);
        }

        drawText(message, 35, 565, 18);

        if (combatState == CombatState::PlayerIdle) {
            addButton("Attack", 40, 605, 180, 55, [this] { startAttack(false); });
            addButton("Skill", 235, 605, 180, 55, [this] { startAttack(true); });
            addButton("Heal", 430, 605, 180, 55, [this] {
                if (!player->spendHealCharge()) { message = "No heals remaining!"; return; }
                player->restoreHealth();
                message = "You restored your health!";
                performEnemyPhase();
            });
        }

        drawText("XP: " + std::to_string(player->getExperience()), 850, 590, 18);
    }

    // ---------------- Credits ----------------
    else if (screen == Screen::Credits) {
        drawText("CREDITS", 510, 180, 36);
        drawText("Created by Salama, Badee, and Muhamed.", 300, 280, 23);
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

    window.display();
}