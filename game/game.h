#pragma once
#include <SFML/Graphics.hpp>
#include <functional>
#include <memory>
#include <string>
#include <vector>
#include "Characters/Player.h"
#include "Characters/Enemy.h"
#include "Characters/Pets.h"
#include "Button.h"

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
    std::vector<Enemy> enemies;

    int selectedEnemy;
    int highestFloor;
    std::string message;
    float animationTime;

    // Combat Animation Tracking
    CombatState combatState;
    float combatTimer;
    bool damageDealt;
    bool isSkillAttack;
    int currentAttackerIndex; // Tracks which enemy is attacking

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
    void drawButton(const std::string& text,
                    float x, float y,
                    float width, float height);
    void drawStickman(float x, float y,
                      bool enemy, bool attacking);
    void drawHealthBar(float x, float y,
                       float width,
                       int current, int maximum);

    // Button registration
    void clearButtons();
    void addButton(const std::string& label,
                   float x, float y,
                   float width, float height,
                   std::function<void()> onClick);

    // Gameplay
    void startNewGame(const std::string& className);
    void createEnemyGroup();
    
    // Combat Flow
    void startAttack(bool useSkill);
    void updateCombat(float deltaTime);
    void performEnemyPhase();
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