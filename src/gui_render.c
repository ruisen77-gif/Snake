#include "gui.h"
#include "gui_render.h"
#include "config.h"

static HFONT font;

void GuiRenderShutdown(void)
{
    if (font) DeleteObject(font);
    font = NULL;
}

/* 保持原版相邻方块无间隙，左上角为地图格 (0,0)。 */
static void Cell(HDC dc, int x, int y, COLORREF color)
{
    if (x < 0 || x >= MAP_WIDTH || y < 0 || y >= MAP_HEIGHT) return;
    GuiFillRect(dc, GUI_PAD + x * GUI_CELL, GUI_PAD + y * GUI_CELL,
                GUI_CELL, GUI_CELL, color);
}

/* 绘制蛇头眼睛，根据移动方向调整眼睛位置 */
static void DrawSnakeEyes(HDC dc, const Snake *snake)
{
    if (!snake || !snake->head)
    {
        return;
    }

    /* 将蛇头的地图坐标转换为像素坐标 */
    int x = GUI_PAD + snake->head->x * GUI_CELL;
    int y = GUI_PAD + snake->head->y * GUI_CELL;

    /* 眼睛颜色 */
    const COLORREF eyeWhite = RGB(255, 255, 255);
    const COLORREF pupil = RGB(15, 25, 30);

    /* 两只眼睛的相对位置 */
    int x1, y1;
    int x2, y2;

    /* 瞳孔相对于眼睛的偏移 */
    int dx, dy;

    switch (snake->direction)
    {
        case UP:
            x1 = 3;  y1 = 3;
            x2 = 12; y2 = 3;
            dx = 1;
            dy = 0;
            break;

        case DOWN:
            x1 = 3;  y1 = 12;
            x2 = 12; y2 = 12;
            dx = 1;
            dy = 2;
            break;

        case LEFT:
            x1 = 3; y1 = 3;
            x2 = 3; y2 = 12;
            dx = 0;
            dy = 1;
            break;

        case RIGHT:
            x1 = 12; y1 = 3;
            x2 = 12; y2 = 12;
            dx = 2;
            dy = 1;
            break;

        default:
            return;
    }

    /* 绘制两个白色眼球 */
    GuiFillRect(dc, x + x1, y + y1,
                5, 5, eyeWhite);

    GuiFillRect(dc, x + x2, y + y2,
                5, 5, eyeWhite);

    /* 绘制两个黑色瞳孔 */
    GuiFillRect(dc, x + x1 + dx, y + y1 + dy,
                3, 3, pupil);

    GuiFillRect(dc, x + x2 + dx, y + y2 + dy,
                3, 3, pupil);
}

static void Board(HDC dc, const Game *g)
{
    GuiFillRect(dc, GUI_PAD-1, GUI_PAD-1, GUI_BOARD_W+2, GUI_BOARD_H+2,
                RGB(205,205,205));
    for (int y=0; y<MAP_HEIGHT; ++y)
        for (int x=0; x<MAP_WIDTH; ++x)
        {
            COLORREF bg = ((x+y)&1) ? RGB(26,39,54) : RGB(23,34,48);
            Cell(dc,x,y,IsObstacle(&g->map,x,y) ? RGB(118,118,118) : bg);
        }

    Cell(dc,g->food.x,g->food.y,RGB(242,242,242));
    if (g->redMs > 0)
        Cell(dc,g->red.x,g->red.y,RGB(231,72,86));

    /* 绘制蛇头与蛇身 */
    for (const SnakeNode *p = g->snake.head;
         p;
         p = p->next)
    {
        COLORREF color = (p == g->snake.head)
                         ? RGB(22, 198, 12)
                         : RGB(19, 161, 14);
    
        Cell(dc, p->x, p->y, color);
    }
    
    /* 在蛇头上绘制眼睛 */
    DrawSnakeEyes(dc, &g->snake);
}

static void Label(HDC dc,int offset,int y,int width,const wchar_t *s,COLORREF color)
{
    RECT area = {GUI_PAD+offset,y,GUI_PAD+offset+width,y+28};
    SetTextColor(dc,color);
    DrawTextW(dc,s,-1,&area,DT_LEFT|DT_SINGLELINE|DT_VCENTER|DT_NOPREFIX|DT_END_ELLIPSIS);
}

static void Status(HDC dc,const Game *g,const wchar_t *name)
{
    int y = GUI_PAD + GUI_BOARD_H + 8;
    const COLORREF white=RGB(235,235,235);
    wchar_t buf[96];
    if (!font)
        font=CreateFontW(-18,0,0,0,FW_NORMAL,FALSE,FALSE,FALSE,DEFAULT_CHARSET,
                         OUT_DEFAULT_PRECIS,CLIP_DEFAULT_PRECIS,CLEARTYPE_QUALITY,
                         DEFAULT_PITCH|FF_DONTCARE,L"Microsoft YaHei");
    HGDIOBJ old = font ? SelectObject(dc,font) : NULL;
    int mode=SetBkMode(dc,TRANSPARENT);
    COLORREF oldColor=GetTextColor(dc);

    swprintf(buf,96,L"玩家：%.40ls",name && *name ? name : L"未知");
    Label(dc,0,y,280,buf,white);
    swprintf(buf,96,L"地图：%ls  LV%d",GetMapName(g->map.mode),g->difficulty);
    Label(dc,286,y,248,buf,white);
    Label(dc,540,y,260,g->state==STATE_PAUSED ? L"SPACE:RESUME  ESC:MENU" :
          g->state==STATE_PLAYING ? L"SPACE:PAUSE  ESC:MENU" : L"ENTER:RETRY  ESC:MENU",RGB(249,241,165));

    y+=31;
    swprintf(buf,96,L"分数：%d",g->score);
    Label(dc,0,y,155,buf,white);
    swprintf(buf,96,L"长度：%d",g->snake.length);
    Label(dc,160,y,130,buf,white);
    swprintf(buf,96,L"档位：%d",g->difficulty);
    Label(dc,300,y,112,buf,white);
    swprintf(buf,96,L"间隔：%d ms",g->speed);
    Label(dc,430,y,168,buf,white);
    if (g->redMs>0)
        swprintf(buf,96,L"奖励：+%d",RedPoints(g->redMs));
    else
        swprintf(buf,96,L"奖励：--");
    Label(dc,610,y,190,buf,white);
    SetTextColor(dc,oldColor);
    SetBkMode(dc,mode);
    if (old && old!=HGDI_ERROR) SelectObject(dc,old);

    /* 与原版一致，剩余时间为深红，已消耗部分为白色。 */
    if (g->redMs>0)
    {
        int ms=g->redMs>RED_MS ? RED_MS : g->redMs;
        int pixels=(int)((long long)ms*GUI_BOARD_W/RED_MS);
        GuiFillRect(dc,GUI_PAD,y+36,GUI_BOARD_W,8,RGB(242,242,242));
        GuiFillRect(dc,GUI_PAD,y+36,pixels,8,RGB(197,15,31));
    }
}

