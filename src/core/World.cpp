#include "World.h"
#include <algorithm>

const char* enemyTypeName(EnemyType t)
{
    switch (t)
    {
        case EnemyType::Street:     return "Street enemy (reflex)";
        case EnemyType::Stochastic: return "Pickpocket (stochastic)";
        case EnemyType::Hunter:     return "Hunter (A*)";
        case EnemyType::Boss:       return "Boss (A* + utility)";
    }
    return "?";
}

const char* bossActionName(BossAction a)
{
    static const char* names[] = { "CHASE", "ATTACK", "RETREAT", "HEAL", "SUMMON" };
    int i = (int) a;
    return (i >= 0 && i < (int) BossAction::Count) ? names[i] : "?";
}

World::World()
: _rng(12345)
{
    loadStage(0, 12345);
}

void World::loadStage(int idx, unsigned seed)
{
    if (idx < 0 || idx >= levels::cCount)
        idx = 0;
    _stage = idx;
    _rng.seed(seed);
    _enemies.clear();
    _hp = cPlayerMaxHp;
    _invulnerable = 0;
    _playerFlash = 0;
    _attackReady = true;
    _hasKey = false;
    _cleared = false;
    _dead = false;
    _tick = 0;
    _bossLowestHp = cBossMaxHp;
    _ev = Events();
    _bossDecision = BossDecision();

    std::vector<std::string> rows = levels::get(idx).map;
    for (int r = 0; r < (int) rows.size(); ++r)
    {
        for (int c = 0; c < (int) rows[r].size(); ++c)
        {
            char ch = rows[r][c];
            Enemy e;
            e.pos = Pos(r, c);
            bool isEnemy = true;
            switch (ch)
            {
                case 'P': _player = _playerStart = Pos(r, c); isEnemy = false; break;
                case 'h': e.type = EnemyType::Street;     e.hp = e.maxHp = 2; break;
                case 'd': e.type = EnemyType::Stochastic; e.hp = e.maxHp = 2; break;
                case 'H': e.type = EnemyType::Hunter;     e.hp = e.maxHp = 3; break;
                case 'B': e.type = EnemyType::Boss;       e.hp = e.maxHp = cBossMaxHp; e.summonCooldown = 6; break;
                default:  isEnemy = false; continue;
            }
            rows[r][c] = tile::Street;
            if (isEnemy)
                _enemies.push_back(e);
        }
    }
    _grid.init(rows);
}

const Enemy* World::boss() const
{
    for (const auto& e : _enemies)
        if (e.type == EnemyType::Boss)
            return &e;
    return nullptr;
}

const Enemy* World::nearestEnemy(int radius) const
{
    const Enemy* best = nullptr;
    int bestDist = 1000;
    for (const auto& e : _enemies)
    {
        if (!e.alive || chebyshev(e.pos, _player) > radius)
            continue;
        int d = manhattan(e.pos, _player);
        if (d < bestDist)
        {
            bestDist = d;
            best = &e;
        }
    }
    return best;
}

int World::enemyAt(const Pos& p) const
{
    for (size_t i = 0; i < _enemies.size(); ++i)
        if (_enemies[i].alive && _enemies[i].pos == p)
            return (int) i;
    return -1;
}

bool World::isFreeForEnemy(const Pos& p) const
{
    return _grid.walkable(p, gateOpen()) && enemyAt(p) < 0 && p != _player;
}

std::vector<int> World::legalDirs(const Pos& p) const
{
    std::vector<int> dirs;
    for (int d = 0; d < cNumMoves; ++d)
    {
        Pos q = moved(p, d);
        if (q == _player || isFreeForEnemy(q))
            dirs.push_back(d);
    }
    return dirs;
}

int World::greedyDirTowards(const Pos& from, const Pos& to, bool randomTies)
{
    std::vector<int> best;
    int bestDist = 1000000;
    for (int d : legalDirs(from))
    {
        int dist = manhattan(moved(from, d), to);
        if (dist < bestDist)
        {
            bestDist = dist;
            best.clear();
        }
        if (dist == bestDist)
            best.push_back(d);
    }
    if (best.empty())
        return -1;
    if (!randomTies)
        return best.front();
    std::uniform_int_distribution<int> pick(0, (int) best.size() - 1);
    return best[pick(_rng)];
}

void World::hitPlayer(int dmg)
{
    if (_invulnerable > 0 || _dead || _cleared)
        return;
    _hp -= dmg;
    _ev.damageTaken += dmg;
    _invulnerable = 3;
    if (_hp <= 0)
    {
        _hp = 0;
        _dead = true;
        _ev.died = true;
    }
}

void World::moveEnemyTo(Enemy& e, const Pos& target, int dmg)
{
    if (target == _player)
    {
        hitPlayer(dmg);                 //enemy attacks instead of stepping onto the player
        return;
    }
    if (isFreeForEnemy(target))
        e.pos = target;
}

