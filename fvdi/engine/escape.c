/*
 * fVDI console functions
 *
 * Copyright 2002-2003, Johan Klockars
 * This software is licensed under the GNU General Public License.
 * Please, see LICENSE.TXT for further information.
 */


/*
 * Currently only works as it should when text alignment for the
 * virtual workstation is set to left/top and no rotation is set.
 *
 * The drivers should not be responsible for any alignment adjustments.
 * The colour should be passed in directly to the driver text function.
 */

#include "fvdi.h"
#include "function.h"


static Fgbg get_colour(Virtual *vwk, int reversed)
{
    Fgbg colour;

    if (vwk->console.reversed ^ reversed)
    {
        colour.foreground = vwk->text.colour.background;
        colour.background = vwk->text.colour.foreground;
    } else
    {
        colour.background = vwk->text.colour.background;
        colour.foreground = vwk->text.colour.foreground;
    }
    return colour;
}


/* Fill part of the screen, regardless of the clip rectangle set by the application */
static void clear_area(Virtual *vwk, long x1, long y1, long x2, long y2, Fgbg colour)
{
    Workstation *wk = vwk->real_address;
    RECT16 clip = vwk->clip.rectangle;

    vwk->clip.rectangle.x1 = wk->screen.coordinates.min_x;
    vwk->clip.rectangle.y1 = wk->screen.coordinates.min_y;
    vwk->clip.rectangle.x2 = wk->screen.coordinates.max_x;
    vwk->clip.rectangle.y2 = wk->screen.coordinates.max_y;
    fill_area(vwk, x1, y1, x2, y2, colour);
    vwk->clip.rectangle = clip;
}


void CDECL vq_chcells(Virtual *vwk, short *rows, short *columns)
{
    Workstation *wk = vwk->real_address;

    *rows = (wk->screen.coordinates.max_y - wk->screen.coordinates.min_y + 1) / vwk->text.cell.height;
    *columns = (wk->screen.coordinates.max_x - wk->screen.coordinates.min_x + 1) / vwk->text.cell.width;
}


void CDECL v_curup(Virtual *vwk)
{
    Workstation *wk = vwk->real_address;

    if (vwk->console.pos.y > wk->screen.coordinates.min_y + vwk->text.cell.height)
        vwk->console.pos.y -= vwk->text.cell.height;
    else
        vwk->console.pos.y = wk->screen.coordinates.min_y;
}


void CDECL v_curdown(Virtual *vwk)
{
    Workstation *wk = vwk->real_address;

    if (vwk->console.pos.y <= wk->screen.coordinates.max_y - vwk->text.cell.height)
        vwk->console.pos.y += vwk->text.cell.height;
    else
        vwk->console.pos.y = wk->screen.coordinates.max_y + 1 - vwk->text.cell.height;
}


void CDECL v_curright(Virtual *vwk)
{
    Workstation *wk = vwk->real_address;

    if (vwk->console.pos.x <= wk->screen.coordinates.max_x - vwk->text.cell.width)
        vwk->console.pos.x += vwk->text.cell.width;
    else
        vwk->console.pos.x = wk->screen.coordinates.max_x + 1 - vwk->text.cell.width;
}


void CDECL v_curleft(Virtual *vwk)
{
    Workstation *wk = vwk->real_address;

    if (vwk->console.pos.x > wk->screen.coordinates.min_x + vwk->text.cell.width)
        vwk->console.pos.x -= vwk->text.cell.width;
    else
        vwk->console.pos.x = wk->screen.coordinates.min_x;
}


void CDECL v_eeol(Virtual *vwk)
{
    Workstation *wk = vwk->real_address;
    Fgbg colour = get_colour(vwk, !vwk->console.reversed);

    clear_area(vwk, vwk->console.pos.x, vwk->console.pos.y, wk->screen.coordinates.max_x,
               vwk->console.pos.y + vwk->text.cell.height - 1, colour);
}


void CDECL v_eeos(Virtual *vwk)
{
    Workstation *wk = vwk->real_address;
    Fgbg colour = get_colour(vwk, !vwk->console.reversed);

    if (vwk->console.pos.x)
    {
        v_eeol(vwk);
        if (vwk->console.pos.y <= wk->screen.coordinates.max_y - vwk->text.cell.height)
            clear_area(vwk, 0, vwk->console.pos.y + vwk->text.cell.height,
                       wk->screen.coordinates.max_x, wk->screen.coordinates.max_y, colour);
    } else
    {
        clear_area(vwk, 0, vwk->console.pos.y, wk->screen.coordinates.max_x, wk->screen.coordinates.max_y, colour);
    }
}


void CDECL v_curhome(Virtual *vwk)
{
    vwk->console.pos.x = 0;
    vwk->console.pos.y = 0;
}


void CDECL v_exit_cur(Virtual *vwk)
{
    v_curhome(vwk);
    v_eeos(vwk);
    vwk->console.cursor = 0;
}


void CDECL v_enter_cur(Virtual *vwk)
{
    v_curhome(vwk);
    v_eeos(vwk);
    vwk->console.cursor = 1;
}


/* Rows and columns are counted from 1 */
void CDECL vs_curaddress(Virtual *vwk, long row, long column)
{
    Workstation *wk = vwk->real_address;
    short max_row, max_column;

    vq_chcells(vwk, &max_row, &max_column);
    if (row < 1)
        vwk->console.pos.y = wk->screen.coordinates.min_y;
    else if (row > max_row)
        vwk->console.pos.y = wk->screen.coordinates.max_y + 1 - vwk->text.cell.height;
    else
        vwk->console.pos.y = (row - 1) * vwk->text.cell.height;
    if (column < 1)
        vwk->console.pos.x = wk->screen.coordinates.min_x;
    else if (column > max_column)
        vwk->console.pos.x = wk->screen.coordinates.max_x + 1 - vwk->text.cell.width;
    else
        vwk->console.pos.x = (column - 1) * vwk->text.cell.width;
}


void CDECL v_curtext(Virtual *vwk, short *text, long length)
{
    Workstation *wk = vwk->real_address;
    Fgbg colour = get_colour(vwk, 0);
    Fgbg text_colour = vwk->text.colour;
    short points[8];

    lib_vqt_extent(vwk, length, text, points);
    vwk->text.colour = colour;      /* The drivers ignore the colour given to draw_text() */
    draw_text(vwk, vwk->console.pos.x, vwk->console.pos.y, text, length, colour);
    vwk->text.colour = text_colour;
    if (vwk->console.pos.x + points[4] >= wk->screen.coordinates.max_x - vwk->text.cell.width)
        vwk->console.pos.x = wk->screen.coordinates.max_x + 1 - vwk->text.cell.width;
    else
        vwk->console.pos.x += points[4];
}


void CDECL v_rvon(Virtual *vwk)
{
    vwk->console.reversed = 1;
}


void CDECL v_rvoff(Virtual *vwk)
{
    vwk->console.reversed = 0;
}


void CDECL vq_curaddress(Virtual *vwk, short *row, short *column)
{
    Workstation *wk = vwk->real_address;

    *row = (vwk->console.pos.y - wk->screen.coordinates.min_y) / vwk->text.cell.height + 1;
    *column = (vwk->console.pos.x - wk->screen.coordinates.min_x) / vwk->text.cell.width + 1;
}
