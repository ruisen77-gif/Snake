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
    /* 第四步的队列始终优先返回失焦信号，快速切回也不会漏掉。 */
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

    if (g->state == STATE_PLAYING && now - r->lastMove >= (DWORD)g->speed)
    {
        int eaten = g->eaten, whites = g->whiteCount;
        UpdateGame(g);
        r->turned = 0;
        r->lastMove = now;
        if (g->state == STATE_WIN || g->state == STATE_GAMEOVER)
        {
            SoundPlay(g->state == STATE_WIN ? SOUND_WIN : SOUND_GAMEOVER);
            GuiInputClear();
            return ROUND_FINISHED;
        }
        if (g->eaten > eaten)
            SoundPlay(g->whiteCount > whites ? SOUND_EAT : SOUND_EAT_RED);
        dirty = 1;
    }
    return dirty ? ROUND_REDRAW : ROUND_IDLE;
}
