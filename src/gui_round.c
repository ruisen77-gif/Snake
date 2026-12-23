#include "gui_round.h"
#include "sound.h"

/* 只负责计时、输入和音效，游戏规则沿用 game.c 和 snake.c。 */
static void ResetTime(GuiRound *r, DWORD now)
{
    r->lastTick = now;
    r->lastMove = now;
}

void GuiRoundStart(GuiRound *r, DWORD now)
{
    ResetTime(r, now);
    r->turned = 0;
    GuiInputClear();
}

void GuiRoundResume(GuiRound *r, Game *g, DWORD now)
{
    if (g->state != STATE_PAUSED) return;
    PauseGame(g);
    ResetTime(r, now);
    GuiInputClear();
    /* 本步转向锁要保留，防止暂停后在同一步内二次转向。 */
}

static void Turn(GuiRound *r, Snake *s, InputKey key)
{
    if (r->turned) return;
    int old = s->direction;
    switch (key)
    {
        case INPUT_UP:    ChangeDirection(s, UP);    break;
        case INPUT_DOWN:  ChangeDirection(s, DOWN);  break;
        case INPUT_LEFT:  ChangeDirection(s, LEFT);  break;
        case INPUT_RIGHT: ChangeDirection(s, RIGHT); break;
        default: return;
    }
    r->turned = (s->direction != old);
}

RoundAction GuiRoundStep(GuiRound *r, Game *g, DWORD now, int active)
{
    if (g->state != STATE_PLAYING && g->state != STATE_PAUSED)
        return ROUND_IDLE;

    DWORD elapsed = now - r->lastTick;
    r->lastTick = now;
    GuiEvent e;
    
    /*
     * 输入队列优先处理窗口失焦事件，
     * 确保快速切换窗口时仍能自动暂停游戏。
     */    
    int have = GuiNextEvent(&e);
    if (!active || (have && e.type == GUI_FOCUS_LOST))
    {
        int changed = g->state == STATE_PLAYING;
        if (changed) g->state = STATE_PAUSED;
        GuiInputClear();
        ResetTime(r, now);
        return changed ? ROUND_REDRAW : ROUND_IDLE;
    }

    int oldMs = g->redMs;
    TickBonus(g, (unsigned)elapsed);
    int dirty = oldMs != g->redMs;
    for (; have; have = GuiNextEvent(&e))
    {
        if (e.type != GUI_KEY) continue;
        if (e.key == INPUT_EXIT)
        {
            g->state = STATE_PAUSED;
            GuiInputClear();
            ResetTime(r, now);
            return ROUND_MENU;
        }
        if (e.key == INPUT_SOUND)
        {
            SoundSetEnabled(!SoundIsEnabled());
            if (SoundIsEnabled()) SoundPlay(SOUND_CONFIRM);
            dirty = 1;
        }
        else if (e.key == INPUT_PAUSE)
        {
            PauseGame(g);
            SoundPlay(g->state == STATE_PAUSED ? SOUND_PAUSE : SOUND_CONFIRM);
            ResetTime(r, now);
            GuiInputClear();
            return ROUND_REDRAW;
        }
        else if (g->state == STATE_PLAYING)
            Turn(r, &g->snake, e.key);
    }

    /* 游戏移动计时与延迟补偿 */
    if (g->state == STATE_PLAYING)
    {
        /* 保存本次移动使用的时间间隔 */
        DWORD interval = (DWORD)g->speed;
    
        /* 计算距离上一次移动经过的时间 */
        DWORD moveElapsed = now - r->lastMove;
    
        if (interval > 0 && moveElapsed >= interval)
        {
            int eaten = g->eaten;
            int whites = g->whiteCount;
        
            /*
             * 正常情况下按固定时间间隔推进，
             * 保留多余时间，减少累计误差。
             *
             * 如果延迟达到两个移动周期，
             * 放弃积压时间，避免连续移动。
             */
            if (moveElapsed >= interval * 2)
            {
                r->lastMove = now;
            }
            else
            {
                r->lastMove += interval;
            }
        
            /* 更新游戏逻辑 */
            UpdateGame(g);
        
            /* 允许下一次转向 */
            r->turned = 0;
        
            /* 判断游戏是否结束 */
            if (g->state == STATE_WIN ||
                g->state == STATE_GAMEOVER)
            {
                SoundPlay(g->state == STATE_WIN
                          ? SOUND_WIN
                          : SOUND_GAMEOVER);
                
                GuiInputClear();
                
                return ROUND_FINISHED;
            }
        
            /* 判断是否吃到食物 */
            if (g->eaten > eaten)
            {
                SoundPlay(g->whiteCount > whites
                          ? SOUND_EAT
                          : SOUND_EAT_RED);
            }
        
            /* 通知主循环重新绘制画面 */
            dirty = 1;
        }
    }
    return dirty ? ROUND_REDRAW : ROUND_IDLE;
}
