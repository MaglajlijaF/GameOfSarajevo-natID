//
//  World: the complete game state of one stage and the rules of the game.
//  It knows nothing about graphics, so the same class is used by the GUI, by the
//  Q-learning trainer and by the console program.
//
//  Enemy agents:
//    Street enemy  (simple reflex agent)   - patrols randomly, steps towards the player if within 5 tiles
//    Pickpocket    (stochastic agent)      - like a Pacman ghost: with probability p it steps towards the
//                                            player, otherwise it takes a uniformly random legal step
//    Hunter        (A* search, BFS for comparison) - replans the shortest path to the player every tick
//    Boss          (A* + utility-based agent) - chooses the action with the highest utility
//
#pragma once
#include <vector>
#include <random>
#include "Grid.h"
#include "Search.h"
#include "Levels.h"

enum class EnemyType : int { Street = 0, Stochastic, Hunter, Boss };

struct Enemy
{
    EnemyType type = EnemyType::Street;
    Pos pos;
    int hp = 1;
    int maxHp = 1;
    bool alive = true;
    int dir = -1;                   //current patrol direction
    bool chasing = false;           //street enemy: is the player within its sight?
    std::vector<Pos> plan;          //A* path (hunter, boss) - drawn with 'P'
    int healCooldown = 0;           //boss
    int summonCooldown = 0;         //boss
    bool summoned = false;          //street enemy summoned by the boss
    int flash = 0;                  //ticks to draw the "hit" flash
};

enum class BossAction : int { Chase = 0, Attack, Retreat, Heal, Summon, Count };

struct BossDecision
{
    BossAction action = BossAction::Chase;
    double utility[(int) BossAction::Count] = {};
};

//what happened during one step (used for the reward of the Q-learning agent)
struct Events
{
    int damageTaken = 0;
    int kills = 0;
    int bossDamage = 0;
    bool key = false;
    bool cleared = false;
    bool died = false;
    bool bump = false;              //tried to walk into a wall / enemy
    bool wastedAttack = false;      //attacked with nobody around
};

struct StepResult
{
    double reward = 0;
    bool done = false;
    Events ev;
};

class World
{
public:
    static constexpr int cPlayerMaxHp = 10;
    static constexpr int cStreetSight = 5;
    static constexpr int cBossMaxHp = 15;
    static constexpr int cMaxMinions = 3;

protected:
    int _stage = 0;
    Grid _grid;
    std::mt19937 _rng;

    Pos _player;
    Pos _playerStart;
    int _hp = cPlayerMaxHp;
    int _invulnerable = 0;          //ticks without damage after being hit
    int _playerFlash = 0;           //ticks to draw the sword swing
    bool _attackReady = true;       //human mode: one attack per enemy tick
    bool _hasKey = false;
    bool _cleared = false;
    bool _dead = false;
    int _tick = 0;
    int _bossLowestHp = cBossMaxHp; //for the reward: only new damage counts

    std::vector<Enemy> _enemies;
    Events _ev;                     //events since the last call of takeEvents()

    double _stochasticChaseProb = 0.6;
    bool _compareBFS = true;
    BossDecision _bossDecision;

    //search statistics for the debug panel
    SearchStats _lastAStar, _lastBFS;
    double _sumAStarExpanded = 0, _sumBFSExpanded = 0, _sumAStarMicros = 0, _sumBFSMicros = 0;
    int _searchCount = 0;

protected:
    bool isFreeForEnemy(const Pos& p) const;
    int enemyAt(const Pos& p) const;
    void hitPlayer(int dmg);
    void moveEnemyTo(Enemy& e, const Pos& target, int dmg);
    std::vector<int> legalDirs(const Pos& p) const;
    int greedyDirTowards(const Pos& from, const Pos& to, bool randomTies);

    void tickStreet(Enemy& e);
    void tickStochastic(Enemy& e);
    void tickHunter(Enemy& e);
    void tickBoss(Enemy& e, std::vector<Enemy>& newEnemies);
    std::vector<Pos> planPath(const Pos& from, const Pos& to);
    void onPlayerEnteredTile();

public:
    World();

    void loadStage(int idx, unsigned seed);
    void restartStage(unsigned seed) { loadStage(_stage, seed); }

    //human / AI input: move or attack (returns false if nothing happened)
    bool playerAct(Action a);
    //all enemies make one move
    void enemiesTick();
    //one step of the MDP used by Q-learning: player acts, then the enemies move
    StepResult step(Action a);
    static double reward(const Events& ev);
    Events takeEvents();

    void setStochasticChaseProb(double p) { _stochasticChaseProb = p; }
    double getStochasticChaseProb() const { return _stochasticChaseProb; }
    void setCompareBFS(bool b) { _compareBFS = b; }

    int stage() const { return _stage; }
    const LevelDef& level() const { return levels::get(_stage); }
    const Grid& grid() const { return _grid; }
    const Pos& player() const { return _player; }
    int hp() const { return _hp; }
    int invulnerable() const { return _invulnerable; }
    int playerFlash() const { return _playerFlash; }
    bool hasKey() const { return _hasKey; }
    bool gateOpen() const { return _hasKey; }
    bool isCleared() const { return _cleared; }
    bool isDead() const { return _dead; }
    bool isOver() const { return _cleared || _dead; }
    int tick() const { return _tick; }
    const std::vector<Enemy>& enemies() const { return _enemies; }
    const Enemy* boss() const;
    const BossDecision& bossDecision() const { return _bossDecision; }

    //actions that can change something when the player stands on p (bit a = action a):
    //moves onto walkable tiles, and Attack only when an enemy is within reach
    unsigned legalActions(const Pos& p) const;
    unsigned legalActions() const { return legalActions(_player); }

    //nearest living enemy with |dr|<=radius and |dc|<=radius, nullptr if none
    const Enemy* nearestEnemy(int radius) const;

    const SearchStats& lastAStar() const { return _lastAStar; }
    const SearchStats& lastBFS() const { return _lastBFS; }
    int searchCount() const { return _searchCount; }
    double avgAStarExpanded() const { return _searchCount ? _sumAStarExpanded / _searchCount : 0; }
    double avgBFSExpanded() const { return _searchCount ? _sumBFSExpanded / _searchCount : 0; }
    double avgAStarMicros() const { return _searchCount ? _sumAStarMicros / _searchCount : 0; }
    double avgBFSMicros() const { return _searchCount ? _sumBFSMicros / _searchCount : 0; }
};

const char* enemyTypeName(EnemyType t);
const char* bossActionName(BossAction a);
