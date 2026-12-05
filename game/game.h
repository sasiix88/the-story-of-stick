#pragma once
#include <SFML/Graphics.hpp>
#include <cstdint>
#include <functional>
#include <memory>
#include <string>
#include <vector>
#include "Characters/Player.h"
#include "Characters/Enemy.h"
#include "Characters/Pets.h"
#include "Button.h"

// Visual style of the weapon a stickman is holding
enum class WeaponStyle {
    None,
    Sword,
    Staff,
    Bow,
    Club,      // the Inferno King's metal club
    IceStaff,  // the Frost Sovereign's icy staff
    GoldSword, // the Final Guardian's golden blade
    Guard   // shield + sword
};

// Floating combat text (damage numbers, heals)
struct DamageNumber {
    std::string text;
    sf::Vector2f pos;
    float life;          // 1.0 -> 0.0
    sf::Color color;
    unsigned int size;
};

// Fading corpse of a defeated enemy
struct DefeatedGhost {
    float x;
    float y;
    float life;
    float scale;
};

class Game {
private:
    enum class Screen {
        MainMenu,
        ChooseClass,
        Battle,
        Credits,
        Options,
        GameOver,
        Victory
    };

    enum class CombatState {
        PlayerIdle,
        PlayerAttacking,
        EnemyAttacking
    };

    sf::RenderWindow window;
    sf::Font font;

    Screen screen;
    bool fontLoaded;

    std::unique_ptr<Player> player;
    Pets pet;
    std::vector<std::unique_ptr<Enemy>> enemies;

    int selectedEnemy;
    int highestFloor;
    std::string message;
    float animationTime;

    // Combat Animation Tracking
    CombatState combatState;
    float combatTimer;
    bool damageDealt;
    int currentAttackerIndex; // Tracks which enemy is attacking

    // What the player chose to do this turn (drives the attack animation)
    enum class PendingAction {
        BasicAttack,
        BaseSkill,    // renamed 2x damage skill
        FireArrow,    // archer, floor 4+
        Fireball,     // mage, floor 4+
        ShieldBash,   // warrior, floor 7+
        ArrowRain     // archer, floor 7+
    };
    PendingAction pendingAction = PendingAction::BasicAttack;

    // Visual effects
    float playerHitFlash;
    float floorBannerTimer;
    std::string floorBannerText;
    float playerDisplayHP;                       // smoothed HP bar value
    int frozenTurns;                            // player status: frozen turns remaining
    int poisonTurns;                            // player status: poison turns remaining
    bool enemyActionSkipped;                    // enemy turn ended without acting (stun/burn)
    std::vector<float> enemyHitFlashes;          // parallel to enemies
    std::vector<float> enemyDisplayHP;           // parallel to enemies
    std::vector<DamageNumber> damageNumbers;
    std::vector<DefeatedGhost> ghosts;

    std::vector<Button> activeButtons;

    // Loop
    void processEvents();
    void update(float deltaTime);
    void render();

    // Input
    void handleClick(sf::Vector2f position);

    // Drawing helpers
    void drawText(const std::string& text,
                  float x, float y, unsigned int size);
    void drawTextCentered(const std::string& text,
                          float x, float y, unsigned int size,
                          const sf::Color& color);
    void drawTextMiddle(const std::string& text,
                        float centerX, float centerY, unsigned int size,
                        const sf::Color& color);
    void drawMenuBackground();
    void drawBattleBackground();
    WeaponStyle bossWeaponFor(const Enemy& enemy) const;
    bool bossActionIsRanged(const Enemy& enemy) const;
    void drawLimb(float x1, float y1, float x2, float y2,
                  float thickness, const sf::Color& color);
    void drawButton(const std::string& text,
                    float x, float y,
                    float width, float height,
                    bool ghost = false);
    void drawStickman(float x, float y,
                      bool attacking,
                      const sf::Color& color,
                      float scale = 1.0f,
                      std::uint8_t alpha = 255,
                      WeaponStyle weapon = WeaponStyle::None,
                      bool bossAura = false,
                      bool facingLeft = false);
    void drawHealthBar(float x, float y,
                       float width,
                       float current, int maximum);
    void drawDamageNumbers();
    void drawFloorBanner();

    // Effects
    void spawnDamageNumber(const std::string& text,
                           float x, float y,
                           const sf::Color& color,
                           unsigned int size = 24);
    void updateEffects(float deltaTime);

    // Button registration
    void clearButtons();
    void addButton(const std::string& label,
                   float x, float y,
                   float width, float height,
                   std::function<void()> onClick,
                   bool ghost = false);

    // Gameplay
    void startNewGame(const std::string& className);
    void createEnemyGroup();

    // Combat Flow
    void startAttack(bool useSkill);
    void startSkillUse(PendingAction action);
    void beginPlayerTurn();
    std::string baseSkillLabel() const;
    int burnDamagePerTurn() const;
    void updateCombat(float deltaTime);
    void resolveEnemyAction();
    void performEnemyPhase();
    void presentEnemyAction(Enemy& actor);
    void removeDefeatedEnemies();
    void completeFloor();
    void retryFloor();

    // Persistence
    void saveGame();
    bool loadGame();
    bool hasSaveFile() const;

public:
    Game();
    void run();
};