/* 原版居中信息面板。所有像素先写入同一块内存位图。 */
static void CenterLine(HDC dc, int y, const wchar_t *text, COLORREF color)
{
    RECT rect = {GUI_GAME_W/2-224,y,GUI_GAME_W/2+224,y+32};
    SetTextColor(dc,color);
    DrawTextW(dc,text,-1,&rect,DT_CENTER|DT_VCENTER|DT_SINGLELINE|DT_NOPREFIX|DT_END_ELLIPSIS);
}

static void GameOverGlyph(HDC dc, int y)
{
    static const char *glyph[9][5] = {
        {"#####", "#....", "#.###", "#...#", "#####"},  // G
        {".###.", "#...#", "#####", "#...#", "#...#"},  // A
        {"#...#", "##.##", "#.#.#", "#...#", "#...#"},  // M
        {"#####", "#....", "####.", "#....", "#####"},  // E
        {"     ", "     ", "     ", "     ", "     "},  // 空格
        {".###.", "#...#", "#...#", "#...#", ".###."},  // O
        {"#...#", "#...#", "#...#", ".#.#.", "..#.."},  // V
        {"#####", "#....", "####.", "#....", "#####"},  // E
        {"####.", "#...#", "####.", "#.#..", "#..#."}   // R
    };
    const int unit = 8;
    int left = (GUI_GAME_W - 53*unit)/2;
    for (int i=0;i<9;++i)
        for (int r=0;r<5;++r)
            for (int c=0;c<5;++c)
                if (glyph[i][r][c]=='#')
                    GuiFillRect(dc,left+(6*i+c)*unit,y+r*unit,unit,unit,RGB(231,72,86));
}

static void StatePanel(HDC dc,const Game *g)
{
    if (g->state!=STATE_PAUSED && g->state!=STATE_GAMEOVER && g->state!=STATE_WIN)
        return;
    const COLORREF white=RGB(235,235,235), hint=RGB(249,241,165);
    const int height = g->state==STATE_PAUSED ? 204 : 238;
    int x=(GUI_GAME_W-480)/2, y=GUI_PAD+(GUI_BOARD_H-height)/2;
    GuiFillRect(dc,x,y,480,height,RGB(205,205,205));
    GuiFillRect(dc,x+1,y+1,478,height-2,RGB(12,19,29));
    HGDIOBJ old = font ? SelectObject(dc,font) : NULL;
    int mode=SetBkMode(dc,TRANSPARENT);
    COLORREF oldColor=GetTextColor(dc);
    wchar_t line[96];
    if (g->state==STATE_GAMEOVER)
    {
        GameOverGlyph(dc,y+20);
        CenterLine(dc,y+68,L"游戏结束 / GAME OVER",RGB(255,95,95));
        swprintf(line,96,L"最终分数：%d   最终长度：%d",g->score,g->snake.length);
        CenterLine(dc,y+107,line,white);
        swprintf(line,96,L"当前地图：%ls",GetMapName(g->map.mode));
        CenterLine(dc,y+139,line,white);
        CenterLine(dc,y+188,L"Enter 重新开始    Esc 返回主菜单",hint);
    }
    else
    {
        int win=g->state==STATE_WIN;
        CenterLine(dc,y+12,win ? L"游戏胜利 / YOU WIN" : L"游戏暂停 / PAUSED",
                   win ? RGB(22,198,12) : hint);
        swprintf(line,96,win ? L"最终分数：%d" : L"当前分数：%d",g->score);
        CenterLine(dc,y+52,line,white);
        swprintf(line,96,win ? L"最终长度：%d" : L"当前长度：%d",g->snake.length);
        CenterLine(dc,y+84,line,white);
        if (win)
        {
            swprintf(line,96,L"当前地图：%ls",GetMapName(g->map.mode));
            CenterLine(dc,y+116,line,white);
        }
        CenterLine(dc,y+height-80,win ? L"Enter 再来一局" : L"Space 继续游戏",hint);
        CenterLine(dc,y+height-48,L"Esc 返回主菜单",hint);
    }
    SetTextColor(dc,oldColor);
    SetBkMode(dc,mode);
    if (old && old!=HGDI_ERROR) SelectObject(dc,old);
}

void GuiRenderGame(const Game *game,const wchar_t *playerName)
{
    if (!game) return;
    HDC dc=GuiBeginFrame(RGB(12,19,29));
    if (!dc) return;
    Board(dc,game);
    Status(dc,game,playerName);
    StatePanel(dc,game);
    GuiPresent();
}
