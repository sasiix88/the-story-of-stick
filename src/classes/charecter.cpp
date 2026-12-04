#include <iostream>


class Character {
public:
    int health;
    int damage;
    int charisma;
    int speed;
    int defense;
    int level = 0;

    Character(int h, int d, int c, int s, int def)
        : health(h), damage(d), charisma(c), speed(s), defense(def) {}

    void levelUp() {
        ++level;
        ++health;
        ++damage;
        ++charisma;
        ++speed;
        ++defense;
    }
};

class Player : public Character {
public:
    Player(int h, int d, int c, int s, int def)
        : Character(h, d, c, s, def) {}
};

class Warrior : public Player {
public:
    Warrior() : Player(100, 15, 5, 8, 12) {}
};

class Mage : public Player {
public:
    Mage() : Player(60, 20, 12, 7, 4) {}
};

class Archer : public Player {
public:
    Archer() : Player(75, 12, 8, 14, 7) {}
};

class Enemy : public Character {
public:
    Enemy(int h, int d, int c, int s, int def)
        : Character(h, d, c, s, def) {}
};

class Boss : public Character {
public:
    Boss(const Character& character) : Character(character) {
        health *= 2;
    }
};


class Monster{

};

class Equipment {

};
class CombatSystem {

};
class Floor {

};
class DropPool {

};
class Biome {

};




int main(){

}