void World::onPlayerEnteredTile()
{
    char t = _grid.at(_player);
    if (t == tile::Key && !_hasKey)
    {
        _hasKey = true;
        _ev.key = true;
        _grid.set(_player, tile::Street);
    }
    else if (t == tile::Exit)
    {
        _cleared = true;
        _ev.cleared = true;
    }
}

unsigned World::legalActions(const Pos& p) const
{
    unsigned mask = 0;
    for (int a = 0; a < cNumMoves; ++a)
        if (_grid.walkable(moved(p, a), gateOpen()))
            mask |= 1u << a;
    for (const auto& e : _enemies)
        if (e.alive && chebyshev(e.pos, p) <= 1)
        {
            mask |= 1u << (int) Action::Attack;
            break;
        }
    if (mask == 0)
        mask = (1u << cNumActions) - 1;
    return mask;
}

bool World::playerAct(Action a)
{
    if (isOver())
        return false;

    if (a == Action::Attack)
    {
        if (!_attackReady)
            return false;
        _attackReady = false;
        _playerFlash = 2;
        bool hitSomebody = false;
        for (auto& e : _enemies)
        {
            if (!e.alive || chebyshev(e.pos, _player) > 1)
                continue;
            hitSomebody = true;
            --e.hp;
            e.flash = 2;
            //reward only real progress: a new lowest boss HP (otherwise the agent learns to
            //"farm" the boss - hit it, let it heal, hit it again - instead of finishing it)
            if (e.type == EnemyType::Boss && e.hp < _bossLowestHp)
            {
                _bossLowestHp = e.hp;
                ++_ev.bossDamage;
            }
            if (e.hp <= 0)
            {
                e.alive = false;
                if (!e.summoned)        //minions are summoned endlessly - no reward, or they get farmed too
                    ++_ev.kills;
                if (e.type == EnemyType::Boss)
                {
                    _cleared = true;    //boss defeated -> Grbavica is free
                    _ev.cleared = true;
                }
            }
        }
        if (!hitSomebody)
            _ev.wastedAttack = true;
        return true;
    }

    int dir = (int) a;
    Pos q = moved(_player, dir);
    if (!_grid.walkable(q, gateOpen()) || enemyAt(q) >= 0)
    {
        _ev.bump = true;
        return false;
    }
    _player = q;
    onPlayerEnteredTile();
    return true;
}

std::vector<Pos> World::planPath(const Pos& from, const Pos& to)
{
    SearchStats sa;
    auto path = search::astar(_grid, gateOpen(), from, to, &sa);
    _lastAStar = sa;
    if (_compareBFS)
    {
        SearchStats sb;
        search::bfs(_grid, gateOpen(), from, to, &sb);
        _lastBFS = sb;
        _sumAStarExpanded += sa.expanded;
        _sumBFSExpanded += sb.expanded;
        _sumAStarMicros += sa.micros;
        _sumBFSMicros += sb.micros;
        ++_searchCount;
    }
    return path;
}

//simple reflex agent: condition-action rules on the current percept only
void World::tickStreet(Enemy& e)
{
    e.chasing = manhattan(e.pos, _player) <= cStreetSight;
    if (e.chasing)
    {
        int d = greedyDirTowards(e.pos, _player, false);
        if (d >= 0)
            moveEnemyTo(e, moved(e.pos, d), 1);
        return;
    }
    if (_tick % 2)                      //patrolling is slower
        return;
    std::uniform_real_distribution<double> u(0, 1);
    bool blocked = e.dir < 0 || !isFreeForEnemy(moved(e.pos, e.dir));
    if (blocked || u(_rng) < 0.2)
    {
        auto dirs = legalDirs(e.pos);
        if (dirs.empty())
            return;
        std::uniform_int_distribution<int> pick(0, (int) dirs.size() - 1);
        e.dir = dirs[pick(_rng)];
    }
    moveEnemyTo(e, moved(e.pos, e.dir), 1);
}

//stochastic agent (like the "directional ghost" in Pacman):
//  P(step that gets closest to the player) = p,  P(uniformly random legal step) = 1 - p
void World::tickStochastic(Enemy& e)
{
    auto dirs = legalDirs(e.pos);
    if (dirs.empty())
        return;
    std::uniform_real_distribution<double> u(0, 1);
    int d;
    if (u(_rng) < _stochasticChaseProb)
        d = greedyDirTowards(e.pos, _player, true);
    else
    {
        std::uniform_int_distribution<int> pick(0, (int) dirs.size() - 1);
        d = dirs[pick(_rng)];
    }
    if (d >= 0)
        moveEnemyTo(e, moved(e.pos, d), 1);
}

//goal-based agent with A*: replans the shortest path every tick
void World::tickHunter(Enemy& e)
{
    e.plan = planPath(e.pos, _player);
    if (_tick % 3 == 0)                 //hunters are a bit slower than the player
        return;
    if (e.plan.size() >= 2)
        moveEnemyTo(e, e.plan[1], 2);
}

//utility-based agent: compute the utility of every action and take the best one
void World::tickBoss(Enemy& e, std::vector<Enemy>& newEnemies)
{
    if (e.healCooldown > 0)
        --e.healCooldown;
    if (e.summonCooldown > 0)
        --e.summonCooldown;
    e.plan = planPath(e.pos, _player);

    if (_tick % 2)                      //the boss is big and slow: acts every second tick
        return;

    const double hpFrac = double(e.hp) / e.maxHp;
    const bool strong = hpFrac >= 0.4;
    const int dist = manhattan(e.pos, _player);
    const bool adjacent = chebyshev(e.pos, _player) <= 1;   //the boss reaches diagonals too, like the player
    int minions = 0;
    for (const auto& m : _enemies)
        if (m.alive && m.summoned)
            ++minions;

    BossDecision bd;
    double* U = bd.utility;
    U[(int) BossAction::Chase]   = strong ? 0.8 : 0.2;
    U[(int) BossAction::Attack]  = adjacent ? (strong ? 1.0 : 0.5) : 0.0;
    U[(int) BossAction::Retreat] = strong ? 0.0 : (dist <= 4 ? 0.9 : 0.4);
    U[(int) BossAction::Heal]    = (!strong && e.healCooldown == 0 && e.hp < e.maxHp * 0.6) ? (dist >= 5 ? 0.95 : 0.3) : 0.0;
    U[(int) BossAction::Summon]  = (!strong && e.summonCooldown == 0 && minions < cMaxMinions) ? 0.97 : 0.0;

    int best = 0;
    for (int i = 1; i < (int) BossAction::Count; ++i)
        if (U[i] > U[best])
            best = i;
    bd.action = (BossAction) best;
    _bossDecision = bd;

    switch (bd.action)
    {
        case BossAction::Attack:
            hitPlayer(2);
            break;
        case BossAction::Chase:
            if (e.plan.size() >= 2)
                moveEnemyTo(e, e.plan[1], 2);
            break;
        case BossAction::Retreat:
        {
            int bestDir = -1, bestDist = dist;
            for (int d : legalDirs(e.pos))
            {
                Pos q = moved(e.pos, d);
                if (q == _player)
                    continue;
                int dd = manhattan(q, _player);
                if (dd > bestDist)
                {
                    bestDist = dd;
                    bestDir = d;
                }
            }
            if (bestDir >= 0)
                e.pos = moved(e.pos, bestDir);
            break;
        }
        case BossAction::Heal:
            e.hp = std::min(e.maxHp, e.hp + 1);
            e.healCooldown = 4;
            break;
        case BossAction::Summon:
        {
            e.summonCooldown = 16;
            for (int d = 0; d < cNumMoves; ++d)
            {
                Pos q = moved(e.pos, d);
                bool taken = false;
                for (const auto& ne : newEnemies)
                    taken = taken || ne.pos == q;
                if (!taken && isFreeForEnemy(q))
                {
                    Enemy m;
                    m.type = EnemyType::Street;
                    m.pos = q;
                    m.hp = m.maxHp = 1;
                    m.summoned = true;
                    newEnemies.push_back(m);
                    break;
                }
            }
            break;
        }
        default:
            break;
    }
}

void World::enemiesTick()
{
    if (isOver())
        return;
    ++_tick;
    _attackReady = true;
    if (_invulnerable > 0)
        --_invulnerable;
    if (_playerFlash > 0)
        --_playerFlash;

    std::vector<Enemy> newEnemies;
    for (auto& e : _enemies)
    {
        if (e.flash > 0)
            --e.flash;
        if (!e.alive)
            continue;
        switch (e.type)
        {
            case EnemyType::Street:     tickStreet(e); break;
            case EnemyType::Stochastic: tickStochastic(e); break;
            case EnemyType::Hunter:     tickHunter(e); break;
            case EnemyType::Boss:       tickBoss(e, newEnemies); break;
        }
        if (_dead)
            break;
    }
    for (auto& ne : newEnemies)
        _enemies.push_back(ne);

    //remove dead summoned minions so the vector does not grow forever
    _enemies.erase(std::remove_if(_enemies.begin(), _enemies.end(),
                                  [](const Enemy& e) { return !e.alive && e.summoned && e.flash == 0; }),
                   _enemies.end());
}

Events World::takeEvents()
{
    Events ev = _ev;
    _ev = Events();
    return ev;
}

//reward function of the MDP
double World::reward(const Events& ev)
{
    double r = -1.0;                    //every step costs time
    if (ev.bump)          r -= 2.0;
    if (ev.wastedAttack)  r -= 2.0;
    r -= 20.0 * ev.damageTaken;
    r += 15.0 * ev.kills;
    r += 20.0 * ev.bossDamage;
    if (ev.key)           r += 100.0;
    if (ev.cleared)       r += 300.0;
    if (ev.died)          r -= 200.0;
    return r;
}

StepResult World::step(Action a)
{
    takeEvents();
    playerAct(a);
    _attackReady = true;                //in the MDP every step allows one attack
    enemiesTick();
    StepResult res;
    res.ev = takeEvents();
    res.reward = reward(res.ev);
    res.done = isOver();
    return res;
}
